/*
  ==============================================================================

    PitchCorrector.h
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>

class PitchCorrector {
public:
  PitchCorrector();
  ~PitchCorrector();

  void prepare(double sampleRate, int maxBlockSize);
  void setTargetPitch(float currentPitchHz, float targetPitchHz);
  void setCorrectionAmount(float amount); // 0.0 to 1.0
  void setSmoothing(float speed0to1);     // 0.0 (slow) to 1.0 (fast)

  void process(const float *input, float *output, int numSamples);
  void processFormantPreserving(const float *input, float *output,
                                int numSamples);

private:
  double sampleRate = 44100.0;

  // Circular buffer
  std::vector<float> buffer;
  int writePos = 0;
  int bufferSize = 8192;
  int bufferMask = 8191;

  // Pitch shifting state
  // Pitch shifting state
  float pitchRatio = 1.0f;
  float smoothedPitchRatio = 1.0f;
  float correctionAmount = 1.0f;
  float smoothingAlpha = 0.05f;
  juce::Random random;

  // Windowing state (Phasor based)
  double phasor = 0.0;
  int windowSize = 2048; // ~46ms at 44.1k
  std::vector<float> window;

  // Granular State
  float grainPosition = 0.0f;

  void createWindow();
};
