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

#include "UpdateChecker.h"

UpdateChecker::UpdateChecker() : juce::Thread ("UpdateChecker")
{
}

UpdateChecker::~UpdateChecker()
{
    stopThread (1000);
}

void UpdateChecker::checkForUpdates()
{
    if (isThreadRunning())
        return;

    status = UpdateStatus::Checking;
    startThread();
}

void UpdateChecker::addListener (Listener* listener)
{
    listeners.add (listener);
}

void UpdateChecker::removeListener (Listener* listener)
{
    listeners.remove (listener);
}

void UpdateChecker::run()
{
    juce::URL url (updateUrl);

    juce::URL::InputStreamOptions options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
        .withConnectionTimeoutMs (5000)
        .withNumRedirectsToFollow (5)
        .withExtraHeaders ("User-Agent: DDSP-VST/" DDSP_VERSION_STRING);

    std::unique_ptr<juce::InputStream> stream (url.createInputStream (options));

    if (stream != nullptr)
    {
        juce::String response = stream->readEntireStreamAsString();

        if (response.isNotEmpty())
        {
            parseGitHubRelease (response);
        }
        else
        {
            status = UpdateStatus::Error;
            notifyListeners (status, latestUpdate);
        }
    }
    else
    {
        status = UpdateStatus::Error;
        notifyListeners (status, latestUpdate);
    }
}

void UpdateChecker::parseGitHubRelease (const juce::String& jsonResponse)
{
    auto json = juce::JSON::parse (jsonResponse);

    if (auto* obj = json.getDynamicObject())
    {
        UpdateInfo info;
        info.version = obj->getProperty ("tag_name").toString().trim();

        // Remove 'v' prefix if present (e.g., "v1.0.0" -> "1.0.0")
        if (info.version.startsWith ("v"))
            info.version = info.version.substring (1);

        info.releaseNotes = obj->getProperty ("body").toString();
        info.publishedDate = obj->getProperty ("published_at").toString();
        info.downloadUrl = obj->getProperty ("html_url").toString();

        // Check if version is newer
        info.isNewer = isVersionNewer (info.version, getCurrentVersion());

        latestUpdate = info;

        if (info.isNewer)
        {
            status = UpdateStatus::UpdateAvailable;
        }
        else
        {
            status = UpdateStatus::NoUpdateAvailable;
        }

        notifyListeners (status, latestUpdate);
    }
    else
    {
        status = UpdateStatus::Error;
        notifyListeners (status, latestUpdate);
    }
}

bool UpdateChecker::isVersionNewer (const juce::String& version1, const juce::String& version2)
{
    // Parse version strings (e.g., "1.2.3")
    auto parseVersion = [] (const juce::String& ver) -> std::array<int, 3>
    {
        juce::StringArray parts;
        parts.addTokens (ver, ".", "");

        std::array<int, 3> nums = {0, 0, 0};
        for (int i = 0; i < juce::jmin (3, parts.size()); ++i)
            nums[i] = parts[i].getIntValue();

        return nums;
    };

    auto v1 = parseVersion (version1);
    auto v2 = parseVersion (version2);

    // Compare major.minor.patch
    for (int i = 0; i < 3; ++i)
    {
        if (v1[i] > v2[i])
            return true;
        if (v1[i] < v2[i])
            return false;
    }

    return false; // Versions are equal
}

void UpdateChecker::notifyListeners (UpdateStatus newStatus, const UpdateInfo& info)
{
    juce::MessageManager::callAsync ([this, newStatus, info]()
    {
        listeners.call ([newStatus, info] (Listener& l)
        {
            l.updateCheckCompleted (newStatus, info);
        });
    });
}

void UpdateChecker::finished (juce::URL::DownloadTask* task, bool success)
{
    (void) task;
    (void) success;
}

void UpdateChecker::progress (juce::URL::DownloadTask* task, juce::int64 bytesDownloaded, juce::int64 totalLength)
{
    (void) task;
    (void) bytesDownloaded;
    (void) totalLength;
}