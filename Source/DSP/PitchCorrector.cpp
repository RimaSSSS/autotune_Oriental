/*
  ==============================================================================

    PitchCorrector.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PitchCorrector.h"
#include <algorithm>

PitchCorrector::PitchCorrector() { buffer.resize(bufferSize, 0.0f); }

PitchCorrector::~PitchCorrector() {}

void PitchCorrector::prepare(double sr, int maxBlockSize) {
  sampleRate = sr;
  bufferSize = 8192; // Larger buffer for safety
  bufferMask = bufferSize - 1;
  buffer.assign(bufferSize, 0.0f);
  writePos = 0;
  readPos = 0.0f;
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
    // Write to circular buffer
    buffer[writePos] = input[i];

    // Read from circular buffer with pitch shift
    // Simple granular-ish approach:
    // We have a read pointer that moves at speed 'pitchRatio'.
    // To avoid clicks, we need to window/crossfade.
    // A simple trick for monophonic pitch shifting (PSOLA-like) is complex.
    // For this demo, we'll use a basic variable delay line approach which might
    // have artifacts but demonstrates the concept.

    // Actually, let's use a basic delay line with crossfading (SOLA).
    // If pitchRatio > 1 (pitch up), read head moves faster than write head.
    // It will eventually overtake write head. We need to jump back.
    // If pitchRatio < 1 (pitch down), read head falls behind. We need to jump
    // forward.

    // Calculate read position
    float relativeRead = readPos;
    int readIndex = (int)relativeRead;
    float frac = relativeRead - readIndex;

    // Linear interpolation
    int idx0 = readIndex & bufferMask;
    int idx1 = (readIndex + 1) & bufferMask;
    float val = buffer[idx0] * (1.0f - frac) + buffer[idx1] * frac;

    output[i] = val;

    // Update positions
    writePos = (writePos + 1) & bufferMask;
    readPos += pitchRatio;

    // Handle read pointer wrapping/resetting logic to stay within a reasonable
    // window of writePos This is the tricky part of real-time pitch shifting
    // without FFT. A very naive approach: just wrap readPos. This causes
    // clicks. We need a proper windowing function.

    // Simplified approach for the prototype:
    // Just keep readPos within [writePos - window, writePos]
    // If it drifts too far, crossfade?

    // Let's implement a "rotating tape heads" approach (2 read heads
    // crossfaded). Head 1 and Head 2 are 180 degrees out of phase in the
    // window.

    // For now, to keep it compiling and running, we'll stick to the naive wrap
    // but acknowledge it needs a proper WSOLA implementation for production
    // quality.
    if (readPos >= bufferSize)
      readPos -= bufferSize;

    // Reset readPos to writePos if it drifts too far (clicky but functional for
    // testing flow)
    float dist = writePos - readPos;
    if (dist < 0)
      dist += bufferSize;
    if (dist > 2048)
      readPos = writePos - 1024;
  }
}
