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

// Version information
#define DDSP_VERSION_MAJOR 1
#define DDSP_VERSION_MINOR 0
#define DDSP_VERSION_PATCH 0
#define DDSP_VERSION_STRING "1.0.0"

struct UpdateInfo
{
    juce::String version;
    juce::String downloadUrl;
    juce::String releaseNotes;
    juce::String publishedDate;
    bool isNewer = false;
};

class UpdateChecker : public juce::Thread,
                      public juce::URL::DownloadTask::Listener
{
public:
    enum class UpdateStatus
    {
        Idle,
        Checking,
        UpdateAvailable,
        NoUpdateAvailable,
        Error
    };

    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void updateCheckCompleted (UpdateStatus status, const UpdateInfo& info) = 0;
    };

    UpdateChecker();
    ~UpdateChecker() override;

    void checkForUpdates();
    void addListener (Listener* listener);
    void removeListener (Listener* listener);

    UpdateStatus getStatus() const { return status; }
    UpdateInfo getLatestUpdateInfo() const { return latestUpdate; }

    static juce::String getCurrentVersion() { return DDSP_VERSION_STRING; }
    static bool isVersionNewer (const juce::String& version1, const juce::String& version2);

private:
    void run() override;
    void finished (juce::URL::DownloadTask* task, bool success) override;
    void progress (juce::URL::DownloadTask* task, juce::int64 bytesDownloaded, juce::int64 totalLength) override;

    void parseGitHubRelease (const juce::String& jsonResponse);
    void notifyListeners (UpdateStatus status, const UpdateInfo& info);

    juce::ListenerList<Listener> listeners;
    UpdateStatus status = UpdateStatus::Idle;
    UpdateInfo latestUpdate;
    std::unique_ptr<juce::URL::DownloadTask> downloadTask;

    static constexpr const char* updateUrl = "https://api.github.com/repos/dhamarit/ddsp-vst/releases/latest";

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdateChecker)
};