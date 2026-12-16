# Bass

An independent, unbranded, sample-free virtual bass instrument for legacy plug-in hosts. 
This is an original implementation of a modeled-bass workflow: select an instrument family, configure playing technique and strings, position pickups, shape the signal, and audition with MIDI. No commercial plug-in code, graphics, presets, recordings, or MIDI grooves are included.

## Download / build

**Windows x64:** Open the repository's **Actions** tab, select a successful **Build and test Bass** run, and download its `Bass-Windows-x64` artifact. Extract `Bass.dll` into a legacy VST2 plug-in folder configured in your DAW, then rescan. Insert it as a stereo instrument and route MIDI notes to it.

To compile yourself using Visual Studio 2022 (Desktop development with C++) and CMake:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The binary is at `build/Release/Bass.dll`. No external audio framework or legacy SDK is downloaded by this project.

**Linux x64:** The shared-library build has no native editor; use the host's parameter controls. Build with a C++17 compiler and CMake:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Output: `build/Bass.so`. A direct compiler build is also possible:
```sh
g++ -std=c++17 -O2 -fPIC -shared src/Plugin.cpp -o Bass.so
g++ -std=c++17 -O2 tests/HostSmoke.cpp -ldl -o HostSmoke
./HostSmoke ./Bass.so
```

## Using the editor (Windows)

The seven pages are arranged around an original instrument diagram, a model/preset selector, master meter, signal-path view, and an on-screen MIDI keyboard. Click discrete controls to choose an option; click and drag the continuous sliders horizontally or vertically. Drag the highlighted pluck marker or pickups directly on the instrument diagram. The host can automate continuous and discrete synthesis parameters.

| Page | Controls |
| --- | --- |
| Models | 12 original bass families, 4/5/6 strings, fretless, output |
| Performance | Finger, pick and slap, hand position, force, palm mute, noise, variation, mono and glide |
| Strings | Count, tuning range, gauge, age, round/flat winding, fretless, action, detune |
| Pickups | Two independently positioned pickups, split/single/humbucker/off, blend, active circuit, tone |
| Effects | Compression, drive, octave, stereo chorus, amp, cabinet and 3-band EQ |
| MIDI | Bend range, vibrato and performance controls; velocity, pitch bend, CC1, CC7/11, CC64, all-notes-off |
| Grooves | Six original internally timed patterns, tempo and start/stop |

The preset menu provides six starting settings, not copies of commercial presets. Model and string controls primarily affect newly struck notes; continuous output and effects affect the entire signal. The groove preview is internal, does not write MIDI to a DAW or follow the DAW transport, and is disabled on state restoration.

## Architecture

- Fixed-size 12-voice, 28-mode sample-free synthesis engine: per-note excitation based on playing technique, pluck position, string characteristics and pickup aperture; damped inharmonic resonators, release damping, vibrato, and transient noise.
- 39 normalized parameters, MIDI with sample-offset note events, pitch bend and expression, state chunk serialization, stereo output. No heap allocation in block rendering.
- Native Win32 editor, created as a child of the host editor window; no third-party graphics or assets.
- Minimal independent legacy ABI bridge (entry point `VSTPluginMain`), not the discontinued VST2 SDK.

## Validation and limits

The automated host smoke test loads the actual binary, checks the legacy entry point, sends sample-offset MIDI, verifies silence and audio output, checks release decay and state round trip, exercises the 12 families at 44.1/48/96/192 kHz, dispatches pitch bend, and tests pattern playback. On Windows it also opens and closes the native child editor.

This is a first engineered implementation, not a bit-for-bit commercial reproduction. The modal synthesis approximates bass behavior; it is not an acoustic match to another instrument, and lacks advanced mechanical/continuous string interaction, a full articulation library, or a large MIDI pattern browser. Standard and raised/drop tuning affect the playable note floor, not a manual fret-by-fret string assignment. Mono glide is approximate. Native GUIs outside Windows, DAW-specific interoperability, DPI scaling, and subjective mix quality still require validation. No claim of compatibility with every VST2 host is made.

Steinberg discontinued its VST2 SDK in 2018 ([announcement](https://forums.steinberg.net/t/vst-2-sdk-discontinued/201774)). This project contains no SDK or proprietary commercial plug-in assets. Verify your distribution rights and the requirements of your target host before distributing legacy plug-in binaries.
