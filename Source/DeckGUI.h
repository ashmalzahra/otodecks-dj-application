/*
  ==============================================================================

    DeckGUI.h
    Created: 22 Feb 2026 1:38:45am
    Author:  ashma

  ==============================================================================
*/

/**
 This component provides all interactive controls that a DJ
 would use during mixing, including:

 - Play / Stop buttons
 - Volume slider
 - Speed control
 - Position slider
 - Hot cue buttons
 - EQ controls (Low / Mid / High)
 - Waveform visualisation
 */

#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "DJAudioPlayer.h"
#include "WaveformDisplay.h"

using namespace juce;

class DeckGUI : public Component,
    public Button::Listener,
    public Slider::Listener,
    public FileDragAndDropTarget,
    public Timer
{
public:
    // Purpose: Construct a deck interface connected to a specific audio player
    // Inputs: player - pointer to DJAudioPlayer controlling playback
    //         formatManagerToUse - shared audio format manager
    //         cacheToUse - audio waveform thumbnail cache
    // Outputs: None
    DeckGUI(DJAudioPlayer* player,
        AudioFormatManager& formatManagerToUse,
        AudioThumbnailCache& cacheToUse,
        int deckIndexToUse);
    ~DeckGUI();

    // Purpose: Paint the deck interface
    // Inputs: g - JUCE graphics object used for drawing
    // Outputs: None
    void paint(Graphics&) override;

    // Purpose: Layout deck GUI components
    // Inputs: None Outputs: None
    void resized() override;

    // Purpose: Handle button click events
    // Inputs: button - pointer to clicked button
    // Outputs: None
    void buttonClicked(Button*) override;

    // Purpose: Handle slider movement events
    // Inputs: slider - pointer to the slider that changed
    // Outputs: None
    void sliderValueChanged(Slider* slider) override;

    // Purpose: Determine if dragged files are accepted
    // Inputs: files - list of file paths being dragged
    // Outputs: true if file drag is accepted
    bool isInterestedInFileDrag(const StringArray& files) override;

    // Purpose: Handle files dropped onto the deck
    // Inputs: files - array of dropped file paths
    //         x,y - drop position
    // Outputs: None
    void filesDropped(const StringArray& files, int x, int y) override;

    // Purpose: Timer callback used to update waveform playhead
    // Inputs: None Outputs: None
    void timerCallback() override;

    // Purpose: Load a local file into the deck player and waveform display
    // Inputs: file, local file to load
    // Outputs: None
    void loadFile(juce::File file);

    std::function<void(const juce::File&)> onTrackLoaded;
    std::function<void(const juce::File&, const std::vector<double>&)> onHotCuesChanged;

    // Purpose: Set the deck hot cue positions
    // Inputs: cues, cue positions in seconds
    // Outputs: None
    void setHotCues(const std::vector<double>& cues);

    // Purpose: Get the currently loaded track file for this deck
    // Inputs: None
    // Outputs: The current track file
    juce::File getCurrentTrackFile() const;

    std::function<void(const juce::File&, float, float, float)> onEQChanged;

    // Purpose: Apply EQ values to the deck controls without re triggering persistence
    // Inputs: low, low band value
    //         mid, mid band value
    //         high, high band value
    // Outputs: None
    void applyEQ(float low, float mid, float high);

    // Purpose: Get current EQ values from the UI
    // Inputs: None
    // Outputs: Low, Mid, High EQ values
    float getLowEQ() const;
    float getMidEQ() const;
    float getHighEQ() const;

private:
    juce::FileChooser fChooser{ "Select a file..." };

    TextButton playButton{ "PLAY" };
    TextButton stopButton{ "STOP" };
    TextButton loadButton{ "LOAD" };
    TextButton clearCuesButton{ "Clear Cues" };

    Label deckTitleLabel;
    Label trackTitleLabel;

    Label volLabel{ {}, "VOLUME" };
    Label speedLabel{ {}, "SPEED" };
    Label posLabel{ {}, "POSITION" };

    Slider volSlider;
    Slider speedSlider;
    Slider posSlider;
    // EQ sliders
    Slider lowEqSlider;
    Slider midEqSlider;
    Slider highEqSlider;

    Label lowEqLabel{ {}, "LOW" };
    Label midEqLabel{ {}, "MID" };
    Label highEqLabel{ {}, "HIGH" };

    WaveformDisplay waveformDisplay;
    DJAudioPlayer* player;

    std::vector<std::unique_ptr<TextButton>> cueButtons;
    std::vector<double> hotCues;
    juce::File currentTrackFile;

    void refreshCueVisuals();
    juce::String formatCueTime(double seconds) const;

    void handlePlayStopButton(juce::Button* button);
    void handleLoadButton();
    void handleClearCuesButton();
    bool handleCueButtons(juce::Button* button);

    Label bpmLabel{ {}, "BPM: --" };

    int deckIndex = 1;

    juce::Colour accent;
    juce::Colour accentSoft;

    juce::Rectangle<int> topWaveArea;
    juce::Rectangle<int> platterArea;
    juce::Rectangle<int> rightEqArea;

    void drawPlatter(juce::Graphics& g);
    juce::String friendlyTrackName(const juce::File& f) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeckGUI)
};

