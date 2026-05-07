/*
  ==============================================================================

	DeckGUI.cpp
	Created: 22 Feb 2026 1:38:45am
	Author:  ashma

  ==============================================================================
*/


#include "../JuceLibraryCode/JuceHeader.h"
#include "DeckGUI.h"

// Creates the GUI elements for the deck and connects them to the underlying DJAudioPlayer instance
DeckGUI::DeckGUI(DJAudioPlayer* _player,
				 AudioFormatManager& formatManagerToUse,
				 AudioThumbnailCache& cacheToUse,
				 int deckIndexToUse)
	: 
	player(_player),
	waveformDisplay(formatManagerToUse, cacheToUse),
	deckIndex(deckIndexToUse)
{
	if (deckIndex == 1)
	{
		accent = juce::Colour::fromRGB(55, 200, 190);
		accentSoft = juce::Colour::fromRGB(35, 120, 115);
		deckTitleLabel.setText("DECK 1", juce::dontSendNotification);
	}
	else
	{
		accent = juce::Colour::fromRGB(185, 120, 255);
		accentSoft = juce::Colour::fromRGB(95, 60, 135);
		deckTitleLabel.setText("DECK 2", juce::dontSendNotification);
	}

	deckTitleLabel.setFont(juce::Font(16.0f, juce::Font::bold));
	deckTitleLabel.setJustificationType(juce::Justification::left);
	addAndMakeVisible(deckTitleLabel);

	trackTitleLabel.setText("No track loaded", juce::dontSendNotification);
	trackTitleLabel.setJustificationType(juce::Justification::left);
	addAndMakeVisible(trackTitleLabel);

	volLabel.setJustificationType(juce::Justification::left);
	speedLabel.setJustificationType(juce::Justification::left);
	posLabel.setJustificationType(juce::Justification::left);

	addAndMakeVisible(volLabel);
	addAndMakeVisible(speedLabel);
	addAndMakeVisible(posLabel);

	waveformDisplay.setColours(accent, juce::Colours::white, juce::Colours::white);

	addAndMakeVisible(playButton);
	addAndMakeVisible(stopButton);
	addAndMakeVisible(loadButton);

	loadButton.setColour(juce::TextButton::buttonColourId, accent);
	loadButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
	loadButton.setColour(juce::TextButton::buttonOnColourId, accent.brighter());

	addAndMakeVisible(volSlider);
	addAndMakeVisible(speedSlider);
	addAndMakeVisible(posSlider);

	addAndMakeVisible(waveformDisplay);

	waveformDisplay.onSeekRequested = [this](double pos)
		{
			player->setPositionRelative(pos);
			waveformDisplay.setPositionRelative(pos);
		};

	addAndMakeVisible(clearCuesButton);
	clearCuesButton.addListener(this);

	clearCuesButton.setColour(juce::TextButton::buttonColourId,
		juce::Colour::fromRGB(200, 60, 60));

	clearCuesButton.setColour(juce::TextButton::textColourOffId,
		juce::Colours::white);

	playButton.addListener(this);
	stopButton.addListener(this);
	loadButton.addListener(this);

	volSlider.addListener(this);
	speedSlider.addListener(this);
	posSlider.addListener(this);


	volSlider.setRange(0.0, 1.0);
	speedSlider.setRange(0.5, 2.0);
	posSlider.setRange(0.0, 1.0);

	volSlider.setSliderStyle(Slider::LinearHorizontal);
	speedSlider.setSliderStyle(Slider::LinearHorizontal);
	posSlider.setSliderStyle(Slider::LinearHorizontal);

	volSlider.setTextBoxStyle(Slider::TextBoxRight, false, 60, 20);
	speedSlider.setTextBoxStyle(Slider::TextBoxRight, false, 60, 20);
	posSlider.setTextBoxStyle(Slider::TextBoxRight, false, 60, 20);

	// Strong, consistent colours for horizontal sliders
	auto styleLinear = [this](juce::Slider& s)
		{
			s.setColour(juce::Slider::backgroundColourId, juce::Colours::black.withAlpha(0.35f));
			s.setColour(juce::Slider::trackColourId, accent.withAlpha(0.90f));
			s.setColour(juce::Slider::thumbColourId, accent);

			s.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha(0.90f));
			s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour::fromRGB(20, 22, 24));
			s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);

			s.setAlpha(1.0f);
		};

	styleLinear(posSlider);
	styleLinear(volSlider);
	styleLinear(speedSlider);

	// start timer to update waveform playhead
	startTimer(30);

	hotCues.resize(8, -1.0);

	for (int i = 0; i < 8; ++i)
	{
		auto button = std::make_unique<TextButton>("Cue " + String(i + 1));
		button->setColour(TextButton::buttonColourId, juce::Colours::darkgrey);
		button->setColour(TextButton::textColourOffId, juce::Colours::white);
		button->addListener(this);
		addAndMakeVisible(*button);
		cueButtons.push_back(std::move(button));
	}

	refreshCueVisuals();

	// EQ controls
	addAndMakeVisible(lowEqSlider);
	addAndMakeVisible(midEqSlider);
	addAndMakeVisible(highEqSlider);

	addAndMakeVisible(lowEqLabel);
	addAndMakeVisible(midEqLabel);
	addAndMakeVisible(highEqLabel);

	lowEqSlider.addListener(this);
	midEqSlider.addListener(this);
	highEqSlider.addListener(this);

	// EQ range in dB (DJ-style)
	lowEqSlider.setRange(-48.0, 18.0, 0.1);
	midEqSlider.setRange(-30.0, 18.0, 0.1);
	highEqSlider.setRange(-30.0, 18.0, 0.1);

	auto setupEq = [this](Slider& s)
		{
			s.setSliderStyle(Slider::LinearVertical);      // DJ style vertical fader
			s.setTextBoxStyle(Slider::TextBoxBelow, false, 60, 20);

			s.setMouseDragSensitivity(300);
			s.setVelocityBasedMode(false);

			s.setDoubleClickReturnValue(true, 0.0);
			s.setSkewFactorFromMidPoint(0.0);

			// strong visible colors
			s.setColour(Slider::trackColourId, accent);
			s.setColour(Slider::thumbColourId, accent.brighter());
			s.setColour(Slider::backgroundColourId, Colours::black.withAlpha(0.3f));
		};

	setupEq(lowEqSlider);
	setupEq(midEqSlider);
	setupEq(highEqSlider);

	lowEqLabel.setJustificationType(Justification::centred);
	midEqLabel.setJustificationType(Justification::centred);
	highEqLabel.setJustificationType(Justification::centred);

	addAndMakeVisible(bpmLabel);
	bpmLabel.setJustificationType(Justification::centred);

}

