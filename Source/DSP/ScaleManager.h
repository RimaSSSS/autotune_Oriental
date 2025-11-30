/*
  ==============================================================================

    ScaleManager.h
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <map>
#include <vector>

struct Scale {
  juce::String name;
  int rootNote;                 // 0 = C, 1 = C#, etc.
  std::vector<float> intervals; // Intervals in cents from root
};

class ScaleManager {
public:
  ScaleManager();
  ~ScaleManager();

  void loadScalesFromDirectory(const juce::File &directory);
  void setCurrentScale(const juce::String &scaleName);
  void setRootNote(int rootNote); // 0-11

  float snapToScale(float inputFreq);

  juce::StringArray getAvailableScales() const;
  juce::String getCurrentScaleName() const { return currentScale.name; }

  // Helper to convert Hz to MIDI note (float)
  static float frequencyToMidi(float freq);
  // Helper to convert MIDI note to Hz
  static float midiToFrequency(float midiNote);

private:
  std::map<juce::String, Scale> scales;
  Scale currentScale;
  int currentRoot = 0; // C

  void addPredefinedScales();
};
