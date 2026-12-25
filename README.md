# RE|TUNE

![RE|TUNE](docs/screenshot.png)

Real-time pitch correction (auto-tune) and pitch shifting for macOS — VST3 + AU, universal (Apple Silicon and Intel).

## Install

1. Unzip, open **Terminal**, type `bash ` (with a space), drag `build.sh` into the Terminal window, press Return.
2. If asked to install Apple's Command Line Tools, click **Install**, wait, then run step 1 again.
3. First build downloads JUCE and takes a few minutes. When it says **Done!**, the plug-in is installed.
4. In Ableton Live: **Live → Settings/Preferences → Plug-Ins**, turn on **Use VST3 Plug-in System Folders**, then click **Rescan**.
5. Browser → **Plug-Ins → VST3 → klinkam.xyz → RE-TUNE**. Drag it onto an audio track.

## Controls

| Control | What it does |
|---|---|
| Key / Scale | Which notes the voice snaps to. Chromatic = every semitone. |
| Retune Speed | How fast notes snap. *Instant* (0 ms) = robotic hard-tune; 20–50 ms natural; 100 ms+ subtle. |
| Humanize | Relaxes correction on long, held notes so vibrato survives. |
| Shift | Transpose ±12 semitones. |
| Fine | Detune ±100 cents. |
| Mix | Dry/wet blend (delay-aligned). |

Double-click any knob to reset it.

## Tips

- Works best on a single, dry voice (or any monophonic instrument). Put it before reverb/delay.
- For live singing: arm the track, set Monitor to **In**, and use a low buffer size (128 or below) in Live's Audio settings. RE|TUNE adds about 29 ms of latency, which Live compensates on playback.
- For the classic hard-tune effect: Retune Speed = Instant, Humanize = 0, pick the song's key.

## Project layout

- `Source/PitchEngine.h` — the DSP (YIN pitch detection + PSOLA shifting), no JUCE dependency
- `Source/PluginProcessor.*`, `Source/PluginEditor.*` — plug-in wrapper and UI (JUCE 9), styled after klinkam.xyz in a Windows 98 frame
- `Resources/` — spiral logo and the Doto and Pixelify Sans fonts (SIL Open Font License 1.1, licences in `Resources/OFL-*.txt`), compiled into the plug-in
- `tests/engine_test.cpp` — offline tests with synthetic voices (`g++ -O2 -std=c++17 -ISource tests/engine_test.cpp`)