DeckGUI::~DeckGUI()
{
	stopTimer();
}

void DeckGUI::paint(Graphics& g)
{
	g.fillAll(juce::Colour::fromRGB(45, 55, 60));

	auto r = getLocalBounds().toFloat().reduced(6.0f);

	g.setColour(juce::Colour::fromRGB(25, 30, 34));
	g.fillRoundedRectangle(r, 10.0f);

	g.setColour(juce::Colour::fromRGB(75, 85, 92));
	g.drawRoundedRectangle(r, 10.0f, 1.5f);

	g.setColour(accentSoft.withAlpha(0.35f));
	g.drawRoundedRectangle(topWaveArea.toFloat().expanded(2.0f), 8.0f, 2.0f);

	drawPlatter(g);
}

void DeckGUI::drawPlatter(juce::Graphics& g)
{
	auto bounds = platterArea.toFloat();

	auto size = std::min(bounds.getWidth(), bounds.getHeight());
	auto cx = bounds.getCentreX();
	auto cy = bounds.getCentreY();

	auto outer = juce::Rectangle<float>(cx - size * 0.48f, cy - size * 0.48f, size * 0.96f, size * 0.96f);
	auto inner = juce::Rectangle<float>(cx - size * 0.38f, cy - size * 0.38f, size * 0.76f, size * 0.76f);
	auto label = juce::Rectangle<float>(cx - size * 0.18f, cy - size * 0.18f, size * 0.36f, size * 0.36f);

	g.setColour(juce::Colour::fromRGB(18, 20, 22));
	g.fillEllipse(outer);

	g.setColour(juce::Colour::fromRGB(60, 65, 70));
	g.drawEllipse(outer, 2.0f);

	const bool hasFile = waveformDisplay.hasFileLoaded();
	const bool playing = player->isPlaying();

	double total = 0.0;
	if (hasFile)
		total = waveformDisplay.getTotalLengthSeconds();

	double rel = 0.0;
	if (hasFile && total > 0.0)
		rel = player->getPositionRelative();

	if (rel < 0.0) rel = 0.0;
	if (rel > 1.0) rel = 1.0;

	// Vinyl rotation driven by track position
	const float rotation = (float)(juce::MathConstants<double>::twoPi * rel);

	/* Track progress ring */
	const float progressAngle = rotation;

	juce::Path progressArc;
	progressArc.addCentredArc(
		cx,
		cy,
		outer.getWidth() * 0.52f,
		outer.getHeight() * 0.52f,
		0.0f,
		-(float)juce::MathConstants<double>::halfPi,
		progressAngle - (float)juce::MathConstants<double>::halfPi,
		true
	);

	g.setColour(accent.withAlpha(0.6f));
	g.strokePath(progressArc, juce::PathStrokeType(2.0f));

	// Optional subtle beat pulse using BPM and current time
	float pulseAlpha = 0.0f;
	const double bpm = player->getBPM();
	if (playing && bpm > 0.0)
	{
		const double t = player->getPositionInSeconds();
		const double w = juce::MathConstants<double>::twoPi * (bpm / 60.0);
		const float s = (float)(0.5 + 0.5 * std::sin(w * t));
		pulseAlpha = 0.18f * s;
	}

	// Outer accent ring with pulse
	g.setColour(accent.withAlpha(0.25f + pulseAlpha));
	g.drawEllipse(outer.reduced(6.0f), 3.0f);

	// Inner platter
	g.setColour(juce::Colour::fromRGB(28, 30, 33));
	g.fillEllipse(inner);

	/* Vinyl groove rings for realism */
	g.setColour(juce::Colours::black.withAlpha(0.25f));

	for (int i = 0; i < 10; ++i)
	{
		float shrink = (float)i * 6.0f;
		auto groove = inner.reduced(shrink);
		if (groove.getWidth() > 10.0f)
			g.drawEllipse(groove, 0.5f);
	}

	g.setColour(juce::Colour::fromRGB(85, 90, 95));
	g.drawEllipse(inner, 1.5f);

	// Draw rotating tick marks to make motion obvious
	const float radiusOuter = outer.getWidth() * 0.48f;
	const float r1 = radiusOuter * 0.86f;
	const float r2Long = radiusOuter * 0.98f;
	const float r2Short = radiusOuter * 0.93f;

	g.setColour(juce::Colours::white.withAlpha(0.22f));

	for (int i = 0; i < 60; ++i)
	{
		const float baseAng = (float)(juce::MathConstants<double>::twoPi * (double)i / 60.0);
		const float ang = baseAng - rotation - (float)juce::MathConstants<double>::halfPi;

		const bool longTick = (i % 5 == 0);
		const float rr2 = longTick ? r2Long : r2Short;

		const float xA = cx + std::cos(ang) * r1;
		const float yA = cy + std::sin(ang) * r1;

		const float xB = cx + std::cos(ang) * rr2;
		const float yB = cy + std::sin(ang) * rr2;

		g.drawLine(xA, yA, xB, yB, longTick ? 2.0f : 1.0f);
	}

	// Draw cue markers on the vinyl so they rotate with the platter
	if (hasFile && total > 0.0)
	{
		g.setColour(juce::Colours::white.withAlpha(0.85f));

		const float cueR1 = radiusOuter * 0.88f;
		const float cueR2 = radiusOuter * 1.00f;

		for (double cueSec : hotCues)
		{
			if (cueSec < 0.0)
				continue;

			const double cueRel = cueSec / total;
			if (cueRel < 0.0 || cueRel > 1.0)
				continue;

			const float cueBase = (float)(juce::MathConstants<double>::twoPi * cueRel);
			const float cueAng = cueBase - rotation - (float)juce::MathConstants<double>::halfPi;

			const float xA = cx + std::cos(cueAng) * cueR1;
			const float yA = cy + std::sin(cueAng) * cueR1;

			const float xB = cx + std::cos(cueAng) * cueR2;
			const float yB = cy + std::sin(cueAng) * cueR2;

			float thickness = 3.0f;

			/* Glow when needle is close */
			float diff = std::abs(cueRel - rel);
			if (diff < 0.01f)
			{
				g.setColour(juce::Colours::yellow);
				thickness = 5.0f;
			}
			else
			{
				g.setColour(juce::Colours::white.withAlpha(0.85f));
			}

			g.drawLine(xA, yA, xB, yB, thickness);
		}
	}

	// Center label, do not show track name here
	g.setColour(juce::Colour::fromRGB(40, 45, 50));
	g.fillEllipse(label);

	g.setColour(juce::Colour::fromRGB(55, 60, 65));
	g.drawEllipse(label, 1.5f);

	if (!hasFile)
	{
		g.setColour(juce::Colours::white.withAlpha(0.7f));
		g.drawFittedText("No track loaded",
			label.toNearestInt().reduced(10),
			juce::Justification::centred,
			2);
	}

	// Fixed needle at 12 o clock, vinyl rotates under it
	const float needleAng = -(float)juce::MathConstants<double>::halfPi;
	const float needleLen = radiusOuter * 0.98f;

	const float x2 = cx + std::cos(needleAng) * needleLen;
	const float y2 = cy + std::sin(needleAng) * needleLen;

	g.setColour(juce::Colours::white.withAlpha(0.9f));
	g.drawLine(cx, cy, x2, y2, 2.5f);

	g.setColour(accent.withAlpha(0.9f));
	g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
}

