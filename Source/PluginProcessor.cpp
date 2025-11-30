/*
  ==============================================================================

    PluginProcessor.cpp
    Created: 30 Nov 2025
    Author:  Antigravity

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "DSP/PitchCorrector.h"
#include "DSP/PitchDetector.h"
#include "DSP/ScaleManager.h"
#include "PluginEditor.h"

//==============================================================================
OrientalAutotuneAudioProcessor::OrientalAutotuneAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

OrientalAutotuneAudioProcessor::~OrientalAutotuneAudioProcessor() {}

//==============================================================================
const juce::String OrientalAutotuneAudioProcessor::getName() const {
  return JucePlugin_Name;
}

bool OrientalAutotuneAudioProcessor::acceptsMidi() const {
#if JucePlugin_WantsMidiInput
  return true;
#else
  return false;
#endif
}

bool OrientalAutotuneAudioProcessor::producesMidi() const {
#if JucePlugin_ProducesMidiOutput
  return true;
#else
  return false;
#endif
}

bool OrientalAutotuneAudioProcessor::isMidiEffect() const {
#if JucePlugin_IsMidiEffect
  return true;
#else
  return false;
#endif
}

double OrientalAutotuneAudioProcessor::getTailLengthSeconds() const {
  return 0.0;
}

int OrientalAutotuneAudioProcessor::getNumPrograms() {
  return 1; // NB: some hosts don't cope very well if you tell them there are 0
            // programs, so this should be at least 1, even if you're not really
            // implementing programs.
}

int OrientalAutotuneAudioProcessor::getCurrentProgram() { return 0; }

void OrientalAutotuneAudioProcessor::setCurrentProgram(int index) {}

const juce::String OrientalAutotuneAudioProcessor::getProgramName(int index) {
  return {};
}

void OrientalAutotuneAudioProcessor::changeProgramName(
    int index, const juce::String &newName) {}

//==============================================================================
void OrientalAutotuneAudioProcessor::prepareToPlay(double sampleRate,
                                                   int samplesPerBlock) {
  // Use this method as the place to do any pre-playback
  // initialization that you need..
  pitchCorrector.prepare(sampleRate, samplesPerBlock);
}

void OrientalAutotuneAudioProcessor::releaseResources() {
  // When playback stops, you can use this as an opportunity to free up any
  // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool OrientalAutotuneAudioProcessor::isBusesLayoutSupported(
    const BusesLayout &layouts) const {
#if JucePlugin_IsMidiEffect
  juce::ignoreUnused(layouts);
  return true;
#else
  // This is the place where you check if the layout is supported.
  // In this template code we only support mono or stereo.
  // Some plugin hosts, such as certain GarageBand versions, will only
  // load plugins that support stereo bus layouts.
  if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
      layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
    return false;

  // This checks if the input layout matches the output layout
#if !JucePlugin_IsSynth
  if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
    return false;
#endif

  return true;
#endif
}
#endif

void OrientalAutotuneAudioProcessor::processBlock(
    juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midiMessages) {
  juce::ScopedNoDenormals noDenormals;
  auto totalNumInputChannels = getTotalNumInputChannels();
  auto totalNumOutputChannels = getTotalNumOutputChannels();

  // In case we have more outputs than inputs, this code clears any output
  // channels that didn't contain input data, (because these aren't
  // guaranteed to be empty - they may contain garbage).
  // This is here to avoid people getting screaming feedback
  // when they first compile a plugin, but obviously you don't need to keep
  // this code if your algorithm always overwrites all the output channels.
  for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
    buffer.clear(i, 0, buffer.getNumSamples());

  // This is the place where you'd normally do the guts of your plugin's
  // audio processing...
  // Make sure to reset the state if your inner loop is processing
  // the samples and the outer loop is handling the channels.
  // Alternatively, you can process the samples with the channels
  // interleaved by keeping the same state.
  // Process mono or stereo (same pitch correction for both channels based on
  // mono detection)

  // 1. Mix down to mono for detection
  // Simple average of channels or just take left channel
  auto *leftChannel = buffer.getReadPointer(0);

  // 2. Detect Pitch
  float detectedPitch = pitchDetector.detectPitch(
      leftChannel, buffer.getNumSamples(), getSampleRate());
  currentPitchHz = detectedPitch;

  // 3. Determine Target Pitch
  float targetPitch = detectedPitch;
  if (detectedPitch > 0) {
    targetPitch = scaleManager.snapToScale(detectedPitch);
  }
  targetPitchHz = targetPitch;

  // 4. Update Corrector
  pitchCorrector.setTargetPitch(detectedPitch, targetPitch,
                                buffer.getNumSamples());

  float amount = *apvts.getRawParameterValue("amount");
  float speed = *apvts.getRawParameterValue("speed");
  float formant = *apvts.getRawParameterValue("formant");
  float humanize = *apvts.getRawParameterValue("humanize");
  bool ornament = *apvts.getRawParameterValue("ornament") > 0.5f;

  // Unvoiced Detection (Bypass if unvoiced)
  if (pitchDetector.isUnvoiced()) {
    // Smoothly ramp down amount or just set to 0?
    // For now, hard bypass logic, but smoothed by the corrector's internal
    // smoothing
    amount = 0.0f;
  }

  pitchCorrector.setCorrectionAmount(amount);
  pitchCorrector.setSmoothing(speed);
  pitchCorrector.setFormantShift(formant);
  pitchCorrector.setHumanize(humanize);
  pitchCorrector.setOrnamentProtection(ornament);

  // 5. Apply Correction
  // We need to process each channel. PitchCorrector is currently monophonic
  // state. Ideally we'd have one corrector per channel or process mono and
  // copy. For vocal autotune, processing mono and copying to stereo is often
  // acceptable if input is mono. But let's try to process channel 0 and copy to
  // others if input is mono-ish.

  // For this simple implementation, we will process the first channel in-place
  // and copy to others, OR we need multiple correctors.
  // Let's assume mono input for the "Vocal" use case.

  // Create a temp buffer for output
  juce::AudioBuffer<float> tempBuffer;
  tempBuffer.makeCopyOf(buffer);

  // Process channel 0 using Formant Preserving algorithm
  pitchCorrector.processFormantPreserving(tempBuffer.getReadPointer(0),
                                          buffer.getWritePointer(0),
                                          buffer.getNumSamples());

  // Copy to other channels
  for (int i = 1; i < totalNumOutputChannels; ++i) {
    buffer.copyFrom(i, 0, buffer, 0, 0, buffer.getNumSamples());
  }
}

//==============================================================================
bool OrientalAutotuneAudioProcessor::hasEditor() const {
  return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor *OrientalAutotuneAudioProcessor::createEditor() {
  return new OrientalAutotuneAudioProcessorEditor(*this);
}

//==============================================================================
void OrientalAutotuneAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  // You should use this method to store your parameters in the memory block.
  // You could do that either as raw data, or use the XML or ValueTree classes
  // as intermediaries
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void OrientalAutotuneAudioProcessor::setStateInformation(const void *data,
                                                         int sizeInBytes) {
  // You should use this method to restore your parameters from this memory
  // block, whose contents will have been created by the getStateInformation()
  // call.
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));

  if (xmlState.get() != nullptr)
    if (xmlState->hasTagName(apvts.state.getType()))
      apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout
OrientalAutotuneAudioProcessor::createParameterLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout layout;

  // Add parameters here
  layout.add(std::make_unique<juce::AudioParameterFloat>("gain", "Output Gain",
                                                         0.0f, 1.0f, 0.5f));
  layout.add(std::make_unique<juce::AudioParameterFloat>(
      "amount", "Correction Amount", 0.0f, 1.0f, 1.0f));
  layout.add(std::make_unique<juce::AudioParameterFloat>(
      "speed", "Speed", juce::NormalisableRange<float>(0.0f, 1.0f), 0.1f));
  layout.add(std::make_unique<juce::AudioParameterFloat>(
      "formant", "Formant", juce::NormalisableRange<float>(-12.0f, 12.0f),
      0.0f));
  layout.add(std::make_unique<juce::AudioParameterFloat>("humanize", "Humanize",
                                                         0.0f, 1.0f, 0.0f));
  layout.add(std::make_unique<juce::AudioParameterBool>(
      "ornament", "Preserve Ornaments", true));

  return layout;
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new OrientalAutotuneAudioProcessor();
}
