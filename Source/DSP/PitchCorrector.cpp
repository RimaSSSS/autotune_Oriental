/*
  ==============================================================================

    PitchCorrector.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PitchCorrector.h"
#include <algorithm>

PitchCorrector::PitchCorrector() {
  buffer.resize(bufferSize, 0.0f);
  createWindow();
}

PitchCorrector::~PitchCorrector() {}

void PitchCorrector::createWindow() {
  window.resize(windowSize);
  for (int i = 0; i < windowSize; ++i) {
    // Hanning window
    window[i] = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi *
                                        i / (float)(windowSize - 1)));
  }
}

void PitchCorrector::setSmoothing(float speed0to1) {
  // Map 0..1 to alpha.
  // Speed 0.0 (Slow) -> 200ms response -> alpha ~ 0.001
  // Speed 1.0 (Fast) -> 5ms response -> alpha ~ 0.1
  // Logarithmic mapping feels better

  // Simple mapping:
  // 0.0 -> 0.0005
  // 1.0 -> 0.1
  smoothingAlpha = 0.0005f + (speed0to1 * speed0to1 * 0.1f);
}

void PitchCorrector::setFormantShift(float shiftSemis) {
  // Convert semitones to ratio
  // +12 semis -> 2.0 (Chipmunk)
  // -12 semis -> 0.5 (Monster)
  formantRatio = std::pow(2.0f, shiftSemis / 12.0f);
}

void PitchCorrector::prepare(double sr, int maxBlockSize) {
  sampleRate = sr;
  bufferSize = 8192;
  bufferMask = bufferSize - 1;
  buffer.assign(bufferSize, 0.0f);
  writePos = 0;
  phasor = 0.0;
  smoothedPitchRatio = 1.0f;
}

void PitchCorrector::setTargetPitch(float currentPitchHz, float targetPitchHz,
                                    int numSamples) {
  if (currentPitchHz > 0 && targetPitchHz > 0) {
    // Ornament Protection (Stage 3)
    // Calculate rate of change (cents per ms)
    float diffCents = 0.0f;
    if (lastPitchHz > 0) {
      diffCents = std::abs(1200.0f * std::log2(currentPitchHz / lastPitchHz));
    }
    lastPitchHz = currentPitchHz;

    float blockDurationMs = (float)numSamples / (float)sampleRate * 1000.0f;
    float rate = diffCents / (blockDurationMs + 0.001f); // cents per ms

    // Threshold: 100 cents / 40ms = 2.5 cents/ms
    float targetFactor = 1.0f;
    if (rate > 2.5f) {
      targetFactor = 0.0f; // Protect ornament (disable correction)
    }

    // Smooth the factor
    // Attack (disable correction): Fast (e.g. 10ms)
    // Release (enable correction): Slow (e.g. 100ms)
    float alpha = (targetFactor < ornamentProtectionFactor) ? 0.5f : 0.05f;
    ornamentProtectionFactor =
        (1.0f - alpha) * ornamentProtectionFactor + alpha * targetFactor;

    // If protection is disabled, force factor to 1.0
    float effectiveProtection =
        ornamentProtectionActive ? ornamentProtectionFactor : 1.0f;

    float targetRatio = targetPitchHz / currentPitchHz;
    // Blend ratio based on correction amount AND protection factor
    pitchRatio =
        1.0f + (targetRatio - 1.0f) * correctionAmount * effectiveProtection;
  } else {
    pitchRatio = 1.0f;
    lastPitchHz = 0.0f;
    ornamentProtectionFactor = 1.0f;
  }
}

void PitchCorrector::setCorrectionAmount(float amount) {
  correctionAmount = std::clamp(amount, 0.0f, 1.0f);
}

void PitchCorrector::setHumanize(float amount) {
  humanizeAmount = std::clamp(amount, 0.0f, 1.0f);
}

void PitchCorrector::setOrnamentProtection(bool active) {
  ornamentProtectionActive = active;
}

void PitchCorrector::process(const float *input, float *output,
                             int numSamples) {
  for (int i = 0; i < numSamples; ++i) {
    // Parameter smoothing
    smoothedPitchRatio = 0.95f * smoothedPitchRatio + 0.05f * pitchRatio;

    // Write to circular buffer
    buffer[writePos] = input[i];

    // Calculate delay offsets based on phasor
    // Phasor moves at rate proportional to (1.0 - pitchRatio)
    // If pitchRatio = 1, rate = 0, delay is constant.
    // If pitchRatio = 2, rate = -1, delay changes.

    double phasorInc = (1.0 - smoothedPitchRatio) / windowSize;
    phasor += phasorInc;

    // Wrap phasor
    phasor -= std::floor(phasor);

    // Calculate two read positions
    double delay1 = phasor * windowSize;
    double delay2 = std::fmod(phasor + 0.5, 1.0) * windowSize;

    // Read pointers
    float readPos1 = (float)writePos - (float)delay1;
    float readPos2 = (float)writePos - (float)delay2;

    // Linear interpolation for read 1
    int idx1_0 = (int)std::floor(readPos1);
    float frac1 = readPos1 - idx1_0;
    int idx1_int = idx1_0 & bufferMask;
    int idx1_next = (idx1_int + 1) & bufferMask;
    float val1 = buffer[idx1_int] * (1.0f - frac1) + buffer[idx1_next] * frac1;

    // Linear interpolation for read 2
    int idx2_0 = (int)std::floor(readPos2);
    float frac2 = readPos2 - idx2_0;
    int idx2_int = idx2_0 & bufferMask;
    int idx2_next = (idx2_int + 1) & bufferMask;
    float val2 = buffer[idx2_int] * (1.0f - frac2) + buffer[idx2_next] * frac2;

    // Windowing
    // Window index corresponds to phasor position (0..1 -> 0..windowSize)
    int winIdx1 = (int)(phasor * (windowSize - 1));
    int winIdx2 = (int)(std::fmod(phasor + 0.5, 1.0) * (windowSize - 1));

    float w1 = window[winIdx1];
    float w2 = window[winIdx2];

    // Crossfade
    // Normalize amplitude (approximate)
    float outVal = (val1 * w1 + val2 * w2) / (w1 + w2 + 1e-5f);

    output[i] = outVal;

    // Increment write position
    writePos = (writePos + 1) & bufferMask;
  }
}

void PitchCorrector::processFormantPreserving(const float *input, float *output,
                                              int numSamples) {
  // Granular Pitch Shifting (PSOLA-like)
  // We play grains at original speed (rate=1.0) but overlap them at target
  // pitch frequency.

  for (int i = 0; i < numSamples; ++i) {
    // Parameter smoothing
    smoothedPitchRatio = (1.0f - smoothingAlpha) * smoothedPitchRatio +
                         smoothingAlpha * pitchRatio;

    // Write to circular buffer
    buffer[writePos] = input[i];

    // Calculate grain spacing based on pitch ratio
    // If pitchRatio > 1 (higher pitch), we need grains closer together.
    // If pitchRatio < 1 (lower pitch), we need grains further apart.
    // The "phasor" here represents the grain trigger frequency.

    // Standard playback rate is 1.0 (to preserve formants).
    // The "pitch" is determined by how often we restart the grain.

    // If we want to shift pitch by factor P:
    // We need to output grains P times faster than input.
    // But we play them at 1x speed.

    double phasorInc = smoothedPitchRatio / windowSize;
    phasor += phasorInc;

    // Wrap phasor and trigger grains
    if (phasor >= 1.0)
      phasor -= 1.0;

    // We need two overlapping grains.
    // Grain 1 active when phasor is around 0.0 (or 0.0-1.0 phase)
    // Grain 2 active when phasor is around 0.5 (or 0.0-1.0 phase offset)

    // Let's use two independent phases derived from the master phasor
    double phase1 = phasor;
    double phase2 = std::fmod(phasor + 0.5, 1.0);

    // Detect wrap for Grain 1
    if (phase1 < lastPhase1) {
      // Wrapped. Reset Grain 1.
      // Calculate required input length to avoid reading future samples
      // Grain duration (output samples) = windowSize / smoothedPitchRatio
      // Input samples consumed = duration * formantRatio
      float grainLen =
          windowSize * formantRatio / (smoothedPitchRatio + 0.001f);

      // Add jitter (only negative or small enough to stay safe)
      // Humanize controls the amount of random timing variation
      // Max jitter: +/- 20% of window size
      float jitter =
          (random.nextFloat() - 0.5f) * 0.2f * windowSize * humanizeAmount;

      // Ensure we start far enough back
      grainPosition = (float)writePos - grainLen + jitter;

      // Safety clamp
      if (grainPosition > (float)writePos - grainLen)
        grainPosition = (float)writePos - grainLen;
    }
    lastPhase1 = phase1;

    // Detect wrap for Grain 2
    if (phase2 < lastPhase2) {
      // Wrapped. Reset Grain 2.
      float grainLen =
          windowSize * formantRatio / (smoothedPitchRatio + 0.001f);
      float jitter =
          (random.nextFloat() - 0.5f) * 0.2f * windowSize * humanizeAmount;
      grainPosition2 = (float)writePos - grainLen + jitter;

      if (grainPosition2 > (float)writePos - grainLen)
        grainPosition2 = (float)writePos - grainLen;
    }
    lastPhase2 = phase2;

    // Calculate Read Pointers (Speed 1.0)
    // We need to know how far into the grain we are.
    // Time = phase / phasorInc (in samples)
    // ReadPos = GrainStart + Time

    // Apply Formant Shift:
    // To shift formants, we change the playback speed of the grain.
    // Speed = formantRatio.
    // ReadPos = GrainStart + Time * formantRatio.

    float time1 = (float)(phase1 / phasorInc);
    float r1 = grainPosition + time1 * formantRatio;

    float time2 = (float)(phase2 / phasorInc);
    float r2 = grainPosition2 + time2 * formantRatio;

    // Interpolate
    int idx1 = (int)r1 & bufferMask;
    int idx2 = (int)r2 & bufferMask;
    float val1 = buffer[idx1];
    float val2 = buffer[idx2];

    // Window
    // Hanning window based on phase 0..1
    float win1 =
        0.5f *
        (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * phase1));
    float win2 =
        0.5f *
        (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * phase2));

    output[i] = (val1 * win1 + val2 * win2) / (win1 + win2 + 1e-5f);

    // Increment write position
    writePos = (writePos + 1) & bufferMask;
  }
}
