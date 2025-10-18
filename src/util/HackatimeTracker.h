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
#include <chrono>
#include <queue>
#include <mutex>

namespace ddsp
{

/**
 * Tracks DAW activity and sends heartbeats to Hackatime API
 *
 * This class monitors:
 * - MIDI input activity
 * - Parameter changes
 * - Audio processing activity
 * - Project/session information
 */
class HackatimeTracker : public juce::Timer
{
public:
    HackatimeTracker();
    ~HackatimeTracker() override;

    // Configuration
    void setApiKey (const juce::String& key);
    void setEnabled (bool enabled);
    void setProjectName (const juce::String& project);

    // Activity tracking
    void trackMidiActivity (int noteNumber, float velocity);
    void trackParameterChange (const juce::String& parameterName, float value);
    void trackAudioProcessing (float rms, float pitch);
    void trackPluginFocus (bool hasFocus);

    // Session info
    void setHostInfo (const juce::String& hostName, const juce::String& hostVersion);

    // Open Hackatime dashboard
    void openDashboard();

private:
    struct Heartbeat
    {
        juce::String entity;        // File/Project being worked on
        juce::String type;          // "app" or "domain"
        juce::String category;      // "coding", "building", "debugging", etc.
        double timestamp;           // UNIX timestamp
        juce::String project;       // Project name
        juce::String language;      // "Audio Production", "MIDI", etc.
        juce::String editor;        // DAW name
        bool isWrite;              // True if actively creating/modifying
        juce::String userAgent;    // "hackatime-vst/1.0"

        int lines;                 // Number of MIDI events or audio samples
        int lineNo;                // Current playhead position
        juce::String branch;       // Could be session/take name
    };

    // Timer callback - sends batched heartbeats
    void timerCallback() override;

    // Send heartbeat to Hackatime API
    void sendHeartbeat (const Heartbeat& heartbeat);
    void sendBatchedHeartbeats();

    // Create heartbeat from current state
    Heartbeat createHeartbeat (const juce::String& entity, const juce::String& category);

    // Activity tracking
    void recordActivity();
    bool shouldSendHeartbeat() const;

    // State
    juce::String apiKey;
    bool enabled = false;
    juce::String projectName = "Unknown Project";
    juce::String hostName = "Unknown DAW";
    juce::String hostVersion = "1.0";

    // Activity tracking
    std::chrono::steady_clock::time_point lastActivityTime;
    std::chrono::steady_clock::time_point lastHeartbeatTime;

    float currentRMS = 0.0f;
    float currentPitch = 0.0f;
    int midiEventCount = 0;
    bool hasPluginFocus = false;
    bool isActivelyWorking = false;

    // Heartbeat batching
    std::queue<Heartbeat> heartbeatQueue;
    std::mutex queueMutex;

    static constexpr int kHeartbeatInterval_ms = 120000; // 2 minutes (standard WakaTime interval)
    static constexpr int kBatchSendInterval_ms = 10000;  // 10 seconds
    static constexpr int kInactivityThreshold_ms = 300000; // 5 minutes

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HackatimeTracker)
};

} // namespace ddsp