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

void PitchCorrector::prepare(double sr, int maxBlockSize) {
  sampleRate = sr;
  bufferSize = 8192;
  bufferMask = bufferSize - 1;
  buffer.assign(bufferSize, 0.0f);
  writePos = 0;
  phasor = 0.0;
  smoothedPitchRatio = 1.0f;
}

void PitchCorrector::setTargetPitch(float currentPitchHz, float targetPitchHz) {
  if (currentPitchHz > 0 && targetPitchHz > 0) {
    float targetRatio = targetPitchHz / currentPitchHz;
    // Blend ratio based on correction amount
    pitchRatio = 1.0f + (targetRatio - 1.0f) * correctionAmount;
  } else {
    pitchRatio = 1.0f;
  }
}

void PitchCorrector::setCorrectionAmount(float amount) {
  correctionAmount = std::clamp(amount, 0.0f, 1.0f);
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
