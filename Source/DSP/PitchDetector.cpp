/*
  ==============================================================================

    PitchDetector.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PitchDetector.h"
#include <algorithm>

PitchDetector::PitchDetector() {}

PitchDetector::~PitchDetector() {}

float PitchDetector::detectPitch(const float *audioData, int numSamples,
                                 double sampleRate) {
  int bufferSize =
      numSamples / 2; // YIN requires window size approx half of buffer
  if (bufferSize < minPeriod)
    return -1.0f;

  yinBuffer.assign(bufferSize, 0.0f);

  // Step 1: Difference function
  difference(audioData, bufferSize);

  // Step 2: Cumulative mean normalized difference function
  cumulativeMeanNormalizedDifference();

  // Step 3: Absolute threshold
  int tau = absoluteThreshold();

  // Step 4: Parabolic interpolation
  float betterTau = parabolicInterpolation(tau);

  // Calculate pitch
  if (tau != -1) {
    confidence = 1.0f - yinBuffer[tau];
    if (betterTau != 0.0f) {
      float rawPitch = (float)sampleRate / betterTau;
      return applyMedianFilter(rawPitch);
    }
  }

  confidence = 0.0f;
  return -1.0f;
}

float PitchDetector::applyMedianFilter(float newPitch) {
  pitchHistory.push_back(newPitch);
  if (pitchHistory.size() > medianFilterSize) {
    pitchHistory.erase(pitchHistory.begin());
  }

  std::vector<float> sorted = pitchHistory;
  std::sort(sorted.begin(), sorted.end());

  if (sorted.empty())
    return newPitch;
  return sorted[sorted.size() / 2];
}

void PitchDetector::difference(const float *audioData, int bufferSize) {
  for (int tau = 0; tau < bufferSize; ++tau) {
    float sum = 0.0f;
    for (int i = 0; i < bufferSize; ++i) {
      float delta = audioData[i] - audioData[i + tau];
      sum += delta * delta;
    }
    yinBuffer[tau] = sum;
  }
}

void PitchDetector::cumulativeMeanNormalizedDifference() {
  float runningSum = 0.0f;
  yinBuffer[0] = 1.0f;

  for (int tau = 1; tau < yinBuffer.size(); ++tau) {
    runningSum += yinBuffer[tau];
    yinBuffer[tau] *= tau / runningSum;
  }
}

int PitchDetector::absoluteThreshold() {
  for (int tau = minPeriod; tau < yinBuffer.size(); ++tau) {
    if (yinBuffer[tau] < threshold) {
      while (tau + 1 < yinBuffer.size() &&
             yinBuffer[tau + 1] < yinBuffer[tau]) {
        tau++;
      }
      return tau;
    }
  }

  // If no match found, find global minimum
  int bestTau = -1;
  float minVal = 100.0f;

  for (int tau = minPeriod; tau < yinBuffer.size(); ++tau) {
    if (yinBuffer[tau] < minVal) {
      minVal = yinBuffer[tau];
      bestTau = tau;
    }
  }

  return bestTau;
}

float PitchDetector::parabolicInterpolation(int tau) {
  if (tau <= 0 || tau >= yinBuffer.size() - 1)
    return (float)tau;

  float s0 = yinBuffer[tau - 1];
  float s1 = yinBuffer[tau];
  float s2 = yinBuffer[tau + 1];

  float adjustment = (s2 - s0) / (2.0f * (2.0f * s1 - s2 - s0));
  return (float)tau + adjustment;
}
