/*
  ==============================================================================

    ControlPanel.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "ControlPanel.h"

ControlPanel::ControlPanel(juce::AudioProcessorValueTreeState &state)
    : apvts(state) {
  // Scale Selector
  addAndMakeVisible(scaleLabel);
  scaleLabel.setText("Scale", juce::dontSendNotification);

  addAndMakeVisible(scaleSelector);
  scaleSelector.onChange = [this] {
    if (onScaleChanged)
      onScaleChanged(scaleSelector.getText());
  };

  // Root Selector
  addAndMakeVisible(rootLabel);
  rootLabel.setText("Root", juce::dontSendNotification);

  addAndMakeVisible(rootSelector);
  juce::StringArray notes = {"C",  "C#", "D",  "D#", "E",  "F",
                             "F#", "G",  "G#", "A",  "A#", "B"};
  rootSelector.addItemList(notes, 1);
  rootSelector.setSelectedId(1); // C
  rootSelector.onChange = [this] {
    if (onRootChanged)
      onRootChanged(rootSelector.getSelectedId() - 1);
  };

  // Amount Slider
  addAndMakeVisible(amountLabel);
  amountLabel.setText("Amount", juce::dontSendNotification);

  addAndMakeVisible(amountSlider);
  amountSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  amountSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
  amountAttachment =
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          apvts, "amount", amountSlider);

  // Speed Slider
  addAndMakeVisible(speedLabel);
  speedLabel.setText("Speed", juce::dontSendNotification);

  addAndMakeVisible(speedSlider);
  speedSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  speedSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
  speedAttachment =
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          apvts, "speed", speedSlider);

  // Formant Slider
  addAndMakeVisible(formantLabel);
  formantLabel.setText(
      "Throat", juce::dontSendNotification); // "Throat" is more user-friendly
                                             // than "Formant"

  addAndMakeVisible(formantSlider);
  formantSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  formantSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
  formantAttachment =
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          apvts, "formant", formantSlider);

  // Humanize Slider
  addAndMakeVisible(humanizeLabel);
  humanizeLabel.setText("Humanize", juce::dontSendNotification);

  addAndMakeVisible(humanizeSlider);
  humanizeSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  humanizeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
  humanizeAttachment =
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          apvts, "humanize", humanizeSlider);

  // Ornament Button
  addAndMakeVisible(ornamentButton);
  ornamentButton.setButtonText("Preserve Ornaments");
  ornamentAttachment =
      std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
          apvts, "ornament", ornamentButton);

  // Load Button
  addAndMakeVisible(loadButton);
  loadButton.setButtonText("Load Scales");
  loadButton.onClick = [this] {
    if (onLoadClicked)
      onLoadClicked();
  };
}

ControlPanel::~ControlPanel() {}

void ControlPanel::paint(juce::Graphics &g) {
  g.fillAll(juce::Colours::darkgrey);
}

void ControlPanel::resized() {
  auto area = getLocalBounds().reduced(10);

  auto topRow = area.removeFromTop(40);
  rootLabel.setBounds(topRow.removeFromLeft(40));
  rootSelector.setBounds(topRow.removeFromLeft(60));

  topRow.removeFromLeft(20);
  scaleLabel.setBounds(topRow.removeFromLeft(40));
  scaleSelector.setBounds(topRow.removeFromLeft(100));

  topRow.removeFromLeft(10);
  loadButton.setBounds(topRow);

  area.removeFromTop(20);

  auto sliderRow = area.removeFromTop(100);
  // Split into 4 columns
  int w = sliderRow.getWidth() / 4;

  auto amountArea = sliderRow.removeFromLeft(w);
  amountLabel.setBounds(amountArea.removeFromTop(20));
  amountSlider.setBounds(amountArea);

  auto speedArea = sliderRow.removeFromLeft(w);
  speedLabel.setBounds(speedArea.removeFromTop(20));
  speedSlider.setBounds(speedArea);

  auto formantArea = sliderRow.removeFromLeft(w);
  formantLabel.setBounds(formantArea.removeFromTop(20));
  formantSlider.setBounds(formantArea);

  auto humanizeArea = sliderRow;
  humanizeLabel.setBounds(humanizeArea.removeFromTop(20));
  humanizeSlider.setBounds(humanizeArea);

  area.removeFromTop(10);
  ornamentButton.setBounds(area.removeFromTop(30));
}
