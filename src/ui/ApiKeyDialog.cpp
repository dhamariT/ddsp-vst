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

#include "ui/ApiKeyDialog.h"
#include "ui/DDSPLookAndFeel.h"
#include "util/Constants.h"

SettingsDialog::SettingsDialog (DDSPAudioProcessor& p) : audioProcessor (p)
{
    // Title
    titleLabel.reset (new juce::Label ("title", "Settings"));
    addAndMakeVisible (titleLabel.get());
    titleLabel->setFont (juce::Font (kFont, 28.0f, juce::Font::bold)
                             .withTypefaceStyle ("Bold")
                             .withExtraKerningFactor (kKerningFactor));
    titleLabel->setJustificationType (juce::Justification::centredLeft);
    titleLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

    // Subtitle
    subtitleLabel.reset (new juce::Label ("subtitle", "Configure your Hackatime experience"));
    addAndMakeVisible (subtitleLabel.get());
    subtitleLabel->setFont (juce::Font (kFont, kTextSize, juce::Font::plain)
                                .withTypefaceStyle ("Regular")
                                .withExtraKerningFactor (kKerningFactor));
    subtitleLabel->setJustificationType (juce::Justification::centredLeft);
    subtitleLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour).withAlpha (0.7f));

    // Tab buttons
    apiKeyTabButton.reset (new juce::TextButton ("API Key"));
    addAndMakeVisible (apiKeyTabButton.get());
    apiKeyTabButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kMagenta));
    apiKeyTabButton->setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    apiKeyTabButton->onClick = [this] { switchTab (0); };

    preferencesTabButton.reset (new juce::TextButton ("Preferences"));
    addAndMakeVisible (preferencesTabButton.get());
    preferencesTabButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kGrey).darker (0.2f));
    preferencesTabButton->setColour (juce::TextButton::textColourOffId, juce::Colour (DDSPColourPalette::kLabelTextColour));
    preferencesTabButton->onClick = [this] { switchTab (1); };

    aboutTabButton.reset (new juce::TextButton ("About"));
    addAndMakeVisible (aboutTabButton.get());
    aboutTabButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kGrey).darker (0.2f));
    aboutTabButton->setColour (juce::TextButton::textColourOffId, juce::Colour (DDSPColourPalette::kLabelTextColour));
    aboutTabButton->onClick = [this] { switchTab (2); };

    // === API KEY TAB COMPONENTS ===
    apiSectionLabel.reset (new juce::Label ("apiSection", "Your API Key"));
    addAndMakeVisible (apiSectionLabel.get());
    apiSectionLabel->setFont (juce::Font (kFont, 16.0f, juce::Font::bold)
                                  .withTypefaceStyle ("Bold")
                                  .withExtraKerningFactor (kKerningFactor));
    apiSectionLabel->setJustificationType (juce::Justification::centredLeft);
    apiSectionLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

    apiInstructionLabel.reset (new juce::Label ("apiInstruction",
        "Enter your Hackatime API key to track your music production time.\n"
        "Don't have one? Click 'Get API Key' to create a free account."));
    addAndMakeVisible (apiInstructionLabel.get());
    apiInstructionLabel->setFont (juce::Font (kFont, kTextSize, juce::Font::plain)
                                       .withTypefaceStyle ("Regular")
                                       .withExtraKerningFactor (kKerningFactor));
    apiInstructionLabel->setJustificationType (juce::Justification::topLeft);
    apiInstructionLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour).withAlpha (0.7f));

    // API Key editor
    apiKeyEditor.reset (new juce::TextEditor ("apiKeyEditor"));
    addAndMakeVisible (apiKeyEditor.get());
    apiKeyEditor->setMultiLine (false);
    apiKeyEditor->setReturnKeyStartsNewLine (false);
    apiKeyEditor->setReadOnly (false);
    apiKeyEditor->setScrollbarsShown (false);
    apiKeyEditor->setCaretVisible (true);
    apiKeyEditor->setPopupMenuEnabled (true);
    apiKeyEditor->setColour (juce::TextEditor::backgroundColourId, juce::Colours::white);
    apiKeyEditor->setColour (juce::TextEditor::textColourId, juce::Colours::black);
    apiKeyEditor->setColour (juce::TextEditor::outlineColourId, juce::Colour (DDSPColourPalette::kDarkerGrey));
    apiKeyEditor->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (DDSPColourPalette::kMagenta));
    apiKeyEditor->setTextToShowWhenEmpty ("Enter your Hackatime API key here", juce::Colours::grey);
    apiKeyEditor->onReturnKey = [this] { onSubmit(); };
    apiKeyEditor->onTextChange = [this] { onTextChanged(); };

    // Toggle visibility button (eye icon)
    toggleVisibilityButton.reset (new juce::TextButton ("👁"));
    addAndMakeVisible (toggleVisibilityButton.get());
    toggleVisibilityButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kGrey).darker (0.1f));
    toggleVisibilityButton->setColour (juce::TextButton::textColourOffId, juce::Colour (DDSPColourPalette::kLabelTextColour));
    toggleVisibilityButton->onClick = [this] { toggleApiKeyVisibility(); };

    // Submit button
    submitButton.reset (new juce::TextButton ("Save"));
    addAndMakeVisible (submitButton.get());
    submitButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kMagenta));
    submitButton->setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    submitButton->onClick = [this] { onSubmit(); };

    // Get API Key button
    getLinkButton.reset (new juce::HyperlinkButton ("Get API Key", juce::URL ("https://hackatime.hackclub.com/")));
    addAndMakeVisible (getLinkButton.get());
    getLinkButton->setJustificationType (juce::Justification::centred);

    // Load saved API key if it exists
    loadSavedApiKey();

    // === PREFERENCES TAB COMPONENTS ===
    prefsSectionLabel.reset (new juce::Label ("prefsSection", "Preferences"));
    addAndMakeVisible (prefsSectionLabel.get());
    prefsSectionLabel->setFont (juce::Font (kFont, 16.0f, juce::Font::bold)
                                    .withTypefaceStyle ("Bold")
                                    .withExtraKerningFactor (kKerningFactor));
    prefsSectionLabel->setJustificationType (juce::Justification::centredLeft);
    prefsSectionLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

    autoTrackToggle.reset (new juce::ToggleButton());
    addAndMakeVisible (autoTrackToggle.get());
    autoTrackToggle->setToggleState (true, juce::dontSendNotification);
    autoTrackToggle->setColour (juce::ToggleButton::tickColourId, juce::Colour (DDSPColourPalette::kMagenta));
    autoTrackToggle->setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (DDSPColourPalette::kDarkerGrey));

    autoTrackLabel.reset (new juce::Label ("autoTrackLabel", "Auto-track time"));
    addAndMakeVisible (autoTrackLabel.get());
    autoTrackLabel->setFont (juce::Font (kFont, kTextSize, juce::Font::bold)
                                 .withTypefaceStyle ("Bold")
                                 .withExtraKerningFactor (kKerningFactor));
    autoTrackLabel->setJustificationType (juce::Justification::centredLeft);
    autoTrackLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

    autoTrackDesc.reset (new juce::Label ("autoTrackDesc", "Automatically track time when plugin is active"));
    addAndMakeVisible (autoTrackDesc.get());
    autoTrackDesc->setFont (juce::Font (kFont, kTextSize - 1.0f, juce::Font::plain)
                                .withTypefaceStyle ("Regular")
                                .withExtraKerningFactor (kKerningFactor));
    autoTrackDesc->setJustificationType (juce::Justification::centredLeft);
    autoTrackDesc->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour).withAlpha (0.6f));

    // === ABOUT TAB COMPONENTS ===
    aboutSectionLabel.reset (new juce::Label ("aboutSection", "About"));
    addAndMakeVisible (aboutSectionLabel.get());
    aboutSectionLabel->setFont (juce::Font (kFont, 16.0f, juce::Font::bold)
                                    .withTypefaceStyle ("Bold")
                                    .withExtraKerningFactor (kKerningFactor));
    aboutSectionLabel->setJustificationType (juce::Justification::centredLeft);
    aboutSectionLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

    versionLabel.reset (new juce::Label ("versionLabel", "Version"));
    addAndMakeVisible (versionLabel.get());
    versionLabel->setFont (juce::Font (kFont, kTextSize, juce::Font::plain)
                               .withTypefaceStyle ("Regular")
                               .withExtraKerningFactor (kKerningFactor));
    versionLabel->setJustificationType (juce::Justification::centredLeft);
    versionLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour).withAlpha (0.7f));

    versionValueLabel.reset (new juce::Label ("versionValue", UpdateChecker::getCurrentVersion()));
    addAndMakeVisible (versionValueLabel.get());
    versionValueLabel->setFont (juce::Font (kFont, kTextSize, juce::Font::bold)
                                    .withTypefaceStyle ("Bold")
                                    .withExtraKerningFactor (kKerningFactor));
    versionValueLabel->setJustificationType (juce::Justification::centredRight);
    versionValueLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

    // Update status label
    updateStatusLabel.reset (new juce::Label ("updateStatus", ""));
    addAndMakeVisible (updateStatusLabel.get());
    updateStatusLabel->setFont (juce::Font (kFont, kTextSize - 1.0f, juce::Font::plain)
                                    .withTypefaceStyle ("Regular")
                                    .withExtraKerningFactor (kKerningFactor));
    updateStatusLabel->setJustificationType (juce::Justification::centredLeft);
    updateStatusLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour).withAlpha (0.7f));

    // Check update button
    checkUpdateButton.reset (new juce::TextButton ("Check for Updates"));
    addAndMakeVisible (checkUpdateButton.get());
    checkUpdateButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kMagenta));
    checkUpdateButton->setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    checkUpdateButton->onClick = [this] { checkForUpdates(); };

    // Update info label (hidden by default)
    updateInfoLabel.reset (new juce::Label ("updateInfo", ""));
    addAndMakeVisible (updateInfoLabel.get());
    updateInfoLabel->setFont (juce::Font (kFont, kTextSize - 1.0f, juce::Font::plain)
                                  .withTypefaceStyle ("Regular")
                                  .withExtraKerningFactor (kKerningFactor));
    updateInfoLabel->setJustificationType (juce::Justification::topLeft);
    updateInfoLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour).withAlpha (0.8f));
    updateInfoLabel->setVisible (false);

    // Download update button (hidden by default)
    downloadUpdateButton.reset (new juce::HyperlinkButton ("Download Update", juce::URL ("")));
    addAndMakeVisible (downloadUpdateButton.get());
    downloadUpdateButton->setJustificationType (juce::Justification::centredLeft);
    downloadUpdateButton->setVisible (false);

    licenseLabel.reset (new juce::Label ("license", "Licensed under Apache License 2.0\nCopyright 2022 The DDSP-VST Authors"));
    addAndMakeVisible (licenseLabel.get());
    licenseLabel->setFont (juce::Font (kFont, kTextSize - 1.0f, juce::Font::plain)
                               .withTypefaceStyle ("Regular")
                               .withExtraKerningFactor (kKerningFactor));
    licenseLabel->setJustificationType (juce::Justification::topLeft);
    licenseLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour).withAlpha (0.6f));

    githubButton.reset (new juce::HyperlinkButton ("View on GitHub", juce::URL ("https://github.com/magenta/ddsp-vst")));
    addAndMakeVisible (githubButton.get());
    githubButton->setJustificationType (juce::Justification::centredLeft);

    // Close button
    closeButton.reset (new juce::TextButton ("Close"));
    addAndMakeVisible (closeButton.get());
    closeButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kGrey).darker (0.1f));
    closeButton->setColour (juce::TextButton::textColourOffId, juce::Colour (DDSPColourPalette::kLabelTextColour));
    closeButton->onClick = [this] { dismiss(); };

    // Setup update checker
    updateChecker.addListener (this);

    // Start with API Key tab visible
    switchTab (0);
}

