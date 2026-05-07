/*
  ==============================================================================

    TrackStateStore.h
    Created: 4 Mar 2026 6:02:27am
    Author:  ashma

  ==============================================================================
*/

/**
 Responsible for persisting track specific state information between application sessions

 Stored information includes:
 - Hot cue positions
 - EQ settings (original and last values)

 Data is saved to JSON files in the user's application data directory
 */

#pragma once

#include <JuceHeader.h>
#include <map>
#include <vector>

class TrackStateStore
{
public:
    struct EQState
    {
        float originalLow = 0.0f;
        float originalMid = 0.0f;
        float originalHigh = 0.0f;

        float lastLow = 0.0f;
        float lastMid = 0.0f;
        float lastHigh = 0.0f;
    };

    // Purpose: Construct the track state store
    // Inputs: None Outputs: None
    TrackStateStore();

    // Purpose: Retrieve hot cues for a track
    // Inputs: trackFile - audio file associated with cues
    // Outputs: Vector of cue positions in seconds
    std::vector<double> getHotCuesForTrack(const juce::File& trackFile) const;

    // Purpose: Save hot cues for a track
    // Inputs: trackFile - associated audio file
    //         cues - vector of cue positions
    // Outputs: None
    void setHotCuesForTrack(const juce::File& trackFile, const std::vector<double>& cues);

    // Purpose: Retrieve or create EQ settings for a track
    // Inputs: trackFile - associated audio file
    //         currentLow, currentMid, currentHigh - current deck EQ values
    // Outputs: EQState structure containing EQ settings
    EQState getOrCreateEQForTrack(const juce::File& trackFile,
        float currentLow,
        float currentMid,
        float currentHigh);

    // Purpose: Save EQ settings for a track
    // Inputs: trackFile - associated audio file
    //         low, mid, high - EQ values
    // Outputs: None
    void setEQForTrack(const juce::File& trackFile, float low, float mid, float high);

private:
    juce::File hotCueFile;
    juce::File eqFile;

    std::map<juce::String, std::vector<double>> hotCueStorage;
    std::map<juce::String, EQState> eqStorage;

    void saveHotCuesToDisk();
    void loadHotCuesFromDisk();

    void saveEQToDisk();
    void loadEQFromDisk();
};
