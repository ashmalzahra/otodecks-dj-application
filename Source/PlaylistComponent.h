/*
  ==============================================================================

    PlaylistComponent.h
    Created: 22 Feb 2026 2:07:24am
    Author:  ashma

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <map>

using namespace juce;

/**
 Displays the user's music library in a table format

 - Load multiple audio files into the playlist
 - Display track title and duration
 - Load tracks into either DJ deck
 - Persist playlist between application runs
 */

class PlaylistComponent : public Component,
    public TableListBoxModel,
    public Button::Listener
{
public:
    // Purpose: Construct the playlist component
    // Inputs: formatManagerToUse - shared audio format manager
    // Outputs: None
    PlaylistComponent(juce::AudioFormatManager& formatManagerToUse);
    ~PlaylistComponent() override;

    // Purpose: Paint the playlist background
    // Inputs: g - JUCE graphics object used for drawing
    // Outputs: None
    void paint(juce::Graphics&) override;

    // Purpose: Layout the playlist table
    // Inputs: None Outputs: None
    void resized() override;

    // Purpose: Handle playlist button clicks
    // Inputs: button pointer
    // Outputs: None
    void buttonClicked(Button* button) override;

    // Purpose: Return number of tracks in playlist
    // Inputs: None
    // Outputs: Number of rows in table
    int getNumRows() override;

    // Purpose: Draw the background of a playlist row
    // Inputs: rowNum, width, height, rowIsSelected
    // Outputs: None
    void paintRowBackground(Graphics&,
        int rowNumber,
        int width,
        int height,
        bool rowIsSelected) override;

    // Purpose: Draw contents of a playlist cell.
    // Inputs: rowNum, columnId, width, heigh
    // Outputs: None
    void paintCell(Graphics&,
        int rowNumber,
        int columnId,
        int width,
        int height,
        bool rowIsSelected) override;

    struct Track
    {
        juce::File file;
        juce::String title;
        double lengthSeconds = 0.0;
    };

    std::function<void(juce::File)> onLoadDeck1;
    std::function<void(juce::File)> onLoadDeck2;

    // Purpose: Create or update components inside table cells
    // Inputs: rowNum, columnId
    // Outputs: Component pointer for the cell
    Component* refreshComponentForCell(int rowNumber,
        int columnId,
        bool isRowSelected,
        Component* existingComponentToUpdate) override;

private:

    TableListBox tableComponent;

    std::vector<Track> tracks;
    juce::TextButton addTracksButton{ "Add Tracks" };

    std::unique_ptr<juce::FileChooser> fChooser;

    juce::AudioFormatManager& formatManager;

    double getTrackLengthSeconds(const juce::File& file);

    void saveLibraryToFile();
    void loadLibraryFromFile();
    juce::File getLibraryFile();

    int deck1LoadedRow{ -1 };
    int deck2LoadedRow{ -1 };
    juce::Colour deck1Accent{ juce::Colour::fromRGB(0x3a, 0xd0, 0xc5) };
    juce::Colour deck2Accent{ juce::Colour::fromRGB(0xb0, 0x7d, 0xff) };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaylistComponent)
};