SettingsDialog::~SettingsDialog()
{
    titleLabel = nullptr;
    subtitleLabel = nullptr;
    apiKeyTabButton = nullptr;
    preferencesTabButton = nullptr;
    aboutTabButton = nullptr;
    apiSectionLabel = nullptr;
    apiInstructionLabel = nullptr;
    apiKeyEditor = nullptr;
    toggleVisibilityButton = nullptr;
    submitButton = nullptr;
    getLinkButton = nullptr;
    prefsSectionLabel = nullptr;
    autoTrackToggle = nullptr;
    autoTrackLabel = nullptr;
    autoTrackDesc = nullptr;
    aboutSectionLabel = nullptr;
    versionLabel = nullptr;
    versionValueLabel = nullptr;
    licenseLabel = nullptr;
    githubButton = nullptr;
    closeButton = nullptr;
}

void SettingsDialog::paint (juce::Graphics& g)
{
    // Draw semi-transparent black overlay
    g.fillAll (juce::Colours::black.withAlpha (0.8f));

    // Draw dialog box
    auto bounds = getLocalBounds();
    auto dialogWidth = 600;
    auto dialogHeight = 450;
    auto dialogBounds = juce::Rectangle<int> (
        (bounds.getWidth() - dialogWidth) / 2,
        (bounds.getHeight() - dialogHeight) / 2,
        dialogWidth,
        dialogHeight
    );

    // Create rounded rectangle path for dialog
    juce::Path dialogPath;
    dialogPath.addRoundedRectangle (dialogBounds.getX(),
                                    dialogBounds.getY(),
                                    dialogBounds.getWidth(),
                                    dialogBounds.getHeight(),
                                    kRoundedRectangleCornerSize,
                                    kRoundedRectangleCornerSize,
                                    true, true, true, true);

    // Draw drop shadow
    juce::DropShadow ds (juce::Colours::black.withMultipliedAlpha (0.4f), 4, juce::Point<int> (0, 0));
    ds.drawForPath (g, dialogPath);

    // Dialog background
    g.setColour (juce::Colour (DDSPColourPalette::kGrey));
    g.fillPath (dialogPath);
}

