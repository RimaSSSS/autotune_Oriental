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
  std::vector<float> intervals; // Cents relative to root
  int rootNote = 0;             // 0 = C, 1 = C#, etc. (Offset)

  Scale() {}
  Scale(juce::String n, std::vector<float> i) : name(n), intervals(i) {}
};

class ScaleManager {
public:
  ScaleManager();
  ~ScaleManager();

  void loadScalesFromDirectory(const juce::File &directory);
  void setScale(const juce::String &scaleName);
  void setRootNote(int rootNote); // 0-11

  float snapToScale(float inputFreq);

  juce::StringArray getAvailableScales() const;
  juce::String getCurrentScaleName() const { return currentScale.name; }

  // Helper to convert Hz to MIDI note (float)
  static float frequencyToMidi(float freq);
  // Helper to convert MIDI note to Hz
  static float midiToFrequency(float midiNote);

private:
  std::map<std::string, Scale> scales;
  Scale currentScale;
  int rootNote = 0; // 0 = C, 1 = C#, etc.

  // Hysteresis State
  int lastMidiNote = -1;

  void addPredefinedScales();
};
