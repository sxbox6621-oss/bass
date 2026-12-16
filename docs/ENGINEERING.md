# Engineering and validation

[Overview](../README.md) · [User guide](USER_GUIDE.md) · [Screenshot gallery](screenshots/README.md)

## System architecture

```mermaid
flowchart LR
    H[Legacy VST2 host] -->|MIDI events and audio blocks| ABI[Legacy ABI adapter]
    UI[Win32 editor] -->|Atomic normalized parameters| P[Parameter store]
    P --> E[12-voice modal engine]
    ABI --> E
    E --> FX[Signal processing]
    FX --> Out[Stereo output]
    ABI <-->|State chunk and automation| P
    E -->|Peak and current note| UI
```

| Component | Responsibility |
| --- | --- |
| `src/Engine.h` | Parameter definitions, model descriptors, note allocation/excitation, damped resonators, MIDI, previews and signal processing |
| `src/LegacyABI.h` | Minimal independent legacy plug-in interface structures and enums |
| `src/Plugin.h`, `src/Plugin.cpp` | Host callbacks, entry point, MIDI event buffer, state chunk, plug-in metadata |
| `src/EditorWin.cpp` | Embedded GDI/GDI+ editor, model/preset menus, hardware-style rotary controls, original embedded raster instruments, draggable markers and keyboard |
| `tests/HostSmoke.cpp` | Cross-platform host harness that loads compiled plug-in and exercises audio, MIDI, state and Windows editor lifecycle |
| `tests/EditorCapture.cpp` | Windows host harness that embeds the actual editor and saves each page plus four additional model previews as PNGs using its native painting path |
| `CMakeLists.txt` | C++17 build targets and CTest registration |
| `.github/workflows/build.yml` | Windows and Linux x64 CI builds, smoke tests and binary uploads |
| `.github/workflows/screenshots.yml` | Windows screenshot capture, artifact upload and publication to the repository |

## Sample-free synthesis

A note creates one synthesis voice with up to 28 inharmonic resonant modes. Frequency follows standard equal temperament (A4 = 440 Hz), with a cents detune offset, velocity scaling and slight randomized excitation.

For mode index n starting at 1, its frequency ratio approximates:

```text
ratio = n * sqrt(1 + modelStiffness * 0.00012 * n²)
```

The excitation combines a sinusoidal pluck-position response, modal amplitude rolloff shaped by technique/force/age/gauge/winding, the blended pickup response, tone damping and a model-specific weight. The modal amplitude decays exponentially, with faster loss for higher modes and stronger palm muting. Harmonics above 46% of the sample rate at note-on are suppressed.

Each mode is represented by a complex oscillator rotated by a precomputed sine/cosine coefficient; the coefficients are refreshed every 24 samples to follow frequency updates, pitch bends and vibrato. Fundamental oscillators use per-mode decay; the note envelope attacks in approximately 4 ms and releases with mute-dependent damping. A short noise transient represents excitation noise. The engine has 12 fixed voice slots, selects an available slot or steals a released/older voice, and avoids heap allocation during render.

### Model families

Internal model coefficients are original arbitrary synthesis weights, not measured physical units or commercial instrument analyses. Each model has brightness, sustain, stiffness, resonance and pickup coefficients, as defined in `models[]` in `Engine.h`.

| Model | Brightness | Sustain | Stiffness | Resonance | Pickup |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vintage Split | .51 | 1.10 | .12 | .40 | .55 |
| Offset Dual | .72 | 1.20 | .09 | .25 | .75 |
| Classic Single | .57 | .91 | .13 | .53 | .60 |
| Studio Humbucker | .48 | 1.40 | .12 | .32 | .90 |
| Modern Five | .85 | 1.40 | .08 | .16 | .88 |
| Deep Six | .60 | 1.50 | .08 | .25 | .75 |
| Short Scale | .40 | .79 | .21 | .65 | .60 |
| Hollow Body | .36 | .85 | .17 | .86 | .50 |
| Fretless Studio | .53 | 1.40 | .07 | .55 | .65 |
| Fretless Modern | .75 | 1.55 | .07 | .35 | .80 |
| Upright Pizz | .31 | .72 | .27 | .94 | .68 |
| Upright Jazz | .42 | .84 | .23 | .90 | .70 |

### Signal processing order

```mermaid
flowchart TD
    A[Voice oscillators + attack noise] --> B[Velocity / envelope / expression]
    B --> C[Sum voices + sub octave]
    C --> D[Low / mid / high EQ]
    D --> E[Envelope compressor]
    E --> F[Drive saturation]
    F --> G[Active circuit]
    G --> H[Amplifier]
    H --> I[Cabinet filter]
    I --> J[Stereo chorus]
    J --> K[Master volume and bounded stereo output]
```