void SettingsDialog::resized()
{
    auto bounds = getLocalBounds();
    auto dialogWidth = 600;
    auto dialogHeight = 450;
    auto dialogBounds = juce::Rectangle<int> (
        (bounds.getWidth() - dialogWidth) / 2,
        (bounds.getHeight() - dialogHeight) / 2,
        dialogWidth,
        dialogHeight
    ).reduced (kPadding * 4);

    auto area = dialogBounds;

    // Header
    auto headerArea = area.removeFromTop (60);
    titleLabel->setBounds (headerArea.removeFromTop (32));
    subtitleLabel->setBounds (headerArea);

    area.removeFromTop (kPadding * 2);

    // Tab buttons
    auto tabArea = area.removeFromTop (36);
    auto tabButtonWidth = 120;
    apiKeyTabButton->setBounds (tabArea.removeFromLeft (tabButtonWidth));
    tabArea.removeFromLeft (kPadding);
    preferencesTabButton->setBounds (tabArea.removeFromLeft (tabButtonWidth));
    tabArea.removeFromLeft (kPadding);
    aboutTabButton->setBounds (tabArea.removeFromLeft (tabButtonWidth));

    area.removeFromTop (kPadding * 2);

    // Content area
    auto contentArea = area.removeFromBottom (area.getHeight() - 50);

    // === API KEY TAB LAYOUT ===
    if (currentTab == 0)
    {
        apiSectionLabel->setBounds (contentArea.removeFromTop (24));
        contentArea.removeFromTop (kPadding);

        apiInstructionLabel->setBounds (contentArea.removeFromTop (50));
        contentArea.removeFromTop (kPadding * 2);

        // API key input row
        auto inputRow = contentArea.removeFromTop (36);
        toggleVisibilityButton->setBounds (inputRow.removeFromRight (36));
        inputRow.removeFromRight (kPadding);
        apiKeyEditor->setBounds (inputRow);

        contentArea.removeFromTop (kPadding * 2);

        // Button row
        auto buttonRow = contentArea.removeFromTop (36);

        juce::FlexBox fbButtons;
        fbButtons.flexWrap = juce::FlexBox::Wrap::noWrap;
        fbButtons.flexDirection = juce::FlexBox::Direction::row;
        fbButtons.justifyContent = juce::FlexBox::JustifyContent::flexStart;
        fbButtons.alignItems = juce::FlexBox::AlignItems::center;

        fbButtons.items.add (juce::FlexItem (*getLinkButton)
                                .withWidth (120)
                                .withHeight (36)
                                .withMargin (juce::FlexItem::Margin (0, kPadding * 2, 0, 0)));
        fbButtons.items.add (juce::FlexItem (*submitButton)
                                .withWidth (120)
                                .withHeight (36));

        fbButtons.performLayout (buttonRow);
    }
    // === PREFERENCES TAB LAYOUT ===
    else if (currentTab == 1)
    {
        prefsSectionLabel->setBounds (contentArea.removeFromTop (24));
        contentArea.removeFromTop (kPadding * 2);

        auto prefRow = contentArea.removeFromTop (50);
        autoTrackToggle->setBounds (prefRow.removeFromLeft (24));
        prefRow.removeFromLeft (kPadding);

        auto labelArea = prefRow;
        autoTrackLabel->setBounds (labelArea.removeFromTop (20));
        autoTrackDesc->setBounds (labelArea);
    }
    // === ABOUT TAB LAYOUT ===
    else if (currentTab == 2)
    {
        aboutSectionLabel->setBounds (contentArea.removeFromTop (24));
        contentArea.removeFromTop (kPadding);

        // Version row
        auto versionRow = contentArea.removeFromTop (24);
        versionLabel->setBounds (versionRow.removeFromLeft (versionRow.getWidth() / 2));
        versionValueLabel->setBounds (versionRow);

        contentArea.removeFromTop (kPadding);

        // Update check row
        auto updateRow = contentArea.removeFromTop (24);
        updateStatusLabel->setBounds (updateRow.removeFromLeft (250));
        checkUpdateButton->setBounds (updateRow.removeFromRight (150));

        // Update info (if visible)
        if (updateInfoLabel->isVisible())
        {
            contentArea.removeFromTop (kPadding);
            updateInfoLabel->setBounds (contentArea.removeFromTop (60));
        }

        // Download button (if visible)
        if (downloadUpdateButton->isVisible())
        {
            contentArea.removeFromTop (kPadding);
            downloadUpdateButton->setBounds (contentArea.removeFromTop (24));
        }

        contentArea.removeFromTop (kPadding * 2);

        // License
        licenseLabel->setBounds (contentArea.removeFromTop (40));
        contentArea.removeFromTop (kPadding);

        // GitHub button
        githubButton->setBounds (contentArea.removeFromTop (24));
    }

    // Close button (bottom right)
    closeButton->setBounds (area.removeFromRight (120).removeFromBottom (36));
}

