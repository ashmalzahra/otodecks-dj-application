#include "MainComponent.h"

//==============================================================================
MainComponent::MainComponent()
{
    formatManager.registerBasicFormats();
    // Make sure you set the size of the component after
    // you add any child components.
    setSize(800, 600);

    // Some platforms require permissions to open input channels so request that here
    if (RuntimePermissions::isRequired(RuntimePermissions::recordAudio)
        && !RuntimePermissions::isGranted(RuntimePermissions::recordAudio))
    {
        RuntimePermissions::request(RuntimePermissions::recordAudio,
            [&](bool granted) { if (granted)  setAudioChannels(2, 2); });
    }
    else
    {
        // Specify the number of input and output channels that we want to open
        setAudioChannels(0, 2);
    }

    addAndMakeVisible(deckGUI1);
    addAndMakeVisible(deckGUI2);
    addAndMakeVisible(playlistComponent);

    playlistComponent.onLoadDeck1 = [this](juce::File file)
        {
            deckGUI1.loadFile(file);

            auto cues = trackStateStore.getHotCuesForTrack(file);
            deckGUI1.setHotCues(cues);

            auto eq = trackStateStore.getOrCreateEQForTrack(
                file,
                deckGUI1.getLowEQ(),
                deckGUI1.getMidEQ(),
                deckGUI1.getHighEQ()
            );
            deckGUI1.applyEQ(eq.lastLow, eq.lastMid, eq.lastHigh);
        };

    playlistComponent.onLoadDeck2 = [this](juce::File file)
        {
            deckGUI2.loadFile(file);

            auto cues = trackStateStore.getHotCuesForTrack(file);
            deckGUI2.setHotCues(cues);

            auto eq = trackStateStore.getOrCreateEQForTrack(
                file,
                deckGUI2.getLowEQ(),
                deckGUI2.getMidEQ(),
                deckGUI2.getHighEQ()
            );
            deckGUI2.applyEQ(eq.lastLow, eq.lastMid, eq.lastHigh);
        };

    // When a deck loads a track via its own LOAD button or drag-drop
    deckGUI1.onTrackLoaded = [this](const juce::File& file)
        {
            auto cues = trackStateStore.getHotCuesForTrack(file);
            deckGUI1.setHotCues(cues);

            auto eq = trackStateStore.getOrCreateEQForTrack(
                file,
                deckGUI1.getLowEQ(),
                deckGUI1.getMidEQ(),
                deckGUI1.getHighEQ()
            );
            deckGUI1.applyEQ(eq.lastLow, eq.lastMid, eq.lastHigh);
        };

    deckGUI2.onTrackLoaded = [this](const juce::File& file)
        {
            auto cues = trackStateStore.getHotCuesForTrack(file);
            deckGUI2.setHotCues(cues);

            auto eq = trackStateStore.getOrCreateEQForTrack(
                file,
                deckGUI2.getLowEQ(),
                deckGUI2.getMidEQ(),
                deckGUI2.getHighEQ()
            );
            deckGUI2.applyEQ(eq.lastLow, eq.lastMid, eq.lastHigh);
        };

    // When cues change on either deck, persist them
    deckGUI1.onHotCuesChanged = [this](const juce::File& file, const std::vector<double>& cues)
        {
            trackStateStore.setHotCuesForTrack(file, cues);
        };

    deckGUI2.onHotCuesChanged = [this](const juce::File& file, const std::vector<double>& cues)
        {
            trackStateStore.setHotCuesForTrack(file, cues);
        };
    //EQ

    deckGUI1.onEQChanged = [this](const juce::File& file, float low, float mid, float high)
        {
            trackStateStore.setEQForTrack(file, low, mid, high);
        };

    deckGUI2.onEQChanged = [this](const juce::File& file, float low, float mid, float high)
        {
            trackStateStore.setEQForTrack(file, low, mid, high);
        };
}

MainComponent::~MainComponent()
{
    // This shuts down the audio device and clears the audio source
    shutdownAudio();
}
void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    player1.prepareToPlay(samplesPerBlockExpected, sampleRate);
    player2.prepareToPlay(samplesPerBlockExpected, sampleRate);

    // add both DJ players as inputs to the mixer
    mixerSource.addInputSource(&player1, false);
    mixerSource.addInputSource(&player2, false);

    // prepare mixer audio source
    mixerSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
}
void MainComponent::getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill)
{
    mixerSource.getNextAudioBlock(bufferToFill);
}

void MainComponent::releaseResources()
{
    // This will be called when the audio device stops, or when it is being restarted due to a setting change
    player1.releaseResources();
    player2.releaseResources();
    mixerSource.releaseResources();
}

void MainComponent::paint(Graphics& g)
{
    g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    int width = getWidth();
    int height = getHeight();

    int playlistHeight = height * 0.22;   
    int decksHeight = height - playlistHeight;

    // Decks at top
    deckGUI1.setBounds(0, 0, width / 2, decksHeight);
    deckGUI2.setBounds(width / 2, 0, width / 2, decksHeight);

    // Playlist at bottom
    playlistComponent.setBounds(0, decksHeight, width, playlistHeight);
}