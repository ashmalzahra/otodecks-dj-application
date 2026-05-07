#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "DJAudioPlayer.h"
#include "DeckGUI.h"
#include "PlaylistComponent.h"
#include "TrackStateStore.h"

using namespace juce;
//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/

/**
 - Create and initialise all major components
 - Connect audio players to the mixer
 - Manage layout of decks and playlist
 - Forward audio callbacks to the mixer
 */

class MainComponent : public AudioAppComponent
{
public:
    // Purpose: Construct the main application component and initialise decks, playlist, and audio system
    MainComponent();
    ~MainComponent();

    // Purpose: Prepare the audio system before playback begins
    // Inputs: samplesPerBlockExpected - expected buffer size
    //         sampleRate - audio system sample rate
    // Outputs: None
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;

    // Purpose: Fill the output audio buffer with samples from both decks
    // Inputs: bufferToFill - audio buffer JUCE provides for playback
    // Outputs: None
    void getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill) override;

    // Purpose: Release audio resources when playback stops
    // Inputs: None. Outputs: None
    void releaseResources() override;

    // Purpose: Paint the main application background.
    // Inputs: g - JUCE graphics object used for drawing. Outputs: None.
    void paint(Graphics& g) override;

    // Purpose: Layout the main GUI components on screen.
    // Inputs: None. Outputs: None.
    void resized() override;

private:
    //==============================================================================
    // Your private member variables go here...

    AudioFormatManager formatManager;
    AudioThumbnailCache thumbCache{ 100 };

    DJAudioPlayer player1{ formatManager };
    DeckGUI deckGUI1{ &player1, formatManager, thumbCache, 1 };

    DJAudioPlayer player2{ formatManager };
    DeckGUI deckGUI2{ &player2, formatManager, thumbCache, 2 };

    MixerAudioSource mixerSource;
    PlaylistComponent playlistComponent{ formatManager };

    TrackStateStore trackStateStore;

    juce::TooltipWindow tooltipWindow{ this };


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