void SettingsDialog::switchTab (int tabIndex)
{
    currentTab = tabIndex;

    // Update button colors
    auto activeColor = juce::Colour (DDSPColourPalette::kMagenta);
    auto inactiveColor = juce::Colour (DDSPColourPalette::kGrey).darker (0.2f);

    apiKeyTabButton->setColour (juce::TextButton::buttonColourId, currentTab == 0 ? activeColor : inactiveColor);
    preferencesTabButton->setColour (juce::TextButton::buttonColourId, currentTab == 1 ? activeColor : inactiveColor);
    aboutTabButton->setColour (juce::TextButton::buttonColourId, currentTab == 2 ? activeColor : inactiveColor);

    apiKeyTabButton->setColour (juce::TextButton::textColourOffId, currentTab == 0 ? juce::Colours::white : juce::Colour (DDSPColourPalette::kLabelTextColour));
    preferencesTabButton->setColour (juce::TextButton::textColourOffId, currentTab == 1 ? juce::Colours::white : juce::Colour (DDSPColourPalette::kLabelTextColour));
    aboutTabButton->setColour (juce::TextButton::textColourOffId, currentTab == 2 ? juce::Colours::white : juce::Colour (DDSPColourPalette::kLabelTextColour));

    // Show/hide components
    apiSectionLabel->setVisible (currentTab == 0);
    apiInstructionLabel->setVisible (currentTab == 0);
    apiKeyEditor->setVisible (currentTab == 0);
    toggleVisibilityButton->setVisible (currentTab == 0);
    submitButton->setVisible (currentTab == 0);
    getLinkButton->setVisible (currentTab == 0);

    prefsSectionLabel->setVisible (currentTab == 1);
    autoTrackToggle->setVisible (currentTab == 1);
    autoTrackLabel->setVisible (currentTab == 1);
    autoTrackDesc->setVisible (currentTab == 1);

    aboutSectionLabel->setVisible (currentTab == 2);
    versionLabel->setVisible (currentTab == 2);
    versionValueLabel->setVisible (currentTab == 2);
    updateStatusLabel->setVisible (currentTab == 2);
    checkUpdateButton->setVisible (currentTab == 2);
    updateInfoLabel->setVisible (currentTab == 2 && updateInfoLabel->isVisible());
    downloadUpdateButton->setVisible (currentTab == 2 && downloadUpdateButton->isVisible());
    licenseLabel->setVisible (currentTab == 2);
    githubButton->setVisible (currentTab == 2);

    resized();
    repaint();
}

