/*
  ==============================================================================

    PluginEditor.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PluginEditor.h"
#include "PluginProcessor.h"

//==============================================================================
OrientalAutotuneAudioProcessorEditor::OrientalAutotuneAudioProcessorEditor(
    OrientalAutotuneAudioProcessor &p)
    : AudioProcessorEditor(&p), audioProcessor(p), controlPanel(p.getAPVTS()) {
  // Make sure that before the constructor has finished, you've set the
  // editor's size to whatever you need it to be.
  setSize(400, 400);

  addAndMakeVisible(tunerDisplay);
  addAndMakeVisible(controlPanel);

  // Setup callbacks for ControlPanel
  controlPanel.onScaleChanged = [this](const juce::String &scaleName) {
    audioProcessor.getScaleManager().setCurrentScale(scaleName);
  };

  controlPanel.onRootChanged = [this](int rootIndex) {
    audioProcessor.getScaleManager().setRootNote(rootIndex);
  };

  controlPanel.onLoadClicked = [this] {
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select Scales Directory",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory));

    auto folderChooserFlags = juce::FileBrowserComponent::openMode |
                              juce::FileBrowserComponent::canSelectDirectories;

    fileChooser->launchAsync(
        folderChooserFlags, [this](const juce::FileChooser &fc) {
          auto file = fc.getResult();
          if (file.exists()) {
            audioProcessor.getScaleManager().loadScalesFromDirectory(file);

            // Refresh UI
            controlPanel.scaleSelector.clear();
            controlPanel.scaleSelector.addItemList(
                audioProcessor.getScaleManager().getAvailableScales(), 1);
            controlPanel.scaleSelector.setSelectedId(1);
          }
        });
  };

  // Populate scale selector
  controlPanel.scaleSelector.addItemList(
      audioProcessor.getScaleManager().getAvailableScales(), 1);
  controlPanel.scaleSelector.setSelectedId(1); // Default

  startTimerHz(30); // UI update rate
}

OrientalAutotuneAudioProcessorEditor::~OrientalAutotuneAudioProcessorEditor() {}

//==============================================================================
void OrientalAutotuneAudioProcessorEditor::paint(juce::Graphics &g) {
  // (Our component is opaque, so we must completely fill the background with a
  // solid colour)
  g.fillAll(
      getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void OrientalAutotuneAudioProcessorEditor::resized() {
  auto area = getLocalBounds();
  tunerDisplay.setBounds(area.removeFromTop(150));
  controlPanel.setBounds(area);
}

void OrientalAutotuneAudioProcessorEditor::timerCallback() {
  tunerDisplay.setPitch(audioProcessor.getCurrentPitch(),
                        audioProcessor.getTargetPitch());
}
