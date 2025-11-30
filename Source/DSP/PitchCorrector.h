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
  void setFormantShift(float shiftSemis); // -12 to +12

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
  float formantRatio = 1.0f;
  juce::Random random;

  // Windowing state (Phasor based)
  double phasor = 0.0;
  std::vector<float> window;
  int windowSize = 1024; // ~23ms at 44.1k

  // Granular state
  float grainPosition = 0.0f;
  float grainPosition2 = 0.0f;
  double lastPhase1 = 0.0;
  double lastPhase2 = 0.0;

  void createWindow();
};