void SettingsDialog::toggleApiKeyVisibility()
{
    showApiKey = !showApiKey;

    if (showApiKey && savedApiKey.isNotEmpty() && !isEditing)
    {
        // Show the actual key
        apiKeyEditor->setText (savedApiKey, false);
        toggleVisibilityButton->setButtonText ("🙈");
    }
    else if (!showApiKey && savedApiKey.isNotEmpty() && !isEditing)
    {
        // Show masked key
        apiKeyEditor->setText (maskedApiKey, false);
        toggleVisibilityButton->setButtonText ("👁");
    }
}

bool SettingsDialog::shouldShow() const
{
    // Try to load API key from properties file
    juce::PropertiesFile::Options options;
    options.applicationName = "DDSPEffect";
    options.filenameSuffix = ".settings";
    options.folderName = "DDSPEffect";
    options.osxLibrarySubFolder = "Application Support";

    juce::PropertiesFile props (options);

    juce::String savedKey = props.getValue ("hackatime_api_key", "");

    return savedKey.isEmpty();
}

void SettingsDialog::dismiss()
{
    setVisible (false);
}

void SettingsDialog::onSubmit()
{
    juce::String apiKey;

    // If user didn't change the masked key, use the saved key
    if (!isEditing && savedApiKey.isNotEmpty())
    {
        apiKey = savedApiKey;
    }
    else
    {
        apiKey = apiKeyEditor->getText().trim();
    }

    if (apiKey.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (
            juce::AlertWindow::WarningIcon,
            "Invalid API Key",
            "Please enter a valid Hackatime API key.",
            "OK"
        );
        return;
    }

    // Save API key to properties file
    juce::PropertiesFile::Options options;
    options.applicationName = "DDSPEffect";
    options.filenameSuffix = ".settings";
    options.folderName = "DDSPEffect";
    options.osxLibrarySubFolder = "Application Support";

    juce::PropertiesFile props (options);
    props.setValue ("hackatime_api_key", apiKey);
    props.saveIfNeeded();

    // Set API key in tracker and enable it
    auto& tracker = audioProcessor.getHackatimeTracker();
    tracker.setApiKey (apiKey);
    tracker.setEnabled (true);

    // Reload the saved key
    loadSavedApiKey();

    // Show success message
    juce::AlertWindow::showMessageBoxAsync (
        juce::AlertWindow::InfoIcon,
        "Success",
        "API key saved successfully!",
        "OK"
    );
}

