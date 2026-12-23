# Momentum-Felucca

Felucca, Hügelton Instruments' groovebox firmware for the M-VAVE FM-1 (<https://github.com/hugelton/Felucca>, 1.8.6), ported to Electrotechnique's
Momentum (Teensy MicroMod, ILI9341 320x240, four push encoders, ten buttons, red/green LEDs).

This is an independent port. It is not made or supported by Hügelton Instruments, and has no connection to M-VAVE.
M-VAVE and FM-1 are their owners' trademarks.

What's kept from Felucca: all of the sound and sequencing. That's the 13 engines across 4 tracks and 8 voices, the 64-step
sequencer with p-locks and motion recording, songs, arp, scales and chords, FX, perform macros, factory sounds, user presets
and projects. Felucca's own UI logic drives every page.
What's new is the screen: Momentum's look, with four encoder corners, a title bar and a 312x126 panel.
Felucca's graphs (envelopes, the piano roll, the drum grid and so on) are drawn into that panel.

What's kept from Momentum: USB MIDI device, USB host MIDI (a keyboard on the host port, hubs supported), TRS MIDI in and
out, and audio to the I2S DAC and to USB audio, all at 44.1 kHz.

![Momentum-Felucca front panel](docs/front-panel.svg)

## Download

Get the latest firmware from the [releases page](https://github.com/Electrotechnique/Momentum-Felucca/releases/latest).
The current release is [1.0.1](https://github.com/Electrotechnique/Momentum-Felucca/releases/tag/v1.0.1), file
`momentum_felucca_V1_01.hex`.

The easiest way to install it is the **[web flasher](https://electrotechnique.cc/Momentum-Felucca/)**: connect
Momentum by USB, open the page in Chrome, Edge or Opera on a computer, and click Flash. There's nothing to install.

Or flash the hex like Momentum's own firmware, with TyUploader or Teensy Loader. The Momentum user manual covers both under
"Flashing Firmware". To build it yourself, see [Building](#building).

## Controls

The front panel diagram above shows every control. It's also available as a PNG, [docs/front-panel.png](docs/front-panel.png)
(3000x2400), for printing or sharing. `docs/front-panel.svg` is drawn by `tools/gen_panel_svg.py`; the PNG is the SVG
rendered in a browser at 2x.

### Buttons B1-B8

A tap opens the group on the button's top label. A hold opens the group on its second label. Tapping the button of the
group already shown goes to that group's next page. Holding it goes back to MAIN.

| Button | Tap | Hold |
|---|---|---|
| B1 | SOUND (EDIT 1, EDIT 2, FILTER, engine pages) | HOME (MAIN, MIXER, CLOCK, SONG) |
| B2 | LFO (LFO, LFO 2, DEST, MOD) | ARP |
| B3 | ENV (ENV, ENV DEST) | SEQ (STEP, DETAIL, PATTERN, AUTOMATION, TOOLS, PHRASES) |
| B4 | SCALE (SCALE, CHORD) | MIDI |
| B5 | VOICE | SETTINGS |
| B6 | FX (FX, INSERT, SLICER, DELAY, REVERB, CHORUS) | PERFORM |
| B7 | SAVE (SOUNDS, USER, PROJECT) | UNDO / REDO |
| B8 | PLAY / STOP | RECORD (arm this track) |

| Combination | Action |
|---|---|
| VOL▲ / VOL▼ tap | select track 1-4 |
| VOL▲ / VOL▼ hold | master volume |
| VOL▲ + VOL▼ together | KEYBOARD on/off: B1-B8 play C D E F G A B C, VOL▲/▼ change octave |
| B2 + B3 together | stop all: transport, notes and FX tails |

### Encoders

Each corner shows its parameter name and value. The encoder's colour matches its corner. Turn to change the value.
Turning faster takes bigger steps.

- Value pages: push resets the parameter to its default.
- Action pages (TOOLS, SONG and so on): push runs the action shown.
- MAIN: TL TRACK (push mutes it), TR TEMPO (push taps the tempo), BL ENGINE (push opens EDIT 1), BR SOUND (push opens the
  SOUNDS browser).
- STEP:
  - Melodic tracks: TL moves the cursor, and its push toggles the step. TR's push auditions the step. BL's push toggles a
    tie, BR's push an accent.
  - Hold TL's push for LOCK. The knobs then set p-locks on that step instead of the track's values.
  - Drum tracks: the grid shows lanes against steps. TL or BL push toggles a hit, BR push an accent.
- Lists (SOUNDS, USER, PROJECT, MIDI, SETTINGS): TL selects a row. The other corners show what their push does, for
  example LOAD, ERASE and SAVE on USER.
- Name editor: TL moves the cursor, TR changes the character, BL sets the category. BR's push saves. BL's push, or
  any button, cancels.
- Questions ("ERASE U03?"): BR push or B7 means yes. BL push or any other button means no.

### PERFORM (hold B6)

The buttons are Felucca's performance effects, active while held:

- B1-B5, B7 and B8 are the effects of bank A.
- VOL▲ / VOL▼ switches between bank A and bank B.
- B6 or VOL▲+VOL▼ leaves PERFORM.

The four encoders are the macros FILTER (centre = off), CRUSH, THROW and DEPTH.

### LEDs

- Red: the tap group shown.
- Green: the hold group shown.
- B8: green while playing, red when the track is armed, blinking during a count-in.
- KEYBOARD and PERFORM light the playable keys.

## Storage

Felucca's flash store (settings, the autosave, 4 projects, user presets and user sample slots) is kept in 1 MiB of the
MicroMod's QSPI program flash, just under the EEPROM emulation (0x60EC0000-0x60FBFFFF). Felucca's own two-copy commits and
CRCs are used, so no SD card is needed. Uploading a new build of this firmware keeps the stored data, as long as the
program stays under 14.7 MiB. During each 4 KiB erase (a save) the audio is silent for a few tens of milliseconds, as on
the FM-1.

To go back to the original Momentum firmware, use the [Momentum web flasher](https://electrotechnique.cc/flash/?synth=momentum),
which installs the latest Momentum release from your browser. Or flash its release hex (for example `MomentumV2_11.hex`) with
Teensy Loader.

## Building

PlatformIO, the Teensy platform:

```
pio run -e teensymm -t upload            # the release build
pio run -e teensymm_dev -t upload        # adds a serial remote control (tools/dev.py)
pio run -e bench -t upload               # prints the render's cost
```

- Felucca's sources are in `src/felucca/`. Every change made to them is marked `FELUCCA_MOMENTUM`.
- The whole core builds as one translation unit, `src/felucca_core.c`.
- `src/port/` holds the glue between Felucca and Momentum's hardware.
- `src/ui/` holds the Momentum UI.
- `src/main.cpp` holds the hardware code: display, controls, MIDI, audio and flash.
- The audio path runs from ITCM. `tools/gen_itcm.py` lists its functions in `momentum_felucca.ld`. Run it again after
  changing the sources.

### Host tests

`test/host/build.sh` builds the following with gcc (MSYS2 / MinGW, Linux or macOS):

- `render_test`: renders audio to a WAV file.
- `ui_shot`: drives the UI and writes screenshots. `test/host/sheet.py` makes a contact sheet of them.

### Dev build

With a `teensymm_dev` build on the synth, `tools/dev.py` presses buttons, turns encoders and saves screenshots:

```
python tools/dev.py COM7 h1 t7 e0:4 p3 w500 shot:screen.png cpu nor reboot
```

## Licence

GPL-3.0-only, as Felucca: see [LICENSE](LICENSE).

- Felucca: Leo Kuroshita (@kurogedelic), Hügelton Instruments. The parts it bundles keep their own licences, listed in
  [LICENSING-Felucca.md](LICENSING-Felucca.md) and [CREDITS-Felucca.md](CREDITS-Felucca.md), with their texts in
  [LICENSES/](LICENSES/).
- Felucca files changed for this port, each marked `FELUCCA_MOMENTUM`:
  - `src/felucca/src/ui_draw.c`: corner capture, the action columns.
  - `src/felucca/src/ui_input.c`: the step lock from the UI.
  - `src/felucca/src/engines.c` and `gfx.c`: buffers moved out of `.pool`.
- `src/EncoderTool/`: Lutz Niggl's EncoderTool, MIT.
- `src/ui/ui_gfx.c`: after Momentum's DisplayStyle.
- The port (`src/port/`, `src/ui/`, `src/main.cpp`, `tools/gen_itcm.py`, `tools/dev.py`): Electrotechnique, GPL-3.0-only.
