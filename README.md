# 🎧 OtoDecks — DJ Application

> A two-deck DJ application built with C++ and the JUCE framework — real-time audio playback, 3-band EQ with DSP IIR filters, autocorrelation BPM detection, hot cues, waveform display with click-to-seek, a persistent music library, and per-track state storage across sessions.

![C++](https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![JUCE](https://img.shields.io/badge/JUCE-8DC63F?style=for-the-badge&logo=juce&logoColor=white)
![OOP](https://img.shields.io/badge/OOP-Design-blueviolet?style=for-the-badge)

---

## 📗 Table of Contents

- [📖 About the Project](#-about-the-project)
- [💻 Getting Started](#-getting-started)
  - [Prerequisites](#prerequisites)
  - [Building the Project](#building-the-project)
- [📄Project Demonstration](#-project-demonstration)
- [🗂 Project Structure](#-project-structure)
- [🧩 Components](#-components)
  - [MainComponent](#maincomponent)
  - [DJAudioPlayer](#djaudioplayer)
  - [DeckGUI](#deckgui)
  - [WaveformDisplay](#waveformdisplay)
  - [PlaylistComponent](#playlistcomponent)
  - [TrackStateStore](#trackstatestore)
- [✨ Features](#-features)
  - [Core Features](#core-features)
  - [Extension Features](#extension-features)
- [🔭 Possible Future Improvements](#-possible-future-improvements)
- [👤 Author](#-author)
- [🤝 Contributing](#-contributing)
- [📝 License](#-license)

---

## 📖 About the Project

**OtoDecks** is an Object-Oriented Programming (OOP) coursework project — a desktop DJ mixing application built in C++ using the [JUCE](https://juce.com/) audio framework. It provides two independent decks that each load, play, and process audio, routed through a shared JUCE `MixerAudioSource` for simultaneous real-time playback.

The application follows a clean separation of concerns: audio logic lives in `DJAudioPlayer`, GUI controls in `DeckGUI`, waveform rendering in `WaveformDisplay`, library management in `PlaylistComponent`, and cross-session persistence in `TrackStateStore`. All components are wired together in `MainComponent`.

---

## 💻 Getting Started

### Prerequisites

- [JUCE](https://juce.com/get-juce/) (v7 or later) with [Projucer](https://juce.com/discover/projucer)
- A C++17-compatible compiler:
  - macOS: Xcode
  - Windows: Visual Studio 2019 or later
  - Linux: GCC / Clang + JUCE Linux dependencies

### Building the Project

**1. Open in Projucer**

Launch Projucer and open `OtoDecks_Project_Final.jucer`.

**2. Set your JUCE path**

Go to **File → Global Paths** and point it to your JUCE installation directory.

**3. Export to IDE**

Click **Save Project and Open in IDE**. Projucer generates the platform-specific project files.

**4. Build and run**

Build and run from Xcode, Visual Studio, or your IDE. Use **Add Tracks** in the playlist to load audio files, then drag tracks to a deck or use the Load buttons.

> **Supported formats:** MP3, WAV, AIFF, FLAC, OGG — any format supported by JUCE's `AudioFormatManager`.

---

## 📄 Project Demonstration

![Preview](docs/demo1.png)
![Preview](docs/demo3.png)
![Preview](docs/demo4.png)

[📄Project Report](docs/OtoDecks-Report.pdf)

---

## 🗂 Project Structure

```
OtoDecks_Submission/
│
├── OtoDecks_Project_Final.jucer     # JUCE project file (open with Projucer)
│
└── Source/
    ├── Main.cpp                     # Application entry point
    ├── MainComponent.cpp/.h         # Root component — wires decks, mixer, and playlist
    ├── DJAudioPlayer.cpp/.h         # Audio engine — playback, EQ, BPM analysis
    ├── DeckGUI.cpp/.h               # Deck UI — controls, hot cues, EQ sliders, waveform
    ├── WaveformDisplay.cpp/.h       # Waveform renderer with playhead, cue markers, hover guide
    ├── PlaylistComponent.cpp/.h     # Music library table with persistent storage
    └── TrackStateStore.cpp/.h       # JSON-based per-track hot cue and EQ persistence
```

---

## 🧩 Components

<h3 id="maincomponent">MainComponent</h3>

The root `AudioAppComponent` that owns all other components. It instantiates two `DJAudioPlayer` / `DeckGUI` pairs, adds both players to a `MixerAudioSource`, and forwards JUCE audio callbacks (`prepareToPlay`, `getNextAudioBlock`, `releaseResources`) down to the mixer. It owns the shared `AudioFormatManager`, `AudioThumbnailCache`, `PlaylistComponent`, and `TrackStateStore`, passing references into child components as needed. A `TooltipWindow` is registered here so all controls show hover tooltips.

---

<h3 id="djaudioplayer">DJAudioPlayer</h3>

The audio engine for a single deck. Wraps a JUCE `AudioTransportSource` (play/stop/seek) and a `ResamplingAudioSource` (speed control), and processes output through a `juce::dsp::ProcessorChain` of three `IIR::Filter` nodes — low shelf, peaking mid, and high shelf. Gain for each band is set in dB and filter coefficients are rebuilt whenever a band value or the sample rate changes via `updateEQFilters()`.

BPM is detected automatically when a track loads via `analyseBPMFromFile()`. The method reads the audio file into a mono buffer, computes a half-wave-rectified amplitude envelope, and runs `estimateBPMUsingAutocorrelation()` over the envelope to find the dominant inter-beat interval — converted to BPM and stored in the `bpm` member, then displayed on the deck label.

---

<h3 id="deckgui">DeckGUI</h3>

The interactive control surface for one deck. Implements `Button::Listener`, `Slider::Listener`, `FileDragAndDropTarget`, and `Timer` to handle all user input and periodic UI updates.

Controls include Play/Stop, Load (file chooser), volume, speed, and position sliders, three EQ sliders (±12 dB), up to four hot cue buttons, and Clear Cues. The deck index (1 or 2) drives an accent colour — teal for Deck 1, purple for Deck 2 — applied to sliders, labels, and a decorative platter drawn in `drawPlatter()`.

`timerCallback()` fires at ~30 fps to keep the waveform playhead and position slider in sync. Hot cue buttons show their time in `MM:SS` format — clicking an empty slot records the current position; clicking a set slot seeks to it. Changes to hot cues and EQ are broadcast via `std::function` callbacks (`onHotCuesChanged`, `onEQChanged`) so `MainComponent` can persist them via `TrackStateStore`.

---

<h3 id="waveformdisplay">WaveformDisplay</h3>

A custom `Component` that renders the audio waveform using JUCE's `AudioThumbnail`. Subscribes to thumbnail change events and repaints as the file is analysed. Draws the waveform, a vertical playhead at the current relative position, up to four coloured cue point markers, and a hover guide line that tracks `mouseMove`. Clicking fires an `onSeekRequested` callback, making the waveform a seekable progress bar.

Waveform, playhead, and cue colours are set externally via `setColours()` so each deck uses its own accent palette.

---

<h3 id="playlistcomponent">PlaylistComponent</h3>

A `TableListBoxModel` displaying the user's music library. Each row holds a `Track` struct (file, title, duration in seconds). Three columns: title, duration formatted as `MM:SS`, and per-row Load buttons for Deck 1 and Deck 2. Buttons trigger `onLoadDeck1` / `onLoadDeck2` callbacks wired to `DeckGUI::loadFile()`.

Rows loaded on each deck are highlighted with the corresponding accent colour. The library is saved as a plain-text file (one path per line) in the application data directory and reloaded at startup automatically.

---

<h3 id="trackstatestore">TrackStateStore</h3>

Handles cross-session persistence of per-track metadata. Uses two JSON files in the application data directory — one for hot cues, one for EQ settings — keyed by full file path.

The `EQState` struct stores both the "original" EQ (when first loaded) and "last" values (most recent user change), enabling the app to restore EQ on reload and detect user changes from baseline. `set*` methods write to in-memory maps and flush to disk immediately; `get*` methods read from memory for fast access.

---

## ✨ Features

<h3 id="core-features">Core Features</h3>

**Dual decks** — Two fully independent decks, each with a `DJAudioPlayer` and `DeckGUI`, mixed in real time through a JUCE `MixerAudioSource`.

**Playback controls** — Play, Stop, volume (gain), playback speed (via resampling), and a position slider for seeking.

**File loading** — Tracks can be loaded via the Load button, by dragging a file onto the deck surface, or via Load Deck 1 / Load Deck 2 buttons in the playlist.

**Waveform display** — Live-updating waveform with a playhead. Clicking anywhere on the waveform seeks to that position.

**Music library** — A persistent track table showing titles and durations, saved to disk and reloaded automatically on next launch.

---

<h3 id="extension-features">Extension Features</h3>

**3-band EQ** — Low, Mid, and High sliders (±12 dB) per deck, implemented as a JUCE DSP `ProcessorChain` of IIR filters. Coefficients recalculate on every band or sample rate change.

**BPM detection** — Autocorrelation-based beat analysis runs automatically on track load, displaying the estimated BPM on the deck label.

**Hot cues** — Up to four cue slots per deck. Empty slots record the current position; set slots jump to it. Labels show cue times in `MM:SS`. Hot cues are persisted to JSON per track and restored on next load.

**Per-track EQ persistence** — EQ settings are stored per track and restored automatically when a track is loaded onto a deck.

**Waveform cue markers** — Hot cue positions are drawn as coloured vertical markers on the waveform for a visual overview of cue placement.

**Waveform hover guide** — A faint vertical guide tracks the mouse over the waveform, aiding precise cue placement and seek targeting.

**Deck accent theming** — Teal for Deck 1, purple for Deck 2, applied consistently to sliders, labels, waveform colours, cue markers, and the decorative platter graphic.

**Playlist row highlighting** — Rows currently loaded on either deck are highlighted in the corresponding accent colour.

**Drag-and-drop loading** — Audio files can be dragged from the file manager and dropped directly onto a deck.

**Tooltip hints** — All controls display descriptive tooltips on hover via JUCE's `TooltipWindow`.

---

## 🔭 Possible Future Improvements

- Add a crossfader between the two decks
- Implement tap-tempo BPM override and sync between decks
- Add loop in/out point controls per deck
- Display a real-time spectrum analyser alongside the waveform
- Support MIDI controller mapping for hardware DJ controllers
- Add a search/filter field to the playlist for large libraries

---

## 👤 Author

👤 **Ashmal Zahra**

- GitHub: [@ashmalzahra](https://github.com/ashmalzahra)
- Twitter: [@AshmalZahraa](https://twitter.com/AshmalZahraa)
- LinkedIn: [ashmal-zahra](https://www.linkedin.com/in/ashmal-zahra)

---

## 🤝 Contributing

Contributions, issues, and feature requests are welcome!

Feel free to check the [issues page](https://github.com/ashmalzahra/event-booking-management-system/issues).

---

## 📝 License

This project is [MIT](./LICENSE) licensed.

---

<p align="center">C++ · JUCE · DSP IIR Filters · AudioTransportSource · Autocorrelation BPM · JSON Persistence</p>