/*
  ==============================================================================

    PitchDetector.h
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include <cmath>
#include <vector>

class PitchDetector {
public:
  PitchDetector();
  ~PitchDetector();

  /**
   * Detects the pitch of the given audio buffer.
   * @param audioData Pointer to the audio samples.
   * @param numSamples Number of samples in the buffer.
   * @param sampleRate The sample rate of the audio.
   * @return The detected pitch in Hz, or -1.0 if no pitch is detected.
   */
  float detectPitch(const float *audioData, int numSamples, double sampleRate);

  /**
   * Returns the confidence of the last pitch detection (0.0 to 1.0).
   */
  float getConfidence() const { return confidence; }

  /**
   * Returns true if the last detection was likely unvoiced (noise/consonant).
   */
  bool isUnvoiced() const { return confidence < 0.8f; }

private:
  // YIN algorithm parameters
  static constexpr float threshold = 0.15f;
  static constexpr int minPeriod = 20; // ~2200 Hz at 44.1k

  std::vector<float> yinBuffer;
  float confidence = 0.0f;

  // Helper functions for YIN
  void difference(const float *audioData, int numSamples);
  void cumulativeMeanNormalizedDifference();
  int absoluteThreshold();
  float parabolicInterpolation(int tau);

  // Median Filter State
  std::vector<float> pitchHistory;
  static constexpr int medianFilterSize =
      5; // ~5 frames (approx 25-50ms depending on block size)
  float applyMedianFilter(float newPitch);
};
