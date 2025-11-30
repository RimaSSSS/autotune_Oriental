/*
  ==============================================================================

    TunerDisplay.h
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class TunerDisplay : public juce::Component, public juce::Timer {
public:
  TunerDisplay();
  ~TunerDisplay() override;

  void paint(juce::Graphics &) override;
  void resized() override;
  void timerCallback() override;

  void setPitch(float currentHz, float targetHz);

private:
  float currentPitch = 0.0f;
  float targetPitch = 0.0f;

  // Smooth visualization
  float displayedDeviation = 0.0f;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TunerDisplay)
};