void DeckGUI::resized()
{
	auto area = getLocalBounds().reduced(10);

	// Top header row
	auto header = area.removeFromTop(24);
	deckTitleLabel.setBounds(header.removeFromLeft(90));
	trackTitleLabel.setBounds(header.reduced(2));

	// Waveform at top
	topWaveArea = area.removeFromTop(80);
	waveformDisplay.setBounds(topWaveArea.reduced(2));

	// Sliders block (all horizontal, together)
	auto sliderArea = area.removeFromTop(100);

	const int rowH = 30;
	const int labelW = 80;

	auto posRow = sliderArea.removeFromTop(rowH);
	posLabel.setBounds(posRow.removeFromLeft(labelW));
	posSlider.setBounds(posRow.reduced(4));

	auto volRow = sliderArea.removeFromTop(rowH);
	volLabel.setBounds(volRow.removeFromLeft(labelW));
	volSlider.setBounds(volRow.reduced(4));

	auto speedRow = sliderArea.removeFromTop(rowH);
	speedLabel.setBounds(speedRow.removeFromLeft(labelW));
	speedSlider.setBounds(speedRow.reduced(4));

	// Deck middle section first, so platter and EQ keep their size
	const int transportH = 36;
	const int cueH = 34;
	const int topInfoH = 26;

	auto middle = area.removeFromTop(area.getHeight() - (topInfoH + transportH * 3 + cueH));

	// platter + EQ on right
	const int sideW = 260;
	rightEqArea = middle.removeFromRight(sideW);
	platterArea = middle.reduced(10);

	auto eq = rightEqArea.reduced(6);

	int labelH = 18;
	int sliderW = eq.getWidth() / 3;

	// LOW
	auto lowArea = eq.removeFromLeft(sliderW);
	lowEqLabel.setBounds(lowArea.removeFromTop(labelH));
	lowEqSlider.setBounds(lowArea.reduced(10, 4));

	// MID
	auto midArea = eq.removeFromLeft(sliderW);
	midEqLabel.setBounds(midArea.removeFromTop(labelH));
	midEqSlider.setBounds(midArea.reduced(10, 4));

	// HIGH
	auto highArea = eq;
	highEqLabel.setBounds(highArea.removeFromTop(labelH));
	highEqSlider.setBounds(highArea.reduced(10, 4));

	// Bottom controls use whatever space remains
	auto bottomArea = area;

	auto topInfo = bottomArea.removeFromTop(topInfoH);
	bpmLabel.setBounds(topInfo.reduced(2));

	// LOAD button row
	auto loadRow = bottomArea.removeFromTop(transportH).reduced(2);
	loadButton.setBounds(loadRow.reduced(2));

	// PLAY + STOP row
	auto transport = bottomArea.removeFromTop(transportH).reduced(2);
	auto btnW = (transport.getWidth() - 4) / 2;
	playButton.setBounds(transport.removeFromLeft(btnW).reduced(2));
	stopButton.setBounds(transport.removeFromLeft(btnW).reduced(2));

	// Cue buttons row
	auto cueRow = bottomArea.removeFromTop(cueH);
	auto cueW = cueRow.getWidth() / (int)cueButtons.size();
	for (int i = 0; i < (int)cueButtons.size(); ++i)
		cueButtons[i]->setBounds(cueRow.removeFromLeft(cueW).reduced(2));

	// Clear cues row
	auto clearRow = bottomArea.removeFromTop(transportH).reduced(2);
	clearCuesButton.setBounds(clearRow.reduced(2));
}

