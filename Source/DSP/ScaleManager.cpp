/*
  ==============================================================================

    ScaleManager.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "ScaleManager.h"

ScaleManager::ScaleManager() {
  addPredefinedScales();
  setCurrentScale("Chromatic");
}

ScaleManager::~ScaleManager() {}

void ScaleManager::addPredefinedScales() {
  // Chromatic (12-TET)
  Scale chromatic;
  chromatic.name = "Chromatic";
  chromatic.rootNote = 0;
  for (int i = 0; i < 12; ++i)
    chromatic.intervals.push_back(i * 100.0f);
  scales[chromatic.name] = chromatic;

  // Quarter Tone (24-TET)
  Scale quarterTone;
  quarterTone.name = "24-TET";
  quarterTone.rootNote = 0;
  for (int i = 0; i < 24; ++i)
    quarterTone.intervals.push_back(i * 50.0f);
  scales[quarterTone.name] = quarterTone;

  // Maqam Rast (Approximate: C, D, E-half-flat, F, G, A, B-half-flat, C)
  Scale rast;
  rast.name = "Maqam Rast";
  rast.rootNote = 0;
  rast.intervals = {0, 200, 350, 500, 700, 900, 1050};
  scales[rast.name] = rast;

  // Maqam Bayati (Approximate: D, E-half-flat, F, G, A, B-flat, C, D)
  // Relative to root D (which is 0 offset in the scale structure, but applied
  // to root note)
  Scale bayati;
  bayati.name = "Maqam Bayati";
  bayati.rootNote = 2; // D
  bayati.intervals = {0, 150, 300, 500, 700, 800, 1000};
  scales[bayati.name] = bayati;

  // Maqam Hijaz (D, Eb, F#, G, A, Bb, C, D)
  Scale hijaz;
  hijaz.name = "Maqam Hijaz";
  hijaz.rootNote = 2;
  hijaz.intervals = {0, 100, 400, 500, 700, 800, 1000};
  scales[hijaz.name] = hijaz;
}

void ScaleManager::loadScalesFromDirectory(const juce::File &directory) {
  if (!directory.exists() || !directory.isDirectory())
    return;

  auto files = directory.findChildFiles(juce::File::findFiles, false, "*.json");
  for (const auto &file : files) {
    auto jsonVar = juce::JSON::parse(file);
    if (jsonVar.isObject()) {
      Scale scale;
      scale.name = jsonVar["name"].toString();
      if (scale.name.isEmpty())
        scale.name = file.getFileNameWithoutExtension();

      scale.rootNote = jsonVar["root"].isVoid() ? 0 : (int)jsonVar["root"];

      auto intervalsArray = jsonVar["intervals"];
      if (intervalsArray.isArray()) {
        for (int i = 0; i < intervalsArray.size(); ++i) {
          scale.intervals.push_back((float)intervalsArray[i]);
        }
        // Only add if we have intervals
        if (!scale.intervals.empty()) {
          scales[scale.name] = scale;
        }
      }
    }
  }
}

void ScaleManager::setCurrentScale(const juce::String &scaleName) {
  if (scales.find(scaleName) != scales.end()) {
    currentScale = scales[scaleName];
  }
}

void ScaleManager::setRootNote(int rootNote) { currentRoot = rootNote % 12; }

float ScaleManager::snapToScale(float inputFreq) {
  if (inputFreq <= 0)
    return inputFreq;

  float inputMidi = frequencyToMidi(inputFreq);

  // Normalize to root
  float relativeMidi = inputMidi - currentRoot;
  while (relativeMidi < 0)
    relativeMidi += 12.0f;
  float octave = std::floor(relativeMidi / 12.0f);
  float noteInOctave = relativeMidi - (octave * 12.0f);
  float noteInCents = noteInOctave * 100.0f;

  // Find closest interval
  float minDiff = 10000.0f;
  float bestInterval = 0.0f;

  for (float interval : currentScale.intervals) {
    float diff = std::abs(noteInCents - interval);
    // Handle wrap around for 1200 cents
    if (std::abs(noteInCents - (interval + 1200.0f)) < diff)
      diff = std::abs(noteInCents - (interval + 1200.0f));
    if (std::abs(noteInCents - (interval - 1200.0f)) < diff)
      diff = std::abs(noteInCents - (interval - 1200.0f));

    if (diff < minDiff) {
      minDiff = diff;
      bestInterval = interval;
    }
  }

  // Reconstruct target MIDI
  float targetMidi = currentRoot + (octave * 12.0f) + (bestInterval / 100.0f);
  return midiToFrequency(targetMidi);
}

juce::StringArray ScaleManager::getAvailableScales() const {
  juce::StringArray names;
  for (const auto &pair : scales) {
    names.add(pair.first);
  }
  return names;
}

float ScaleManager::frequencyToMidi(float freq) {
  return 69.0f + 12.0f * std::log2(freq / 440.0f);
}

float ScaleManager::midiToFrequency(float midiNote) {
  return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}
