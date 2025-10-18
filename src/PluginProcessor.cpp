/*
Copyright 2022 The DDSP-VST Authors.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

     http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/ParamInfo.h"
#include "util/InputUtils.h"

using namespace ddsp;

//==============================================================================
DDSPAudioProcessor::DDSPAudioProcessor (bool st)
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
#endif
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
                          ),
#endif
      singleThreaded (st),
      tree (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Initialize Hackatime tracker
    // Host info will be set later when the plugin is loaded in a DAW
    hackatimeTracker.setHostInfo ("DAW", "Music Production Host");
    hackatimeTracker.setProjectName ("Music Production");
}

DDSPAudioProcessor::~DDSPAudioProcessor() {}

//==============================================================================
const juce::String DDSPAudioProcessor::getName() const { return JucePlugin_Name; }

bool DDSPAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool DDSPAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool DDSPAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double DDSPAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int DDSPAudioProcessor::getNumPrograms()
{
    return 1; // NB: some hosts don't cope very well if you tell them there are 0 programs,
    // so this should be at least 1, even if you're not really implementing programs.
}

int DDSPAudioProcessor::getCurrentProgram() { return 0; }

void DDSPAudioProcessor::setCurrentProgram (int index) {}

const juce::String DDSPAudioProcessor::getProgramName (int index) { return {}; }

void DDSPAudioProcessor::changeProgramName (int index, const juce::String& newName) {}

//==============================================================================
void DDSPAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    reverb.setSampleRate (sampleRate);
    midiProcessor.prepareToPlay (sampleRate, samplesPerBlock);

    DBG ("PrepareToPlay: sampleRate=" + juce::String (sampleRate) + ", blockSize=" + juce::String (samplesPerBlock));
}

void DDSPAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool DDSPAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
#else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

        // This checks if the input layout matches the output layout
#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

void DDSPAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Track MIDI activity
    for (const auto metadata : midiMessages)
    {
        auto message = metadata.getMessage();
        if (message.isNoteOn())
        {
            hackatimeTracker.trackMidiActivity (message.getNoteNumber(), message.getVelocity() / 127.0f);
        }
    }

    // Process MIDI messages
    midiProcessor.processMidiMessages (midiMessages);

    // Get current audio features from MIDI processor
    auto audioFeatures = midiProcessor.getCurrentPredictControlsInput();

    // Calculate RMS and pitch for display
    currentRMS = buffer.getRMSLevel (0, 0, buffer.getNumSamples());
    currentPitch = audioFeatures.f0_hz;

    // Track audio processing activity
    hackatimeTracker.trackAudioProcessing (currentRMS, audioFeatures.f0_hz);

    // Clear input buffer (we'll replace with synthesized audio)
    buffer.clear();

    // For now, just pass through silence or apply simple gain
    // In a real implementation, you would generate audio from the synthesis controls
    // using harmonicSynth and noiseSynth

    // Post-processing: modify output gain + add reverb.
    auto* outputGainParam = tree.getRawParameterValue ("OutputGain");
    if (outputGainParam != nullptr)
    {
        const float outputGain = *outputGainParam;
        buffer.applyGain (juce::Decibels::decibelsToGain (outputGain));
    }

    if (kEnableReverb)
    {
        auto* reverbSizeParam = tree.getRawParameterValue ("ReverbSize");
        auto* reverbDampingParam = tree.getRawParameterValue ("ReverbDamping");
        auto* reverbWetParam = tree.getRawParameterValue ("ReverbWet");

        if (reverbSizeParam != nullptr && reverbDampingParam != nullptr && reverbWetParam != nullptr)
        {
            juce::Reverb::Parameters reverbParams;
            reverbParams.roomSize = *reverbSizeParam;
            reverbParams.damping = *reverbDampingParam;
            reverbParams.wetLevel = *reverbWetParam;
            reverbParams.dryLevel = 1.0f;
            reverb.setParameters (reverbParams);

            if (buffer.getNumChannels() == 1)
                reverb.processMono (buffer.getWritePointer (0), buffer.getNumSamples());
            else if (buffer.getNumChannels() == 2)
                reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples());
        }
    }

    // Convert to stereo if needed
    if (buffer.getNumChannels() > 1)
    {
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
    }
}

//==============================================================================
bool DDSPAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* DDSPAudioProcessor::createEditor() { return new DDSPAudioProcessorEditor (*this); }

//==============================================================================
void DDSPAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Add plugin params to XML.
    auto state = tree.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void DDSPAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState.get() != nullptr)
    {
        if (xmlState->hasTagName (tree.state.getType()))
            tree.replaceState (juce::ValueTree::fromXml (*xmlState));
    }
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DDSPAudioProcessor (kInferenceOnAudioThread); }

// ----------------------------------------- GETTER METHODS ----------------------------------------

float DDSPAudioProcessor::getRMS() const { return currentRMS; }

float DDSPAudioProcessor::getPitch() const { return currentPitch; }

juce::AudioProcessorValueTreeState& DDSPAudioProcessor::getValueTree() { return tree; }

ddsp::HackatimeTracker& DDSPAudioProcessor::getHackatimeTracker() { return hackatimeTracker; }
