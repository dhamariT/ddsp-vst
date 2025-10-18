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
#include "PluginProcessor.h"

class ApiKeyDialog : public juce::Component
{
public:
    ApiKeyDialog (DDSPAudioProcessor& processor);
    ~ApiKeyDialog() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    bool shouldShow() const;
    void dismiss();

private:
    DDSPAudioProcessor& audioProcessor;

    std::unique_ptr<juce::Label> titleLabel;
    std::unique_ptr<juce::Label> instructionLabel;
    std::unique_ptr<juce::TextEditor> apiKeyEditor;
    std::unique_ptr<juce::TextButton> submitButton;
    std::unique_ptr<juce::HyperlinkButton> getLinkButton;

    juce::String savedApiKey;
    juce::String maskedApiKey;
    bool isEditing = false;

    void onSubmit();
    void loadSavedApiKey();
    juce::String maskApiKey (const juce::String& apiKey);
    void onTextChanged();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ApiKeyDialog)
};