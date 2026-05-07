/*
  ==============================================================================

    PlaylistComponent.cpp
    Created: 22 Feb 2026 2:07:24am
    Author:  ashma

  ==============================================================================
*/

#include <JuceHeader.h>
#include "PlaylistComponent.h"

PlaylistComponent::PlaylistComponent(juce::AudioFormatManager& formatManagerToUse)
                                     : formatManager(formatManagerToUse)
{
    formatManager.registerBasicFormats();
    addAndMakeVisible(tableComponent);

    tableComponent.getHeader().addColumn("Track title", 1, 250);
    tableComponent.getHeader().addColumn("Duration", 2, 100);
    tableComponent.getHeader().addColumn("Load 1", 3, 100);
    tableComponent.getHeader().addColumn("Load 2", 4, 100);

    tableComponent.setModel(this);

    addAndMakeVisible(addTracksButton);
    addTracksButton.addListener(this);

    addTracksButton.setButtonText("Add Tracks");

    juce::Colour playlistAccent = juce::Colour::fromRGB(70, 95, 110);

    addTracksButton.setColour(
        juce::TextButton::buttonColourId,
        playlistAccent
    );

    addTracksButton.setColour(
        juce::TextButton::buttonOnColourId,
        playlistAccent.brighter(0.25f)
    );

    addTracksButton.setColour(
        juce::TextButton::textColourOffId,
        juce::Colours::white
    );

    loadLibraryFromFile();


}

PlaylistComponent::~PlaylistComponent()
{
}

void PlaylistComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour::fromRGB(32, 38, 42));

    auto area = getLocalBounds().toFloat().reduced(4.0f);

    g.setColour(juce::Colour::fromRGB(20, 24, 28));
    g.fillRoundedRectangle(area, 8.0f);

    g.setColour(juce::Colour::fromRGB(65, 75, 82));
    g.drawRoundedRectangle(area, 8.0f, 1.2f);
}

void PlaylistComponent::resized()
{
    addTracksButton.setBounds(10, 10, 120, 30);

    tableComponent.setBounds(
        0,
        50,
        getWidth(),
        getHeight() - 50
    );

}

// Returns the total number of tracks currently stored in the playlist
int PlaylistComponent::getNumRows()
{
    return tracks.size();
}

void PlaylistComponent::paintRowBackground(Graphics& g,
    int rowNumber,
    int width,
    int height,
    bool rowIsSelected)
{
    if (rowNumber == deck1LoadedRow)
    {
        g.setColour(deck1Accent.withAlpha(0.35f));
        g.fillRect(0, 0, width, height);
        return;
    }

    if (rowNumber == deck2LoadedRow)
    {
        g.setColour(deck2Accent.withAlpha(0.35f));
        g.fillRect(0, 0, width, height);
        return;
    }

    if (rowIsSelected)
    {
        g.setColour(juce::Colour::fromRGB(70, 95, 110));
        g.fillRect(0, 0, width, height);
    }
    else
    {
        if (rowNumber % 2 == 0)
            g.setColour(juce::Colour::fromRGB(38, 45, 50));
        else
            g.setColour(juce::Colour::fromRGB(42, 50, 55));

        g.fillRect(0, 0, width, height);
    }
}

// Column 1 displays the track title
// Column 2 displays the track duration
void PlaylistComponent::paintCell(Graphics& g,
    int rowNumber,
    int columnId,
    int width,
    int height,
    bool rowIsSelected)
{
    g.setColour(juce::Colours::white.withAlpha(0.9f));

    if (columnId == 1)
    {
        g.drawText(tracks[rowNumber].title,
            6, 0, width - 6, height,
            juce::Justification::centredLeft);
    }
    else if (columnId == 2)
    {
        auto secs = tracks[rowNumber].lengthSeconds;
        auto mins = (int)(secs / 60);
        auto rem = (int)(secs) % 60;

        juce::String timeStr =
            juce::String::formatted("%d:%02d", mins, rem);

        g.drawText(timeStr,
            2, 0, width - 4, height,
            juce::Justification::centred);
    }
}

