/*
  ==============================================================================

    DJAudioPlayer.h
    Created: 22 Feb 2026 1:37:07am
    Author:  ashma

  ==============================================================================
*/

/**
 This class is responsible for all audio playback functionality
 for a single DJ deck. It encapsulates JUCE audio sources and
 exposes simple control methods for the GUI layer

 - Load audio files
 - Control playback (play / stop)
 - Control volume
 - Control playback speed
 - Seek to a position in the track
 - Apply EQ filters
 - Analyse and store BPM value
 */

#pragma once

#include "../JuceLibraryCode/JuceHeader.h"

using namespace juce;

class DJAudioPlayer : public AudioSource {
public:
    // Purpose: Constructor that creates the audio player and connects it to a shared audio format manager
    // Inputs: formatManagerToUse - reference to the format manager used to decode audio files
    // Outputs: None
    DJAudioPlayer(AudioFormatManager& formatManagerToUse);
    ~DJAudioPlayer();

    // Purpose: Prepare audio playback before streaming begins
    // Inputs: samplesPerBlockExpected - expected buffer size
    //         sampleRate - system audio sample rate
    // Outputs: None
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;

    // Purpose: Provide the next block of audio samples for playback
    // Inputs: bufferToFill - audio buffer JUCE provides to fill
    // Outputs: None
    void getNextAudioBlock(const AudioSourceChannelInfo& bufferToFill) override;

    // Purpose: Release audio system resources
    // Inputs: None Outputs: None
    void releaseResources() override;

    // Purpose: Load an audio file from a URL
    // Inputs: audioURL - location of the audio file
    // Outputs: None
    void loadURL(URL audioURL);

    // Purpose: Set playback gain
    // Inputs: gain - value between 0 and 1
    // Outputs: None
    void setGain(double gain);

    // Purpose: Set playback speed
    // Inputs: ratio - playback speed multiplier
    // Outputs: None
    void setSpeed(double ratio);

    // Purpose: Set playback position in seconds
    // Inputs: posInSeconds - target playback position
    // Outputs: None
    void setPosition(double posInSecs);

    // Purpose: Set playback position relative to track length
    // Inputs: pos - value between 0 and 1
    // Outputs: None
    void setPositionRelative(double pos);

    // Purpose: Start playback
    // Inputs: None Outputs: None
    void start();

    // Purpose: Stop playback
    // Inputs: None Outputs: None
    void stop();


    // Purpose: Retrieve playback position relative to track length
    // Inputs: None
    // Outputs: Value between 0 and 1 representing playback progress
    double getPositionRelative();

    // Purpose: Get playback position in seconds
    // Inputs: None
    // Outputs: Current playback time in seconds
    double getPositionInSeconds();

    // Purpose: Returns true when the transport is currently playing
    bool isPlaying() const { return transportSource.isPlaying(); }

    /*3-band EQ controls (gain in dB, e.g. -12..+12)*/
    void setLowEQGainDb(float gainDb);
    void setMidEQGainDb(float gainDb);
    void setHighEQGainDb(float gainDb);

    float getLowEQGainDb() const { return lowGainDb; }
    float getMidEQGainDb() const { return midGainDb; }
    float getHighEQGainDb() const { return highGainDb; }

    // Returns the estimated BPM of the loaded track
    /* The BPM is calculated during track loading using
     an autocorrelation based beat detection algorithm */
    double getBPM() const { return bpm; }

private:
    AudioFormatManager& formatManager;
    std::unique_ptr<AudioFormatReaderSource> readerSource;
    AudioTransportSource transportSource;
    ResamplingAudioSource resampleSource{ &transportSource, false, 2 };

    // DSP EQ (post-transport, post-resample)
    using Filter = juce::dsp::IIR::Filter<float>;
    juce::dsp::ProcessorChain<Filter, Filter, Filter> eqChain;

    float lowGainDb{ 0.0f };
    float midGainDb{ 0.0f };
    float highGainDb{ 0.0f };
    double lastSampleRate{ 44100.0 };

    void updateEQFilters();

    // BPM
    double bpm{ 0.0 };

    // Analyse BPM from the loaded file (called from loadURL)
    void analyseBPMFromFile(const juce::File& file);

    // Utility: simple peak-based interval BPM estimate
    double estimateBPMFromMonoBuffer(const juce::AudioBuffer<float>& monoBuffer, double sampleRate);
    double estimateBPMUsingAutocorrelation(
        const std::vector<float>& env,
        double envelopeSampleRate);
};
