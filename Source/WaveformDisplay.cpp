/*
  ==============================================================================

	WaveformDisplay.cpp
	Created: 22 Feb 2026 1:42:01am
	Author:  ashma

  ==============================================================================
*/

#include "../JuceLibraryCode/JuceHeader.h"
#include "WaveformDisplay.h"

WaveformDisplay::WaveformDisplay(AudioFormatManager& formatManagerToUse,
								 AudioThumbnailCache& cacheToUse) :
								 audioThumb(1000, formatManagerToUse, cacheToUse),
								 fileLoaded(false),
								 position(0)

{

	audioThumb.addChangeListener(this);
}

WaveformDisplay::~WaveformDisplay()
{
}

void WaveformDisplay::paint(Graphics& g)
{
	/* This demo code just fills the component's background and
	   draws some placeholder text to get you started.

	   You should replace everything in this method with your own
	   drawing code..
	*/

	g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));   // clear the background

	g.setColour(Colours::grey);
	g.drawRect(getLocalBounds(), 1);   // draw an outline around the component

	g.setColour(waveColour);
	if (fileLoaded)
	{
		audioThumb.drawChannel(g,
			getLocalBounds(),
			0,
			audioThumb.getTotalLength(),
			0,
			1.0f
		);
		/* Convert relative position (0–1) to pixel position */
		const float playheadX = (float)position * (float)getWidth();

		/* Dim the FUTURE section instead of the played section */
		g.setColour(juce::Colours::black.withAlpha(0.35f));
		g.fillRect(playheadX, 0.0f, (float)getWidth() - playheadX, (float)getHeight());

		juce::Colour headColour = waveColour.brighter();

		/* Playhead glow */
		g.setColour(headColour.withAlpha(0.35f));
		g.fillRect(playheadX - 4.0f, 0.0f, 8.0f, (float)getHeight());

		/* Main playhead line */
		g.setColour(headColour);
		g.fillRect(playheadX, 0.0f, 3.0f, (float)getHeight());
	}
	else
	{
		g.setFont(20.0f);
		g.drawText("File not loaded...", getLocalBounds(),
			Justification::centred, true);   // draw some placeholder text

	}
	// Draw cue markers
	const auto totalLen = audioThumb.getTotalLength();
	if (totalLen > 0.0)
	{
		g.setColour(cueColour);
		for (size_t i = 0; i < cuePointsSeconds.size(); ++i)
		{
			const auto cueSec = cuePointsSeconds[i];
			if (cueSec >= 0.0 && cueSec <= totalLen)
			{
				const float x = (float)(cueSec / totalLen) * (float)getWidth();
				g.setColour(juce::Colours::white.withAlpha(0.6f));
				g.drawLine(x, 0.0f, x, (float)getHeight(), 1.5f);
			}
		}
	}
	/* Hover preview line */
	if (hoverPosition >= 0.0f)
	{
		g.setColour(juce::Colours::white.withAlpha(0.4f));
		g.drawLine(hoverPosition, 0.0f, hoverPosition, (float)getHeight(), 1.0f);
	}
}

// This clears any previous waveform and instructs the AudioThumbnail object to start generating a new waveform representation
void WaveformDisplay::loadURL(URL audioURL)
{
	audioThumb.clear();
	fileLoaded = audioThumb.setSource(new URLInputSource(audioURL));
	if (fileLoaded)
	{
		repaint();
	}

}

void WaveformDisplay::changeListenerCallback(ChangeBroadcaster* source)
{

	repaint();

}

void WaveformDisplay::setPositionRelative(double pos)
{
	if (pos != position)
	{
		position = pos;
		repaint();
	}


}

void WaveformDisplay::setCuePoints(const std::vector<double>& cueSeconds)
{
	cuePointsSeconds = cueSeconds;
	repaint();
}

void WaveformDisplay::mouseMove(const juce::MouseEvent& event)
{
	hoverPosition = (float)event.position.x;
	repaint();
}

void WaveformDisplay::mouseExit(const juce::MouseEvent&)
{
	hoverPosition = -1.0f;
	repaint();
}

void WaveformDisplay::mouseDown(const juce::MouseEvent& event)
{
	if (!fileLoaded)
		return;

	float clickX = event.position.x;
	float width = (float)getWidth();

	float relativePosition = clickX / width;

	relativePosition = juce::jlimit(0.0f, 1.0f, relativePosition);

	if (onSeekRequested)
		onSeekRequested(relativePosition);
}