The EQ uses two one-pole filters with nominal crossover frequencies 150 Hz and 1.8 kHz. The compressor uses a smoothed level estimate. Amp choices apply alternate nonlinear saturation curves; cabinet choices use one-pole low-pass approximation (nominally 4.9 kHz and 2.3 kHz). The chorus uses a fixed-length 4,096-sample circular delay with a 0.45 Hz LFO and nominal 14 ± 3 ms delay. These are intentionally lightweight approximations, not impulse responses or detailed circuit models.

## Host integration

- Legacy entry symbol: `VSTPluginMain`.
- Plug-in name/product: Bass; vendor string: Independent.
- Independent four-character ID: `0x42737345` (BssE); reported legacy API version 2400.
- Zero audio inputs and two float outputs; single program; synth/replacing/chunk flags; Windows editor flag only.
- Sample rate clamped to 8–192 kHz internally. Tested rates: 44.1, 48, 96 and 192 kHz.
- MIDI queue capacity: 1,024 events. Stable insertion sort by sample offset; events beyond a block are retained with decremented offset.
- Parameter values: 39 atomically accessed normalized floats, clamped 0–1. Host reads and writes by zero-based index. Discrete step quantization is defined by the spec table.
- Host automation: UI sends begin/edit/end automation notifications; groove preview is marked nonautomatable.
- Session state: fixed-size versioned chunk with magic `0x42535331`, version 1, 39 float values, 24-byte program name (188 bytes with the current structure). Groove preview is saved/restored as off. Unknown size, magic or version is rejected.
- GUI: GDI/GDI+ child window 1240 × 800, custom double-buffered painting, regular timer refresh, peak and current-note atomics, and mouse interactions. All screenshots are rendered by this same paint path. Five transparent original photorealistic instrument images are embedded as DLL resources, decoded via GDI+, and selected according to string count and model family. The virtual-position overlays control the DSP, not a physical movement of photographed hardware.

## Reproducible tests

`HostSmoke` dynamically loads the compiled library, finds the actual entry point, and verifies:

1. Correct instrument ABI, parameter count and stereo output.
2. Silence without notes.
3. A note with sample offset 257 produces audible signal after that point only.
4. Release decays to the tested threshold.
5. State chunk restores changed values.
6. All 12 families produce audio at 44.1, 48, 96 and 192 kHz, with varied techniques.
7. Pitch bend dispatch and all-sound-off messages are exercised.
8. Internal groove preview produces audio.
9. On Windows, native editor dimensions, open, redraw and close.

The local Linux host test passed, as did the initial [Windows and Linux GitHub workflow](https://github.com/sxbox6621-oss/bass/actions/runs/49825393280). The test asserts finite, bounded rendered samples. It is a smoke test, not frequency-response measurement, real-time CPU benchmarking or full VST conformance certification.

## Screenshot methodology

The screenshot host loads the built Windows DLL via the same legacy entry point, creates a host window, calls the plug-in's editor-open operation, and finds the actual embedded child. It selects each of the seven navigation tabs and four additional instrument models using the editor's standard mouse message path and sends `WM_PRINTCLIENT` to draw the real interface into a 1240 × 800 bitmap. It verifies expected background and selected-tab pixels and encodes the image as PNG via Windows GDI+. The workflow uploads the gallery as an Actions artifact and commits the eleven PNGs to `docs/screenshots/` on main.

Regenerate on a Windows development machine:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.\build\Release\EditorCapture.exe .\build\Release\Bass.dll .\docs\screenshots
```

## Known limitations

- This is an independent, first implementation of a modeled-bass workflow with its own GUI and synth engine. It does not reproduce a commercial interface, proprietary algorithm, model set, sample or recorded sound.
- String count and tuning determine the lowest accepted MIDI note and visual setup; there is no fret-by-fret string allocation. Model families use shared synthesis topology with different coefficients.
- Pickup response and most excitation parameters are evaluated on note-on, not continuously recalculated on a sustaining note. Fretless behavior is simplified modal damping. Mono glide is approximate.
- The sub octave is synthesized, not a pitch-tracking pedal model. Amp and cabinet options are simplified nonlinear/filter stages.
- Pattern preview has six fixed sequences, internally timed; no DAW sync, MIDI export or pattern import.
- The editor is fixed-size and Windows-only. High-DPI behavior, screen reader support and keyboard navigation have not been qualified. Linux has only host generic controls; macOS and 32-bit builds are not provided.
- Host compatibility and subjective sound quality require further validation in actual DAWs. VST2 is a discontinued SDK; verify applicable rights and host support for deployment. No third-party SDK or commercial instrument assets are bundled. There are five shared visual instrument families, rather than 12 distinct photographs; five/six-string images are fretted even if the DSP fretless option is enabled. The artwork is generated for this project and is not a full 3D simulation.
