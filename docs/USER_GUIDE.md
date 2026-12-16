# Bass user guide

[Return to repository overview](../README.md) · [Screenshot gallery](screenshots/README.md) · [Engineering notes](ENGINEERING.md)

## 1. Install and start playing

Download the latest successful build from the [Actions page](https://github.com/sxbox6621-oss/bass/actions/workflows/build.yml). Extract the archive and copy only `Bass.dll` (Windows x64) or `Bass.so` (Linux x64) to your DAW's configured legacy plug-in scan path. Rescan and look for **Bass**, listed with the generic vendor identifier **Independent**. Choose an instrument track, set its input to your keyboard/controller or a MIDI region, and route its stereo output to a mixer channel.

The native Windows editor is 1240 × 800 pixels. On Linux, use the host's parameter editor. There is no standalone application.

### Quick-start workflow

1. Choose a family at the top of the editor, or select a starting preset.
2. On **Performance**, select Finger, Pick or Slap; adjust force and pluck position.
3. On **Strings**, choose the playable range, winding, age and other string behavior.
4. On **Pickups**, select pickup types, drag the virtual pickup position markers in the instrument view, and adjust blend and tone.
5. On **Effects**, choose an amp/cabinet and adjust drive, compression or EQ.
6. Play notes from MIDI or the on-screen keyboard. Watch the output meter; adjust Output if needed.
7. Use **Grooves** to preview a built-in pattern at the selected internal tempo.

The model view has five original visual instrument families. The string-count and model selections update the visible artwork; changing pickups moves a virtual DSP marker rather than the photographed pickup hardware. Click a menu to select discrete options, click a toggle to switch it, and drag the rotary controls horizontally or vertically to alter them. The Performance/Pickups pages have draggable virtual-position markers on the original instrument image; the photographed hardware does not move. Most sound-design choices affect new notes; retrigger the note to hear excitation changes.

## 2. Bass families and starting presets

These are original synthesis parameter sets, not sampled or licensed commercial instrument models. Brightness, sustain, stiffness, body response and pickup weighting differentiate their modeled behavior.

| Family | Intended character | Editor string/fretless setup when selected |
| --- | --- | --- |
| Vintage Split | Rounded, medium-bright and balanced | Four strings, fretted |
| Offset Dual | Brighter, longer decay | Four strings, fretted |
| Classic Single | Shorter sustain and pronounced resonant response | Four strings, fretted |
| Studio Humbucker | Warmer, sustained with strong pickup weighting | Four strings, fretted |
| Modern Five | Bright, relatively long sustain | Five strings, fretted |
| Deep Six | Sustained, moderate brightness | Six strings, fretted |
| Short Scale | Darker and shorter decay | Four strings, fretted |
| Hollow Body | Dark, strongly resonant | Four strings, fretted |
| Fretless Studio | Round, long decay with fretless treatment | Four strings, fretless |
| Fretless Modern | Brighter, long-decaying fretless tone | Four strings, fretless |
| Upright Pizz | Darker, quicker decay and high body response | Four strings, fretless |
| Upright Jazz | A somewhat brighter upright-inspired response | Four strings, fretless |

Model picker selection in the native editor sets the string count and fretless switch; directly automating the Model parameter need not update these other controls. The upright models are approximations in the same synthesis engine, not distinct acoustic-body simulations.

| Preset | Changes relative to the default setup |
| --- | --- |
| Studio Bass | Default instrument and signal path |
| Warm Vintage | Darker tone, tube amp, bridge pickup off |
| Bright Pick | Offset Dual, pick, stronger attack and fully open tone |
| Funk Slap | Modern Five model, five strings, slap, stronger attack and compression |
| Deep Fretless | Fretless Studio, fretless switch, moderated tone, longer glide |
| Clean DI | Direct amp/cabinet, no drive or compression |

The editor's six presets are starting settings. The legacy host sees one program plus the serialized state chunk; the preset menu is not a separately browsable legacy program bank.

## 3. Complete parameter reference

All 39 parameters use normalized host values in the range 0–1. Discrete options are quantized to evenly spaced steps; continuous values use the display mapping indicated below. IDs are zero-based ABI indices from `src/Engine.h`; hosts may truncate displayed names to seven characters because of the legacy interface. The front panel uses fuller labels. Where a control is listed on multiple pages, those controls refer to the same parameter.

| ID | Parameter | Range / options | Default | What it does |
| ---: | --- | --- | --- | --- |
| 0 | Model | 12 families (table above) | Vintage Split | Sets modal brightness, decay, stiffness, body response and pickup weighting for new notes. |
| 1 | Technique | Finger / Pick / Slap | Finger | Changes upper-harmonic excitation and attack noise. |
| 2 | Pluck position | 0–100% | 28% | Moves the virtual excitation point, changing harmonic balance. |
| 3 | Attack force | 0–100% | 56% | Changes attack strength and brightness alongside MIDI velocity. |
| 4 | Palm mute | 0–100% | 5% | Reduces sustain and shortens note release. |
| 5 | Finger noise | 0–100% | 12% | Adds a short synthesized noise transient. |
| 6 | Variation | 0–100% | 35% | Alters strike position, pitch and phase slightly between notes. |
| 7 | Monophonic | Off / On | Off | Releases existing notes on the same channel upon a new note. |
| 8 | Glide | 0–250 ms display | 30 ms | Adjusts pitch interpolation, especially between notes in mono mode. |
| 9 | Vibrato | 0–100% | 8% | Controls the depth of the approximately 5.1 Hz vibrato. |
| 10 | Strings | 4 / 5 / 6 | 4 | Changes displayed strings and the MIDI note floor. |
| 11 | Tuning | Drop / Standard / Raised | Standard | Changes the lowest allowed MIDI note by −2/0/+2 semitones. |
| 12 | Gauge | Light / Medium / Heavy | Medium | Changes the excitation brightness weighting. |
| 13 | String age | 0–100% | 18% | Dulls brightness and shortens decay. |
| 14 | Winding | Roundwound / Flatwound | Roundwound | Flatwound reduces upper-harmonic brightness. |
| 15 | Fretless | Off / On | Off | Applies fretless harmonic damping; fretless/upright models also apply it automatically. |
| 16 | String action | 0–100% | 38% | Scales the synthesized transient noise component. |
| 17 | Detune | −20 to +20 cents | 0 cents | Offsets pitch on newly excited notes. |
| 18 | Neck pickup | Off / Split coil / Single coil / Humbucker | Split coil | Selects the neck pickup's response and aperture weighting. |
| 19 | Bridge pickup | Off / Split coil / Single coil / Humbucker | Single coil | Selects the bridge pickup's response and aperture weighting. |
| 20 | Neck position | 0–100% | 42% | Positions the neck pickup along the modeled string. |
| 21 | Bridge position | 0–100% | 17% | Positions the bridge pickup along the modeled string. |
| 22 | Pickup balance | 0–100% | 38% | Blends neck response (0%) and bridge response (100%). |
| 23 | Active circuit | Off / On | Off | Adds active-circuit level shaping/saturation. |
| 24 | Tone | 0–100% | 78% | Sets high-mode attenuation; lower settings are darker. |
| 25 | Low EQ | −12 to +12 dB | 0 dB | Adjusts the low-band gain. |
| 26 | Mid EQ | −12 to +12 dB | 0 dB | Adjusts the mid-band gain. |
| 27 | High EQ | −12 to +12 dB | 0 dB | Adjusts the high-band gain. |
| 28 | Compressor | 0–100% | 22% | Reduces larger signals using an envelope-controlled gain stage. |
| 29 | Drive | 0–100% | 6% | Blends input with nonlinear saturation. |
| 30 | Octave | 0–100% | 0% | Mixes a synthesized sine sub-octave at half the note frequency. |
| 31 | Chorus | 0–100% | 0% | Adds modulated left/right delay for stereo widening. |
| 32 | Amplifier | Direct / Clean solid state / Warm tube | Clean solid state | Direct or alternative nonlinear amp shaping. |
| 33 | Cabinet | Direct / 4 × 10 / 1 × 15 | 4 × 10 | Direct or cabinet-response low-pass shaping. |
| 34 | Output | −36 to +12 dB | −1.4 dB display | Sets final gain before output limiting. |
| 35 | Bend range | 1–12 semitones (rounded display) | 2 semitones | Scales incoming MIDI pitch-bend range. |
| 36 | Groove | Six patterns (listed below) | Straight eighths | Selects the looping preview pattern. |
| 37 | Tempo | 60–220 BPM | 120 BPM | Controls internal groove timing. |
| 38 | Groove preview | Off / On | Off | Starts/stops internal playback; excluded from automation and restored state. |

EQ, drive, chorus, output, amplifier and cabinet change the running signal; the model, technique, string setup and pickup response are calculated on note-on. Bend and vibrato update sounding voices. Most host parameter automation is evaluated at block boundaries; incoming MIDI note events use their provided sample offsets.

## 4. MIDI control

| Message | Behavior |
| --- | --- |
| Note on (velocity 1–127) | Excites a new note with velocity-dependent level |
| Note off / note on velocity 0 | Releases corresponding note; sustain pedal can hold it |
| Pitch bend | Per-channel bend with the Bend range control |
| CC1 | Per-channel extra vibrato |
| CC7 or CC11 | Per-channel expression (both affect the same expression value) |
| CC64 | Sustain (64 or higher on) |
| CC120 | All sound off for channel |
| CC123 | All notes off for channel |
| CC121 | Reset channel controllers |

The note range is MIDI **28–96** (E1–C7 with middle C = C4) at standard four-string tuning; for five/six strings the floor becomes 23 (B0). Drop and Raised shift the floor by two semitones, not the pitch of every played note. The editor's keyboard spans MIDI 24–72; notes below the current floor are intentionally rejected. The engine accepts all 16 MIDI channels, with the internal groove and keyboard previews using channels 15 and 16 respectively (one-based).

## 5. Grooves

Six original fixed eight-step sequences use MIDI note 40 as their root. The pattern name is descriptive; there is no drag-and-drop MIDI-file export or host-tempo synchronisation.

| Pattern | Playback steps (semitones above root; — = rest) |
| --- | --- |
| Straight eighths | 0, 0, 7, 0, 12, 0, 7, 0 |
| Pocket funk | 0, —, 0, 7, —, 12, 0, 7 |
| Walking | 0, 4, 7, 9, 10, 9, 7, 4 |
| Syncopated | 0, —, 7, 0, —, 12, 7, — |
| Half time | 0, —, —, —, 7, —, —, — |
| Sixteenth drive | 0, 0, 0, 7, 12, 0, 7, 0 |

All other patterns use eighth-note step timing; Sixteenth drive uses sixteenth-note timing. Preview runs internally only while the audio host processes the instrument. It is disabled when restoring a session.

## 6. Troubleshooting

- **Cannot find plug-in:** verify a 64-bit host with legacy VST2 support, scan the folder actually containing the DLL/SO, and rescan. VST3-only and 32-bit hosts are not supported.
- **No sound:** route MIDI to an instrument track, ensure the audio engine is running, try MIDI 40, and ensure at least one pickup is enabled with a suitable blend. Check track/output level.
- **Quiet or short notes:** raise attack force, output, reduce palm mute/age, choose a more sustained model or verify expression CC7/11 values.
- **Unexpected silence on very low notes:** check the Strings and Tuning options and the playable-floor limits above.
- **No graphical editor on Linux:** this is an implemented platform limitation; use the generic host editor, or use Windows for the seven-page editor.
- **Preview not playing:** enable Groove preview and make sure the host is processing audio; it is not supported as a MIDI output source.
- **Rendering or scanning issue:** check the tested build and open an issue describing operating system, DAW/version, sample rate, reproduction steps and logs. Commercial DAW interoperability has not been certified.