void SettingsDialog::loadSavedApiKey()
{
    juce::PropertiesFile::Options options;
    options.applicationName = "DDSPEffect";
    options.filenameSuffix = ".settings";
    options.folderName = "DDSPEffect";
    options.osxLibrarySubFolder = "Application Support";

    juce::PropertiesFile props (options);
    savedApiKey = props.getValue ("hackatime_api_key", "");

    if (savedApiKey.isNotEmpty())
    {
        maskedApiKey = maskApiKey (savedApiKey);
        apiKeyEditor->setText (showApiKey ? savedApiKey : maskedApiKey, false);
        isEditing = false;
        toggleVisibilityButton->setButtonText (showApiKey ? "🙈" : "👁");
    }
}

juce::String SettingsDialog::maskApiKey (const juce::String& apiKey)
{
    if (apiKey.length() <= 4)
        return apiKey;

    juce::String masked = apiKey.substring (0, 4);
    for (int i = 4; i < apiKey.length(); i++)
        masked += "x";

    return masked;
}

void SettingsDialog::onTextChanged()
{
    // If text changes and we're not editing yet, mark as editing and clear the field
    if (!isEditing && savedApiKey.isNotEmpty())
    {
        juce::String currentText = apiKeyEditor->getText();

        // If user starts typing (text is different from masked/unmasked), clear it
        if (currentText != maskedApiKey && currentText != savedApiKey && !currentText.isEmpty())
        {
            isEditing = true;
            showApiKey = true;
            // Clear the masked text so they can type freely
            apiKeyEditor->setText ("", false);
            toggleVisibilityButton->setButtonText ("👁");
        }
    }
}

