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
#include "util/UpdateChecker.h"

class SettingsDialog : public juce::Component,
                       public UpdateChecker::Listener
{
public:
    SettingsDialog (DDSPAudioProcessor& processor);
    ~SettingsDialog() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    bool shouldShow() const;
    void dismiss();

private:
    DDSPAudioProcessor& audioProcessor;

    // Tab buttons
    std::unique_ptr<juce::TextButton> apiKeyTabButton;
    std::unique_ptr<juce::TextButton> preferencesTabButton;
    std::unique_ptr<juce::TextButton> aboutTabButton;
    int currentTab = 0;

    // Title
    std::unique_ptr<juce::Label> titleLabel;
    std::unique_ptr<juce::Label> subtitleLabel;

    // API Key tab components
    std::unique_ptr<juce::Label> apiSectionLabel;
    std::unique_ptr<juce::Label> apiInstructionLabel;
    std::unique_ptr<juce::TextEditor> apiKeyEditor;
    std::unique_ptr<juce::TextButton> submitButton;
    std::unique_ptr<juce::TextButton> toggleVisibilityButton;
    std::unique_ptr<juce::HyperlinkButton> getLinkButton;

    juce::String savedApiKey;
    juce::String maskedApiKey;
    bool isEditing = false;
    bool showApiKey = false;

    // Preferences tab components
    std::unique_ptr<juce::Label> prefsSectionLabel;
    std::unique_ptr<juce::ToggleButton> autoTrackToggle;
    std::unique_ptr<juce::Label> autoTrackLabel;
    std::unique_ptr<juce::Label> autoTrackDesc;

    // About tab components
    std::unique_ptr<juce::Label> aboutSectionLabel;
    std::unique_ptr<juce::Label> versionLabel;
    std::unique_ptr<juce::Label> versionValueLabel;
    std::unique_ptr<juce::Label> updateStatusLabel;
    std::unique_ptr<juce::TextButton> checkUpdateButton;
    std::unique_ptr<juce::Label> updateInfoLabel;
    std::unique_ptr<juce::HyperlinkButton> downloadUpdateButton;
    std::unique_ptr<juce::Label> licenseLabel;
    std::unique_ptr<juce::HyperlinkButton> githubButton;

    // Close button
    std::unique_ptr<juce::TextButton> closeButton;

    // Update checker
    UpdateChecker updateChecker;
    bool isCheckingUpdate = false;

    void onSubmit();
    void loadSavedApiKey();
    juce::String maskApiKey (const juce::String& apiKey);
    void onTextChanged();
    void switchTab (int tabIndex);
    void toggleApiKeyVisibility();
    void checkForUpdates();
    void updateCheckCompleted (UpdateChecker::UpdateStatus status, const UpdateInfo& info) override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SettingsDialog)
};

// Keep old name as alias for compatibility
using ApiKeyDialog = SettingsDialog;