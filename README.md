# xc (JUCE VST3)

A minimal from-scratch compressor plugin with:
- **Threshold** knob (-60 dB to 0 dB)
- **Ratio** knob (1:1 to 20:1)
- **Dry/Wet** knob (0–100%)
- **Mode switch**: Downward (default) vs Upward compression
- **Live waveform scope** (`juce::AudioVisualiserComponent`) showing the post-processing (wet/dry-blended) output

## How the DSP works

Each channel runs a simple peak envelope follower (10ms attack / 100ms release,
hardcoded — not exposed as knobs to keep this simple) to track signal level.
That level (in dB) feeds a gain computer:

- **Downward mode**: signal *above* the threshold gets pulled back toward the
  threshold by `1/ratio`. Standard "turn down the loud parts" compression.
- **Upward mode**: signal *below* the threshold gets pushed up toward the
  threshold by `1/ratio`. Raises quiet parts instead of squashing loud ones.

The processed ("wet") signal is then blended with the untouched ("dry")
signal according to the Dry/Wet knob.

This is a feed-forward, single-band, no-lookahead compressor — intentionally
simple. No knee softening, no stereo-link options, no sidechain input.

## Building it

This can't be compiled/tested inside this sandbox (no audio plugin toolchain
or DAW here), so build it on your own machine:

1. Install a C++ compiler + CMake (3.22+).
2. From the project root:
   ```bash
   cmake -B build -S .
   # ln -s build/compile_commands.json . # and restart llvm/clangd extension lsp
   cmake --build build --config Release
   cp -R build/xc_artefacts/VST3/xc.vst3 ~/localhost/vsttmp
   ```
   The first configure will fetch JUCE via `FetchContent` (needs internet).
   If you'd rather use a local JUCE checkout:
   ```bash
   git clone --depth 1 --branch 8.0.15 https://github.com/juce-framework/JUCE.git ../JUCE
   cmake -B build -DJUCE_DIR=../JUCE
   cmake --build build --config Release
   ```
3. Find the built plugin under `build/xc_artefacts/Release/`:
   - `VST3/xc.vst3` — drop into your VST3 plugins folder
     (e.g. `~/.vst3` on Linux, `/Library/Audio/Plug-Ins/VST3` on macOS,
     `C:\Program Files\Common Files\VST3` on Windows).
   - `Standalone/xc` — runs on its own for quick testing
     without a DAW.

## Extending it

Some natural next steps if you want to take it further:
- Expose attack/release as knobs (`EnvelopeFollower::setTimes`).
- Add a soft knee around the threshold.
- Add stereo link (average the two channels' envelopes instead of running independently).
- Add sidechain input support via a second bus.
