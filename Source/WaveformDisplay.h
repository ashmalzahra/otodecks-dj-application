/*
  ==============================================================================

    WaveformDisplay.h
    Created: 22 Feb 2026 1:42:01am
    Author:  ashma

  ==============================================================================
*/
#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
using namespace juce;

/**
 A custom JUCE component responsible for visualising the waveform of the loaded audio file

 The waveform is generated using JUCE's AudioThumbnail class which efficiently renders large audio files
 The component also draws a playhead indicating the current playback position
 */

class WaveformDisplay : public Component,
    public ChangeListener
{
public:
    // Purpose: Construct the waveform display component
    // Inputs: formatManagerToUse - shared audio format manager
    //         cacheToUse - audio thumbnail cache
    // Outputs: None
    WaveformDisplay(AudioFormatManager& formatManagerToUse,
        AudioThumbnailCache& cacheToUse);
    ~WaveformDisplay();

    // Purpose: Paint the waveform display
    // Inputs: g - JUCE graphics context
    // Outputs: None
    void paint(Graphics&) override;

    // Purpose: React to thumbnail change events
    // Inputs: source, broadcaster that triggered the change
    // Outputs: None
    void changeListenerCallback(ChangeBroadcaster* source) override;

    // Purpose: Load audio file into waveform display
    // Inputs: audioURL - location of the audio file
    // Outputs: None
    void loadURL(URL audioURL);

    // Purpose: Update playback position marker
    // Inputs: pos - playback position between 0 and 1
    // Outputs: None
    void setPositionRelative(double pos);

    // Purpose: Provide cue points to be drawn on the waveform
    // Inputs: cueSeconds, cue times in seconds
    // Outputs: None
    void setCuePoints(const std::vector<double>& cueSeconds);

    // Purpose: Update the waveform, playhead, and cue marker colours, then redraw the component
    // Inputs: wave - colour used to draw the waveform
    //         playhead - colour used for the playback position marker
    //         cue - colour used for cue point markers
    void setColours(juce::Colour wave, juce::Colour playhead, juce::Colour cue)
    {
        waveColour = wave;
        playheadColour = playhead;
        cueColour = cue;
        repaint();
    }

    // Purpose: Return the total length of the loaded audio thumbnail in seconds
    // Inputs: None
    // Outputs: Track length in seconds, or 0 if no file is loaded
    double getTotalLengthSeconds() const
    {
        return audioThumb.getTotalLength();
    }

    // Purpose: Report whether an audio file has been successfully loaded into the waveform display
    // Inputs: None
    // Outputs: true if a file is loaded, otherwise false
    bool hasFileLoaded() const
    {
        return fileLoaded;
    }

    // Purpose: Track the mouse position over the waveform so a hover guide line can be drawn
    // Inputs: event - mouse event containing the current cursor position
    // Outputs: None
    void mouseMove(const juce::MouseEvent& event) override;

    // Purpose: Clear the hover guide line when the mouse leaves the waveform area
    // Inputs: event - mouse event triggered when the cursor exits the component
    // Outputs: None
    void mouseExit(const juce::MouseEvent& event) override;

    // Purpose: Convert a click on the waveform into a relative playback position and request a seek
    // Inputs: event - mouse event containing the click position
    // Outputs: None
    void mouseDown(const juce::MouseEvent& event) override;

    std::function<void(double)> onSeekRequested;

private:
    AudioThumbnail audioThumb;
    bool fileLoaded;
    double position;
    std::vector<double> cuePointsSeconds;

    float hoverPosition = -1.0f;

    juce::Colour waveColour = juce::Colours::orange;
    juce::Colour playheadColour;
    juce::Colour cueColour = juce::Colours::white;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformDisplay)
};

