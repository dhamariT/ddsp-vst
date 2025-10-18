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

#include "util/HackatimeTracker.h"

namespace ddsp
{

HackatimeTracker::HackatimeTracker()
{
    lastActivityTime = std::chrono::steady_clock::now();
    lastHeartbeatTime = std::chrono::steady_clock::now();

    // Start the timer for batched heartbeat sending
    startTimer (kBatchSendInterval_ms);
}

HackatimeTracker::~HackatimeTracker()
{
    stopTimer();
}

void HackatimeTracker::setApiKey (const juce::String& key)
{
    apiKey = key;
}

void HackatimeTracker::setEnabled (bool shouldEnable)
{
    enabled = shouldEnable;
}

void HackatimeTracker::setProjectName (const juce::String& project)
{
    projectName = project;
}

void HackatimeTracker::setHostInfo (const juce::String& hostName_, const juce::String& hostVersion_)
{
    hostName = hostName_;
    hostVersion = hostVersion_;
}

void HackatimeTracker::openDashboard()
{
    juce::URL url ("https://hackatime.hackclub.com/dashboard");
    url.launchInDefaultBrowser();
}

void HackatimeTracker::trackMidiActivity (int noteNumber, float velocity)
{
    if (!enabled || apiKey.isEmpty())
        return;

    midiEventCount++;
    recordActivity();

    if (velocity > 0.0f) // Note on
    {
        isActivelyWorking = true;

        if (shouldSendHeartbeat())
        {
            auto heartbeat = createHeartbeat ("MIDI Input", "coding");
            heartbeat.lines = midiEventCount;
            heartbeat.lineNo = noteNumber;
            heartbeat.isWrite = true;

            std::lock_guard<std::mutex> lock (queueMutex);
            heartbeatQueue.push (heartbeat);
        }
    }
}

void HackatimeTracker::trackParameterChange (const juce::String& parameterName, float value)
{
    if (!enabled || apiKey.isEmpty())
        return;

    recordActivity();
    isActivelyWorking = true;

    if (shouldSendHeartbeat())
    {
        auto heartbeat = createHeartbeat (parameterName, "building");
        heartbeat.isWrite = true;

        std::lock_guard<std::mutex> lock (queueMutex);
        heartbeatQueue.push (heartbeat);
    }
}

void HackatimeTracker::trackAudioProcessing (float rms, float pitch)
{
    if (!enabled || apiKey.isEmpty())
        return;

    currentRMS = rms;
    currentPitch = pitch;

    // Only consider it active work if there's actual audio signal
    if (rms > 0.001f)
    {
        recordActivity();
        isActivelyWorking = true;

        if (shouldSendHeartbeat())
        {
            auto heartbeat = createHeartbeat ("Audio Processing", "coding");
            heartbeat.isWrite = true;

            std::lock_guard<std::mutex> lock (queueMutex);
            heartbeatQueue.push (heartbeat);
        }
    }
}

void HackatimeTracker::trackPluginFocus (bool hasFocus)
{
    if (!enabled || apiKey.isEmpty())
        return;

    hasPluginFocus = hasFocus;

    if (hasFocus)
    {
        recordActivity();

        if (shouldSendHeartbeat())
        {
            auto heartbeat = createHeartbeat ("Plugin Window", "coding");
            heartbeat.isWrite = false;

            std::lock_guard<std::mutex> lock (queueMutex);
            heartbeatQueue.push (heartbeat);
        }
    }
}

void HackatimeTracker::recordActivity()
{
    lastActivityTime = std::chrono::steady_clock::now();
}

bool HackatimeTracker::shouldSendHeartbeat() const
{
    auto now = std::chrono::steady_clock::now();
    auto timeSinceLastHeartbeat = std::chrono::duration_cast<std::chrono::milliseconds> (now - lastHeartbeatTime).count();

    return timeSinceLastHeartbeat >= kHeartbeatInterval_ms;
}

HackatimeTracker::Heartbeat HackatimeTracker::createHeartbeat (const juce::String& entity, const juce::String& category)
{
    Heartbeat hb;

    hb.entity = entity;
    hb.type = "app";
    hb.category = category;
    hb.timestamp = juce::Time::currentTimeMillis() / 1000.0; // Convert to seconds
    hb.project = projectName;
    hb.language = "Audio Production";
    hb.editor = hostName + " " + hostVersion;
    hb.isWrite = false;
    hb.userAgent = "hackatime-vst/1.0";
    hb.lines = 0;
    hb.lineNo = 0;
    hb.branch = "";

    return hb;
}

void HackatimeTracker::sendHeartbeat (const Heartbeat& heartbeat)
{
    if (apiKey.isEmpty())
        return;

    // Construct JSON payload
    juce::var json = new juce::DynamicObject();
    auto* obj = json.getDynamicObject();

    obj->setProperty ("entity", heartbeat.entity);
    obj->setProperty ("type", heartbeat.type);
    obj->setProperty ("category", heartbeat.category);
    obj->setProperty ("time", heartbeat.timestamp);
    obj->setProperty ("project", heartbeat.project);
    obj->setProperty ("language", heartbeat.language);
    obj->setProperty ("is_write", heartbeat.isWrite);

    if (heartbeat.lines > 0)
        obj->setProperty ("lines", heartbeat.lines);

    if (heartbeat.lineNo > 0)
        obj->setProperty ("lineno", heartbeat.lineNo);

    if (heartbeat.branch.isNotEmpty())
        obj->setProperty ("branch", heartbeat.branch);

    juce::String jsonString = juce::JSON::toString (json);

    // Send to Hackatime API
    juce::URL url ("https://api.hackatime.com/api/v1/users/current/heartbeats");

    // Add POST data to URL
    url = url.withPOSTData (jsonString);

    // Build headers string
    juce::String headersString =
        "Authorization: Bearer " + apiKey + "\r\n" +
        "Content-Type: application/json\r\n" +
        "User-Agent: " + heartbeat.userAgent;

    int statusCode = 0;

    // Create POST request
    auto stream = url.createInputStream (
        juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
            .withExtraHeaders (headersString)
            .withConnectionTimeoutMs (5000)
            .withStatusCode (&statusCode)
    );

    if (stream != nullptr)
    {
        juce::String response = stream->readEntireStreamAsString();
        DBG ("Hackatime heartbeat sent (status=" + juce::String (statusCode) + "): " + response);
    }
    else
    {
        DBG ("Failed to send Hackatime heartbeat (status=" + juce::String (statusCode) + ")");
    }
}

void HackatimeTracker::sendBatchedHeartbeats()
{
    std::lock_guard<std::mutex> lock (queueMutex);

    while (!heartbeatQueue.empty())
    {
        auto heartbeat = heartbeatQueue.front();
        heartbeatQueue.pop();
        sendHeartbeat (heartbeat);
    }

    lastHeartbeatTime = std::chrono::steady_clock::now();
}

void HackatimeTracker::timerCallback()
{
    if (!enabled || apiKey.isEmpty())
        return;

    // Check for inactivity
    auto now = std::chrono::steady_clock::now();
    auto timeSinceActivity = std::chrono::duration_cast<std::chrono::milliseconds> (now - lastActivityTime).count();

    if (timeSinceActivity > kInactivityThreshold_ms)
    {
        isActivelyWorking = false;
    }

    // Send any queued heartbeats
    sendBatchedHeartbeats();
}

} // namespace ddsp