/*
  ==============================================================================

    PitchCorrector.h
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include <cmath>
#include <vector>

class PitchCorrector {
public:
  PitchCorrector();
  ~PitchCorrector();

  void prepare(double sampleRate, int maxBlockSize);
  void setTargetPitch(float currentPitchHz, float targetPitchHz);
  void setCorrectionAmount(float amount); // 0.0 to 1.0

  void process(const float *input, float *output, int numSamples);

private:
  double sampleRate = 44100.0;

  // Circular buffer for pitch shifting
  std::vector<float> buffer;
  int writePos = 0;
  float readPos = 0.0f;
  int bufferSize = 4096; // Must be power of 2 ideally
  int bufferMask = 4095;

  float pitchRatio = 1.0f;
  float correctionAmount = 1.0f;

  // Windowing for crossfade
  float windowSize = 1024.0f; // Size of the grain/window

  // Simple granular state
  float grainPhase = 0.0f; // 0.0 to 1.0
};
