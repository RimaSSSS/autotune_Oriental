/*
  ==============================================================================

    ControlPanel.h
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class ControlPanel : public juce::Component {
public:
  ControlPanel(juce::AudioProcessorValueTreeState &apvts);
  ~ControlPanel() override;

  void paint(juce::Graphics &) override;
  void resized() override;

  juce::ComboBox scaleSelector;
  juce::ComboBox rootSelector;

  // Attachments need to be stored to keep connection alive
  // We will use APVTS attachments for sliders, but ComboBoxes might need manual
  // handling if we want dynamic scale loading, or we can use parameters if we
  // fix the list. For this demo, we'll use a simple listener approach for the
  // scale selector since the list of scales might change (loading JSON).

  std::function<void(const juce::String &)> onScaleChanged;
  std::function<void(int)> onRootChanged;
  std::function<void()> onLoadClicked;

  juce::TextButton loadButton;

private:
  juce::AudioProcessorValueTreeState &apvts;

  juce::Slider amountSlider;
  juce::Label amountLabel;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      amountAttachment;

  juce::Label speedLabel;
  juce::Slider speedSlider;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      speedAttachment;

  juce::Label formantLabel;
  juce::Slider formantSlider;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      formantAttachment;

  juce::Label humanizeLabel;
  juce::Slider humanizeSlider;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
      humanizeAttachment;

  juce::ToggleButton ornamentButton;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
      ornamentAttachment;

  juce::Label scaleLabel;
  juce::Label rootLabel;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ControlPanel)
};