void DeckGUI::handlePlayStopButton(juce::Button* button)
{
	if (button == &playButton)
	{
		std::cout << "Play button was clicked " << std::endl;
		player->start();
	}

	if (button == &stopButton)
	{
		std::cout << "Stop button was clicked " << std::endl;
		player->stop();
	}
}

void DeckGUI::handleLoadButton()
{
	auto fileChooserFlags = FileBrowserComponent::canSelectFiles;

	fChooser.launchAsync(fileChooserFlags, [this](const FileChooser& chooser)
		{
			File chosenFile = chooser.getResult();
			if (chosenFile.existsAsFile())
				loadFile(chosenFile);
		});
}

void DeckGUI::handleClearCuesButton()
{
	for (int i = 0; i < 8; ++i)
	{
		hotCues[i] = -1.0;
	}

	refreshCueVisuals();

	DBG("All cues cleared.");
	if (onHotCuesChanged && currentTrackFile.existsAsFile())
		onHotCuesChanged(currentTrackFile, hotCues);
}

bool DeckGUI::handleCueButtons(juce::Button* button)
{
	for (int i = 0; i < 8; ++i)
	{
		if (button == cueButtons[i].get())
		{
			double currentTime = player->getPositionInSeconds();

			if (ModifierKeys::getCurrentModifiers().isShiftDown())
			{
				hotCues[i] = currentTime;
				refreshCueVisuals();
				DBG("Cue " + String(i + 1) + " modified at " + String(currentTime));

				if (onHotCuesChanged && currentTrackFile.existsAsFile())
					onHotCuesChanged(currentTrackFile, hotCues);
			}
			else
			{
				if (hotCues[i] < 0.0)
				{
					hotCues[i] = currentTime;
					refreshCueVisuals();
					DBG("Cue " + String(i + 1) + " set at " + String(currentTime));

					if (onHotCuesChanged && currentTrackFile.existsAsFile())
						onHotCuesChanged(currentTrackFile, hotCues);
				}
				else
				{
					player->setPosition(hotCues[i]);
					DBG("Jumped to Cue " + String(i + 1));
				}
			}

			return true;
		}
	}

	return false;
}