Component* PlaylistComponent::refreshComponentForCell(
    int rowNumber,
    int columnId,
    bool isRowSelected,
    Component* existingComponentToUpdate)
{
    if (columnId == 3 || columnId == 4)
    {
        if (existingComponentToUpdate == nullptr)
        {
            TextButton* btn = new TextButton;
            btn->addListener(this);
            existingComponentToUpdate = btn;
        }

        TextButton* btn = static_cast<TextButton*>(existingComponentToUpdate);
        btn->setColour(TextButton::buttonColourId, juce::Colour::fromRGB(55, 65, 70));
        btn->setColour(TextButton::textColourOffId, juce::Colours::white);
        btn->setColour(TextButton::buttonOnColourId, juce::Colour::fromRGB(85, 110, 125));

        if (columnId == 3)
            btn->setButtonText("Load Deck 1");
        else
            btn->setButtonText("Load Deck 2");

        btn->setComponentID(std::to_string(rowNumber) + "_" + std::to_string(columnId));
    }

    return existingComponentToUpdate;
}

void PlaylistComponent::buttonClicked(Button* button)
{
    // Handle Add Tracks button first
    if (button == &addTracksButton)
    {
        fChooser = std::make_unique<juce::FileChooser>(
            "Select an audio file...",
            juce::File{},
            "*.mp3;*.wav;*.aiff"
        );

        // Open file chooser allowing multiple selections
        auto fileChooserFlags =
            juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::canSelectMultipleItems;

        fChooser->launchAsync(fileChooserFlags,
            [this](const juce::FileChooser& chooser)
            {
                auto results = chooser.getResults();

                bool addedAny = false;

                for (const auto& f : results)
                {
                    if (!f.existsAsFile())
                        continue;

                    // create track object for playlist
                    Track t;
                    // store file reference
                    t.file = f;
                    // extract title from filename
                    t.title = f.getFileNameWithoutExtension();
                    // calculate track duration
                    t.lengthSeconds = getTrackLengthSeconds(f);

                    // add track to playlist vector
                    tracks.push_back(t);
                    addedAny = true;
                }

                if (addedAny)
                {
                    saveLibraryToFile();
                    // refresh table display
                    tableComponent.updateContent();
                    repaint();
                }

                // Optional: release chooser after use
                fChooser.reset();
            });

        return;
    }

    // Otherwise it's a Load 1 or Load 2 button
    auto idStr = button->getComponentID().toStdString();

    auto underscorePos = idStr.find("_");

    int row = std::stoi(idStr.substr(0, underscorePos));
    int col = std::stoi(idStr.substr(underscorePos + 1));

    tableComponent.selectRow(row);

    if (col == 3)
    {
        deck1LoadedRow = row;

        if (onLoadDeck1)
            onLoadDeck1(tracks[row].file);

        tableComponent.repaint();
    }
    else if (col == 4)
    {
        deck2LoadedRow = row;

        if (onLoadDeck2)
            onLoadDeck2(tracks[row].file);

        tableComponent.repaint();
    }
}

double PlaylistComponent::getTrackLengthSeconds(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));

    if (reader.get() == nullptr)
        return 0.0;

    if (reader->sampleRate <= 0.0)
        return 0.0;

    return (double)reader->lengthInSamples / reader->sampleRate;
}

juce::File PlaylistComponent::getLibraryFile()
{
    auto docs = juce::File::getSpecialLocation(
        juce::File::userDocumentsDirectory);

    return docs.getChildFile("OtoDecks_playlist.txt");
}

void PlaylistComponent::saveLibraryToFile()
{
    juce::File file = getLibraryFile();

    juce::StringArray lines;

    for (auto& t : tracks)
        lines.add(t.file.getFullPathName());

    file.replaceWithText(lines.joinIntoString("\n"));
}

void PlaylistComponent::loadLibraryFromFile()
{
    juce::File file = getLibraryFile();

    if (!file.existsAsFile())
        return;

    juce::StringArray lines;
    lines.addLines(file.loadFileAsString());

    for (auto& path : lines)
    {
        juce::File f(path);

        if (f.existsAsFile())
        {
            Track t;
            t.file = f;
            t.title = f.getFileNameWithoutExtension();
            t.lengthSeconds = getTrackLengthSeconds(f);

            tracks.push_back(t);
        }
    }

    tableComponent.updateContent();
}