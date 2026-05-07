/*
  ==============================================================================

    TrackStateStore.cpp
    Created: 4 Mar 2026 6:02:27am
    Author:  ashma

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TrackStateStore.h"

TrackStateStore::TrackStateStore()
{
    hotCueFile = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("hotcues.json");

    eqFile = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("eqsettings.json");

    loadHotCuesFromDisk();
    loadEQFromDisk();
}

void TrackStateStore::saveHotCuesToDisk()
{
    // create root JSON object
    juce::DynamicObject::Ptr root = new juce::DynamicObject();
    juce::Array<juce::var> trackArray;

    for (auto& entry : hotCueStorage)
    {
        juce::DynamicObject::Ptr trackObj = new juce::DynamicObject();
        trackObj->setProperty("path", entry.first);

        juce::Array<juce::var> cueArray;
        for (double cue : entry.second)
            cueArray.add(cue);

        trackObj->setProperty("cues", cueArray);
        trackArray.add(juce::var(trackObj.get()));
    }

    root->setProperty("tracks", trackArray);

    // write JSON to disk
    juce::var json(root.get());
    hotCueFile.replaceWithText(juce::JSON::toString(json));
}

void TrackStateStore::loadHotCuesFromDisk()
{
    if (!hotCueFile.existsAsFile())
        return;

    juce::var json = juce::JSON::parse(hotCueFile);
    if (!json.isObject())
        return;

    juce::var tracksVar = json.getProperty("tracks", juce::var());
    if (!tracksVar.isArray())
        return;

    for (auto& t : *tracksVar.getArray())
    {
        juce::String path = t.getProperty("path", "");
        juce::var cuesVar = t.getProperty("cues", juce::var());

        std::vector<double> cueVec;

        if (cuesVar.isArray())
        {
            for (auto& c : *cuesVar.getArray())
                cueVec.push_back((double)c);
        }

        hotCueStorage[path] = cueVec;
    }
}

// Returns the saved hot cue positions for a track
// If no cues exist, an empty set of cues is returned
std::vector<double> TrackStateStore::getHotCuesForTrack(const juce::File& trackFile) const
{
    std::vector<double> result(8, -1.0);

    if (!trackFile.existsAsFile())
        return result;

    auto key = trackFile.getFullPathName();

    auto it = hotCueStorage.find(key);
    if (it != hotCueStorage.end())
    {
        result = it->second;

        if (result.size() < 8) result.resize(8, -1.0);
        if (result.size() > 8) result.resize(8);
    }

    return result;
}

// Saves updated hot cue positions for a track
// The updated data is immediately written to disk
void TrackStateStore::setHotCuesForTrack(const juce::File& trackFile, const std::vector<double>& cues)
{
    if (!trackFile.existsAsFile())
        return;

    auto key = trackFile.getFullPathName();

    std::vector<double> normalized = cues;
    if (normalized.size() < 8) normalized.resize(8, -1.0);
    if (normalized.size() > 8) normalized.resize(8);

    hotCueStorage[key] = normalized;
    saveHotCuesToDisk();
}

void TrackStateStore::saveEQToDisk()
{
    juce::DynamicObject::Ptr root = new juce::DynamicObject();
    juce::Array<juce::var> trackArray;

    for (auto& entry : eqStorage)
    {
        const auto& path = entry.first;
        const auto& st = entry.second;

        juce::DynamicObject::Ptr trackObj = new juce::DynamicObject();
        trackObj->setProperty("path", path);

        juce::DynamicObject::Ptr originalObj = new juce::DynamicObject();
        originalObj->setProperty("low", st.originalLow);
        originalObj->setProperty("mid", st.originalMid);
        originalObj->setProperty("high", st.originalHigh);

        juce::DynamicObject::Ptr lastObj = new juce::DynamicObject();
        lastObj->setProperty("low", st.lastLow);
        lastObj->setProperty("mid", st.lastMid);
        lastObj->setProperty("high", st.lastHigh);

        trackObj->setProperty("original", juce::var(originalObj.get()));
        trackObj->setProperty("last", juce::var(lastObj.get()));

        trackArray.add(juce::var(trackObj.get()));
    }

    root->setProperty("tracks", trackArray);

    juce::var json(root.get());
    eqFile.replaceWithText(juce::JSON::toString(json));
}

void TrackStateStore::loadEQFromDisk()
{
    if (!eqFile.existsAsFile())
        return;

    juce::var json = juce::JSON::parse(eqFile);
    if (!json.isObject())
        return;

    juce::var tracksVar = json.getProperty("tracks", juce::var());
    if (!tracksVar.isArray())
        return;

    for (auto& t : *tracksVar.getArray())
    {
        juce::String path = t.getProperty("path", "");

        juce::var originalVar = t.getProperty("original", juce::var());
        juce::var lastVar = t.getProperty("last", juce::var());

        EQState st;

        if (originalVar.isObject())
        {
            st.originalLow = (float)originalVar.getProperty("low", 0.0);
            st.originalMid = (float)originalVar.getProperty("mid", 0.0);
            st.originalHigh = (float)originalVar.getProperty("high", 0.0);
        }

        if (lastVar.isObject())
        {
            st.lastLow = (float)lastVar.getProperty("low", 0.0);
            st.lastMid = (float)lastVar.getProperty("mid", 0.0);
            st.lastHigh = (float)lastVar.getProperty("high", 0.0);
        }

        eqStorage[path] = st;
    }
}

// Returns stored EQ values for a track
// If the track has never been adjusted before, the current values are stored as the original EQ
TrackStateStore::EQState TrackStateStore::getOrCreateEQForTrack(const juce::File& trackFile,
    float currentLow,
    float currentMid,
    float currentHigh)
{
    EQState st;

    if (!trackFile.existsAsFile())
        return st;

    auto key = trackFile.getFullPathName();

    auto it = eqStorage.find(key);
    if (it != eqStorage.end())
        return it->second;

    st.originalLow = currentLow;
    st.originalMid = currentMid;
    st.originalHigh = currentHigh;

    st.lastLow = currentLow;
    st.lastMid = currentMid;
    st.lastHigh = currentHigh;

    eqStorage[key] = st;
    saveEQToDisk();

    return st;
}

void TrackStateStore::setEQForTrack(const juce::File& trackFile, float low, float mid, float high)
{
    if (!trackFile.existsAsFile())
        return;

    auto key = trackFile.getFullPathName();

    if (eqStorage.find(key) == eqStorage.end())
        eqStorage[key] = EQState();

    eqStorage[key].lastLow = low;
    eqStorage[key].lastMid = mid;
    eqStorage[key].lastHigh = high;

    saveEQToDisk();
}