void DeckGUI::buttonClicked(Button* button)
{
	if (button == &playButton || button == &stopButton)
	{
		handlePlayStopButton(button);
		return;
	}

	if (button == &loadButton)
	{
		handleLoadButton();
		return;
	}

	if (button == &clearCuesButton)
	{
		handleClearCuesButton();
		return;
	}

	if (handleCueButtons(button))
		return;
}

// The function determines which slider triggered the event and updates the corresponding parameter in DJAudioPlayer
void DeckGUI::sliderValueChanged(Slider* slider)
{
	if (slider == &volSlider)
	{
		player->setGain(slider->getValue());
	}

	if (slider == &speedSlider)
	{
		player->setSpeed(slider->getValue());
	}

	if (slider == &posSlider)
	{
		player->setPositionRelative(slider->getValue());
	}

	auto snapToZero = [](Slider* s)
		{
			if (std::abs(s->getValue()) < 0.5)
				s->setValue(0.0);
		};

	// EQ (fixed braces) + notify persistence
	if (slider == &lowEqSlider)
	{
		snapToZero(slider);
		player->setLowEQGainDb((float)lowEqSlider.getValue());
	}
	else if (slider == &midEqSlider)
	{
		snapToZero(slider);
		player->setMidEQGainDb((float)midEqSlider.getValue());
	}
	else if (slider == &highEqSlider)
	{
		snapToZero(slider);
		player->setHighEQGainDb((float)highEqSlider.getValue());
	}

	// Notify persistence when EQ changes
	if ((slider == &lowEqSlider || slider == &midEqSlider || slider == &highEqSlider) &&
		currentTrackFile.existsAsFile() && onEQChanged)
	{
		onEQChanged(currentTrackFile,
			(float)lowEqSlider.getValue(),
			(float)midEqSlider.getValue(),
			(float)highEqSlider.getValue());
	}
}

