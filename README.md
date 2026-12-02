# VOCAL STUDIO PRO

JUCE/C++ VST3 vocal-effects prototype. The initial implementation includes an 8-band parametric EQ, stereo reverb, tempo-aware stereo delay, host BPM display, scale-aware monophonic pitch tracking, and saved plugin parameters.

## Build on macOS
Requirements: Xcode Command Line Tools, CMake 3.22+, internet access on first configure (JUCE is fetched from its official repository).

```bash
git clone https://github.com/cristianofiicial6-music/CristianPlugins.git
cd CristianPlugins
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target VocalStudioPro_VST3
```

The VST3 bundle is generated under `build/VocalStudioPro_artefacts/Release/VST3/`.

## Scope and honest status
Pitch tracking currently detects a monophonic note and calculates the nearest note in the selected key/scale. It does **not yet pitch-shift or correct the audio**. A low-latency pitch-shifting engine is a separate DSP milestone. The EQ currently uses eight peaking bands; dynamic EQ, FFT spectrum display, draggable filter nodes and additional filter types are planned. Reverb and delay are functional prototypes. Host tempo sync works when the DAW exposes BPM through JUCE's playhead API.

## Roadmap
1. Low-latency pitch shifting and retune/humanize controls.
2. FFT analyzer, interactive EQ curve, HP/LP/shelf/notch and dynamic bands.
3. More reverb algorithms, stereo ping-pong delay and tempo divisions.
4. Presets, A/B compare, undo/redo and scalable UI.
5. Automated macOS CI build and downloadable artifact.
