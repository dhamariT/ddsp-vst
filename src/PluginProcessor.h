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

#pragma once

#include "JuceHeader.h"

#include "audio/MidiInputProcessor.h"
#include "util/HackatimeTracker.h"

//==============================================================================
/**
*/
class DDSPAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    DDSPAudioProcessor (bool singleThreaded);
    ~DDSPAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
#endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Getters.
    float getRMS() const;
    float getPitch() const;
    juce::AudioProcessorValueTreeState& getValueTree();
    ddsp::HackatimeTracker& getHackatimeTracker();

private:
    bool singleThreaded = false;

    // Param state.
    juce::AudioProcessorValueTreeState tree;

    // Audio processing components
    ddsp::MidiInputProcessor midiProcessor;
    juce::Reverb reverb;

    // Activity tracking
    ddsp::HackatimeTracker hackatimeTracker;

    // Audio metrics
    float currentRMS = 0.0f;
    float currentPitch = 0.0f;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DDSPAudioProcessor)
};
