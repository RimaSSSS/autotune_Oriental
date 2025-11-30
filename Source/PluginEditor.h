/*
  ==============================================================================

    PluginEditor.h
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include "PluginProcessor.h"
#include "UI/ControlPanel.h"
#include "UI/TunerDisplay.h"
#include <JuceHeader.h>

//==============================================================================
/**
 */
class OrientalAutotuneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                             public juce::Timer {
public:
  OrientalAutotuneAudioProcessorEditor(OrientalAutotuneAudioProcessor &);
  ~OrientalAutotuneAudioProcessorEditor() override;

  //==============================================================================
  void paint(juce::Graphics &) override;
  void resized() override;

  // Timer to update UI from Processor state
  void timerCallback() override;

private:
  // This reference is provided as a quick way for your editor to
  // access the processor object that created it.
  OrientalAutotuneAudioProcessor &audioProcessor;

  TunerDisplay tunerDisplay;
  ControlPanel controlPanel;

  std::unique_ptr<juce::FileChooser> fileChooser;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
      OrientalAutotuneAudioProcessorEditor)
};