bool DeckGUI::isInterestedInFileDrag(const StringArray& files)
{
	std::cout << "DeckGUI::isInterestedInFileDrag" << std::endl;
	return true;
}

void DeckGUI::filesDropped(const StringArray& files, int x, int y)
{
	std::cout << "DeckGUI::filesDropped" << std::endl;
	if (files.size() == 1)
	{
		juce::File f{ files[0] };
		if (f.existsAsFile())
			loadFile(f);
	}
}

// Periodically updates the waveform display playhead based on the current playback position of the track
void DeckGUI::timerCallback()
{
	waveformDisplay.setPositionRelative(player->getPositionRelative());

	// Force deck repaint so platter animation updates
	repaint(platterArea);
}

juce::String DeckGUI::formatCueTime(double seconds) const
{
	if (seconds < 0.0)
		return "Empty";

	const int mins = (int)(seconds / 60.0);
	const double secs = seconds - (double)mins * 60.0;
	return juce::String::formatted("%d:%06.3f", mins, secs);
}

void DeckGUI::refreshCueVisuals()
{
	for (int i = 0; i < 8; ++i)
	{
		const bool isSet = (hotCues[i] >= 0.0);

		cueButtons[i]->setColour(juce::TextButton::buttonColourId,
			isSet ? accent : juce::Colours::darkgrey);

		cueButtons[i]->setColour(juce::TextButton::textColourOnId,
			juce::Colours::black);

		cueButtons[i]->setColour(juce::TextButton::textColourOffId,
			juce::Colours::white);

		cueButtons[i]->setTooltip(isSet ? formatCueTime(hotCues[i]) : "Empty");
	}

	waveformDisplay.setCuePoints(hotCues);
}

void DeckGUI::loadFile(juce::File file)
{
	currentTrackFile = file;

	// Reset deck controls for new track
	posSlider.setValue(0.0);
	volSlider.setValue(1.0);
	speedSlider.setValue(1.0);

	player->setGain(1.0);
	player->setSpeed(1.0);
	player->setPositionRelative(0.0);

	// Loads an audio file into the waveform display
	player->loadURL(URL{ file });
	waveformDisplay.loadURL(URL{ file });

	trackTitleLabel.setText(friendlyTrackName(currentTrackFile), juce::dontSendNotification);

	// Visualisation
	const double trackBpm = player->getBPM();
	if (trackBpm > 0.0)
		bpmLabel.setText("BPM: " + juce::String(trackBpm, 1), juce::dontSendNotification);
	else
		bpmLabel.setText("BPM: --", juce::dontSendNotification);

	if (onTrackLoaded)
		onTrackLoaded(file);
}

void DeckGUI::setHotCues(const std::vector<double>& cues)
{
	hotCues = cues;

	if (hotCues.size() < 8) hotCues.resize(8, -1.0);
	if (hotCues.size() > 8) hotCues.resize(8);

	refreshCueVisuals();
	repaint();
}

juce::File DeckGUI::getCurrentTrackFile() const
{
	return currentTrackFile;
}

void DeckGUI::applyEQ(float low, float mid, float high)
{
	// Set sliders without triggering sliderValueChanged
	lowEqSlider.setValue(low, juce::dontSendNotification);
	midEqSlider.setValue(mid, juce::dontSendNotification);
	highEqSlider.setValue(high, juce::dontSendNotification);

	// Apply directly to DSP
	player->setLowEQGainDb(low);
	player->setMidEQGainDb(mid);
	player->setHighEQGainDb(high);
}

float DeckGUI::getLowEQ() const
{
	return (float)lowEqSlider.getValue();
}

float DeckGUI::getMidEQ() const
{
	return (float)midEqSlider.getValue();
}

float DeckGUI::getHighEQ() const
{
	return (float)highEqSlider.getValue();
}

juce::String DeckGUI::friendlyTrackName(const juce::File& f) const
{
	if (!f.existsAsFile())
		return "No track loaded";

	return f.getFileNameWithoutExtension();
}