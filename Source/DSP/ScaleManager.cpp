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
  setScale("Chromatic");
}

ScaleManager::~ScaleManager() {}

void ScaleManager::addPredefinedScales() {
  // Chromatic (12-TET)
  Scale chromatic("Chromatic",
                  {0, 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 1100});
  scales[chromatic.name.toStdString()] = chromatic;

  // Major
  Scale major("Major", {0, 200, 400, 500, 700, 900, 1100});
  scales[major.name.toStdString()] = major;

  // Minor
  Scale minor("Minor", {0, 200, 300, 500, 700, 800, 1000});
  scales[minor.name.toStdString()] = minor;

  // Quarter Tone (24-TET)
  Scale quarterTone("Quarter Tone",
                    {0,   50,  100, 150, 200,  250,  300,  350,
                     400, 450, 500, 550, 600,  650,  700,  750,
                     800, 850, 900, 950, 1000, 1050, 1100, 1150});
  scales[quarterTone.name.toStdString()] = quarterTone;

  // Maqam Rast (Authentic)
  // C(0), D(200), E-half-flat(350), F(500), G(700), A-half-flat(850),
  // B-flat(1000)
  Scale rast("Maqam Rast", {0, 200, 350, 500, 700, 850, 1000});
  scales[rast.name.toStdString()] = rast;

  // Maqam Bayati (Authentic)
  // D(0), E-half-flat(150), F(300), G(500), A(700), B-flat(800), C(1000)
  // Note: Bayati 2nd is ~150 cents (3/4 tone). Spec says +70 from 100? -> 170.
  // Let's use 170 for the "Pro" feel.
  Scale bayati("Maqam Bayati", {0, 170, 300, 500, 700, 800, 1000});
  scales[bayati.name.toStdString()] = bayati;

  // Maqam Hijaz (Authentic)
  // D(0), Eb(100), F#(420), G(500), A(700), Bb(800), C(1000)
  // Augmented 2nd is 320 cents!
  Scale hijaz("Maqam Hijaz", {0, 100, 420, 500, 700, 800, 1000});
  scales[hijaz.name.toStdString()] = hijaz;

  // Maqam Saba (Authentic)
  // D(0), E-half-flat(170), F(250), Gb(450), A(700)...
  // Saba is weird. 2nd is ~160. 3rd is ~300. 4th is ~450 (Gb).
  // Spec: 2nd -30 (from 200 -> 170). 3rd -50 (from 300 -> 250).
  Scale saba("Maqam Saba", {0, 170, 250, 450, 700, 800, 1000});
  scales[saba.name.toStdString()] = saba;

  // Maqam Sikah (Authentic)
  // Root E-half-flat.
  // Intervals relative to tonic: 0, 180, 350, 500, 700, 850, 1000.
  Scale sikah("Maqam Sikah", {0, 180, 350, 500, 700, 850, 1000});
  scales[sikah.name.toStdString()] = sikah;

  // Maqam Kurd (Phrygian)
  Scale kurd("Maqam Kurd", {0, 100, 300, 500, 700, 800, 1000});
  scales[kurd.name.toStdString()] = kurd;

  // Maqam Nahawand (Harmonic Minor)
  Scale nahawand("Maqam Nahawand", {0, 200, 300, 500, 700, 800, 1100});
  scales[nahawand.name.toStdString()] = nahawand;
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
          scales[scale.name.toStdString()] = scale;
        }
      }
    }
  }
}

void ScaleManager::setScale(const juce::String &scaleName) {
  std::string name = scaleName.toStdString();
  if (scales.find(name) != scales.end()) {
    currentScale = scales[name];
  }
}

void ScaleManager::setRootNote(int newRootNote) { rootNote = newRootNote % 12; }

float ScaleManager::snapToScale(float inputFreq) {
  if (inputFreq <= 0)
    return inputFreq;

  float inputMidi = frequencyToMidi(inputFreq);

  // Normalize to root
  float relativeMidi = inputMidi - rootNote;
  while (relativeMidi < 0)
    relativeMidi += 12.0f;

  float octave = std::floor(relativeMidi / 12.0f);
  float noteInOctave = relativeMidi - (octave * 12.0f);
  float noteInCents = noteInOctave * 100.0f;

  // Find closest interval
  float minDiff = 10000.0f;
  float bestIntervalCents = 0.0f;
  // int closestIntervalIndex = -1; // Unused for now

  for (size_t i = 0; i < currentScale.intervals.size(); ++i) {
    float interval = currentScale.intervals[i];
    float diff = std::abs(noteInCents - interval);
    // Handle wrap around for 1200 cents (e.g., 1150 cents vs 0 cents)
    if (std::abs(noteInCents - (interval + 1200.0f)) < diff)
      diff = std::abs(noteInCents - (interval + 1200.0f));
    if (std::abs(noteInCents - (interval - 1200.0f)) < diff)
      diff = std::abs(noteInCents - (interval - 1200.0f));

    // Hysteresis
    if (lastMidiNote != -1) {
      // Simple hysteresis: if we are close to the last snapped note, stick to
      // it. We need to compare the current candidate interval with the interval
      // of the last snapped note. But lastMidiNote is an integer (or float in
      // previous code, but declared int in header). Let's cast to float for
      // calculation.

      float lastMidi = (float)lastMidiNote;
      float lastRelative = lastMidi - rootNote;
      while (lastRelative < 0)
        lastRelative += 12.0f;
      float lastOct = std::floor(lastRelative / 12.0f);
      float lastNoteInOct = lastRelative - (lastOct * 12.0f);
      float lastCents = lastNoteInOct * 100.0f;

      // If this interval is close to the last snapped interval
      if (std::abs(interval - lastCents) < 1.0f) {
        diff = std::max(0.0f, diff - 20.0f); // 20 cents bias
      }
    }

    if (diff < minDiff) {
      minDiff = diff;
      bestIntervalCents = interval;
      // closestIntervalIndex = (int)i;
    }
  }

  float targetMidi = rootNote + (octave * 12.0f) + (bestIntervalCents / 100.0f);
  float targetFreq = midiToFrequency(targetMidi);

  // Update last snapped note for hysteresis
  lastMidiNote = (int)std::round(targetMidi);

  return targetFreq;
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