void SettingsDialog::checkForUpdates()
{
    if (isCheckingUpdate)
        return;

    isCheckingUpdate = true;
    updateStatusLabel->setText ("Checking for updates...", juce::dontSendNotification);
    checkUpdateButton->setEnabled (false);

    updateChecker.checkForUpdates();
}

void SettingsDialog::updateCheckCompleted (UpdateChecker::UpdateStatus status, const UpdateInfo& info)
{
    isCheckingUpdate = false;
    checkUpdateButton->setEnabled (true);

    switch (status)
    {
        case UpdateChecker::UpdateStatus::UpdateAvailable:
        {
            updateStatusLabel->setText ("Update available: v" + info.version, juce::dontSendNotification);
            updateStatusLabel->setColour (juce::Label::textColourId, juce::Colours::green);

            // Show update info
            juce::String infoText = "New version available: " + info.version;
            if (info.releaseNotes.isNotEmpty())
            {
                infoText += "\n\nRelease Notes:\n" + info.releaseNotes.substring (0, 200);
                if (info.releaseNotes.length() > 200)
                    infoText += "...";
            }
            updateInfoLabel->setText (infoText, juce::dontSendNotification);
            updateInfoLabel->setVisible (true);

            // Show download button
            downloadUpdateButton->setURL (juce::URL (info.downloadUrl));
            downloadUpdateButton->setVisible (true);

            resized();
            break;
        }

        case UpdateChecker::UpdateStatus::NoUpdateAvailable:
        {
            updateStatusLabel->setText ("You're up to date!", juce::dontSendNotification);
            updateStatusLabel->setColour (juce::Label::textColourId, juce::Colours::green);

            updateInfoLabel->setVisible (false);
            downloadUpdateButton->setVisible (false);
            resized();
            break;
        }

        case UpdateChecker::UpdateStatus::Error:
        {
            updateStatusLabel->setText ("Error checking for updates", juce::dontSendNotification);
            updateStatusLabel->setColour (juce::Label::textColourId, juce::Colours::red);

            updateInfoLabel->setVisible (false);
            downloadUpdateButton->setVisible (false);
            resized();
            break;
        }

        default:
            break;
    }
}
