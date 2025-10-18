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

ApiKeyDialog::ApiKeyDialog (DDSPAudioProcessor& p) : audioProcessor (p)
{
    // Title label
    titleLabel.reset (new juce::Label ("title", "Hackatime API Key Required"));
    addAndMakeVisible (titleLabel.get());
    titleLabel->setFont (juce::Font (kFont, 20.0f, juce::Font::bold)
                             .withTypefaceStyle ("Bold")
                             .withExtraKerningFactor (kKerningFactor));
    titleLabel->setJustificationType (juce::Justification::centred);
    titleLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

    // Instruction label
    instructionLabel.reset (new juce::Label ("instruction",
        "To track your music production time, please enter your Hackatime API key.\n\n"
        "Don't have one? Click 'Get API Key' to create a free account."));
    addAndMakeVisible (instructionLabel.get());
    instructionLabel->setFont (juce::Font (kFont, kTextSize, juce::Font::plain)
                                   .withTypefaceStyle ("Regular")
                                   .withExtraKerningFactor (kKerningFactor));
    instructionLabel->setJustificationType (juce::Justification::centred);
    instructionLabel->setColour (juce::Label::textColourId, juce::Colour (DDSPColourPalette::kLabelTextColour));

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
    apiKeyEditor->setColour (juce::TextEditor::outlineColourId, juce::Colour (0xffaaaaaa));
    apiKeyEditor->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (DDSPColourPalette::kMagenta));
    apiKeyEditor->setTextToShowWhenEmpty ("Enter your Hackatime API key here", juce::Colours::grey);
    apiKeyEditor->onReturnKey = [this] { onSubmit(); };
    apiKeyEditor->onTextChange = [this] { onTextChanged(); };

    // Load saved API key if it exists
    loadSavedApiKey();

    // Submit button
    submitButton.reset (new juce::TextButton ("Submit"));
    addAndMakeVisible (submitButton.get());
    submitButton->setColour (juce::TextButton::buttonColourId, juce::Colour (DDSPColourPalette::kMagenta));
    submitButton->setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    submitButton->onClick = [this] { onSubmit(); };

    // Get API Key button
    getLinkButton.reset (new juce::HyperlinkButton ("Get API Key", juce::URL ("https://hackatime.hackclub.com/")));
    addAndMakeVisible (getLinkButton.get());
    getLinkButton->setJustificationType(juce::Justification::centred);
}

ApiKeyDialog::~ApiKeyDialog()
{
    titleLabel = nullptr;
    instructionLabel = nullptr;
    apiKeyEditor = nullptr;
    submitButton = nullptr;
}

void ApiKeyDialog::paint (juce::Graphics& g)
{
    // Draw semi-transparent black overlay
    g.fillAll (juce::Colours::black.withAlpha (0.8f));

    // Draw dialog box
    auto bounds = getLocalBounds();
    auto dialogWidth = 500;
    auto dialogHeight = 300;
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

    // Dialog background - use kGrey like other panels
    g.setColour (juce::Colour (DDSPColourPalette::kGrey));
    g.fillPath (dialogPath);
}

void ApiKeyDialog::resized()
{
    auto bounds = getLocalBounds();
    auto dialogWidth = 500;
    auto dialogHeight = 300;
    auto dialogBounds = juce::Rectangle<int> (
        (bounds.getWidth() - dialogWidth) / 2,
        (bounds.getHeight() - dialogHeight) / 2,
        dialogWidth,
        dialogHeight
    ).reduced (kPadding * 4);  // Use consistent padding

    auto area = dialogBounds;

    // Title
    titleLabel->setBounds (area.removeFromTop (40));
    area.removeFromTop (kPadding);

    // Instructions
    instructionLabel->setBounds (area.removeFromTop (80));
    area.removeFromTop (kPadding * 2);

    // API Key input
    apiKeyEditor->setBounds (area.removeFromTop (30));
    area.removeFromTop (kPadding * 2);

    // Buttons - use FlexBox for consistent alignment
    auto buttonArea = area.removeFromTop (40);

    juce::FlexBox fbButtons;
    fbButtons.flexWrap = juce::FlexBox::Wrap::noWrap;
    fbButtons.flexDirection = juce::FlexBox::Direction::row;
    fbButtons.justifyContent = juce::FlexBox::JustifyContent::center;
    fbButtons.alignItems = juce::FlexBox::AlignItems::center;

    fbButtons.items.add (juce::FlexItem (*getLinkButton)
                            .withWidth (150)
                            .withHeight (40)
                            .withMargin (juce::FlexItem::Margin (0, kPadding, 0, 0)));
    fbButtons.items.add (juce::FlexItem (*submitButton)
                            .withWidth (150)
                            .withHeight (40));

    fbButtons.performLayout (buttonArea);
}

bool ApiKeyDialog::shouldShow() const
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

void ApiKeyDialog::dismiss()
{
    setVisible (false);
}

void ApiKeyDialog::onSubmit()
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

    // Dismiss dialog
    dismiss();
}

void ApiKeyDialog::loadSavedApiKey()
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
        apiKeyEditor->setText (maskedApiKey, false);
        isEditing = false;
    }
}

juce::String ApiKeyDialog::maskApiKey (const juce::String& apiKey)
{
    if (apiKey.length() <= 4)
        return apiKey;

    juce::String masked = apiKey.substring (0, 4);
    for (int i = 4; i < apiKey.length(); i++)
        masked += "x";

    return masked;
}

void ApiKeyDialog::onTextChanged()
{
    // If text changes and we're not editing yet, mark as editing and clear the field
    if (!isEditing && savedApiKey.isNotEmpty())
    {
        juce::String currentText = apiKeyEditor->getText();

        // If user starts typing (text is different from masked), clear it
        if (currentText != maskedApiKey && !currentText.isEmpty())
        {
            isEditing = true;
            // Clear the masked text so they can type freely
            apiKeyEditor->setText ("", false);
        }
    }
}
