/*
  ==============================================================================

    TunerDisplay.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "TunerDisplay.h"
#include "../DSP/ScaleManager.h"

TunerDisplay::TunerDisplay() {
  startTimerHz(60); // 60 FPS update
}

TunerDisplay::~TunerDisplay() {}

void TunerDisplay::setPitch(float currentHz, float targetHz) {
  currentPitch = currentHz;
  targetPitch = targetHz;
}

void TunerDisplay::timerCallback() { repaint(); }

void TunerDisplay::paint(juce::Graphics &g) {
  auto bounds = getLocalBounds().toFloat();

  // Background
  g.fillAll(juce::Colours::black);

  // Draw scale markings
  g.setColour(juce::Colours::darkgrey);
  float centerX = bounds.getCentreX();
  g.drawLine(centerX, 0, centerX, bounds.getHeight(), 2.0f); // Center (In Tune)

  // Calculate deviation in cents
  float deviation = 0.0f;
  if (currentPitch > 0 && targetPitch > 0) {
    float currentMidi = ScaleManager::frequencyToMidi(currentPitch);
    float targetMidi = ScaleManager::frequencyToMidi(targetPitch);
    deviation = (currentMidi - targetMidi) * 100.0f;
  }

  // Smooth the display
  displayedDeviation = displayedDeviation * 0.8f + deviation * 0.2f;

  // Clamp for display
  float clampedDeviation = std::clamp(displayedDeviation, -50.0f, 50.0f);

  // Map -50..+50 cents to width
  float xPos =
      centerX + (clampedDeviation / 50.0f) * (bounds.getWidth() / 2.0f);

  // Draw Needle/Indicator
  g.setColour(std::abs(displayedDeviation) < 10.0f ? juce::Colours::green
                                                   : juce::Colours::red);
  g.fillEllipse(xPos - 5.0f, bounds.getCentreY() - 5.0f, 10.0f, 10.0f);

  // Text Info
  g.setColour(juce::Colours::white);
  g.setFont(14.0f);

  juce::String pitchText = "---";
  if (currentPitch > 0)
    pitchText = juce::String(currentPitch, 1) + " Hz";

  juce::String targetText = "---";
  if (targetPitch > 0)
    targetText = juce::String(targetPitch, 1) + " Hz";

  g.drawText("In: " + pitchText, bounds.removeFromTop(20),
             juce::Justification::left);
  g.drawText("Target: " + targetText, bounds.removeFromBottom(20),
             juce::Justification::left);

  juce::String centsText = (displayedDeviation > 0 ? "+" : "") +
                           juce::String(displayedDeviation, 1) + " c";
  g.drawText(centsText, bounds.removeFromTop(20),
             juce::Justification::centredTop);
}

void TunerDisplay::resized() {}
