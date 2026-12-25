# ZL Warm

A WCLAP port of [ZL Warm](https://github.com/ZL-Audio/ZLWarm) by zsliu98 (GPL-3.0-or-later, release 0.2.1). It is not an official
build.

Build: `scripts/build-port.sh ../zl-warm` in `circuit-forge`, after `git submodule update --init modules/friz`.

## What works

`check-port.sh` passes. Tried by script in the kit's test page, in Chromium, WebKit and Firefox:

- the six dials: their ring turns them, a double click on it resets, a double click in the middle takes a typed value; the wheel
- the wet slider, both switches, the oversampling menu
- the meters; a click on one resets it
- the colours (double click on the logo) and the size, also after reopening
- loading a state with the editor open, automation by the host
- editing, resetting meters, loading a state and reopening while the host runs no audio

The editor was compared with pictures of the unchanged 0.2.1, drawn natively with its own JUCE 7.0.10, and with the README's. All
parts are there, in the same places. The text differs, see below.

The sound of the unchanged original with its JUCE and of these sources with the kit's JUCE is identical to the bit: warm and curve,
every oversampling with and without band split, bypass, automation, mono and stereo.

## What doesn't

- The original keeps colours and size in a file for all its instances, not in the state. Here they are kept as long as the plugin is
  loaded, and beyond that only if the host gives the plugin a folder.
- The font is Open Sans SemiBold. The original's is MiSans Latin Medium, whose agreement is revocable and not a free licence. The labels are
  about as wide, the letters slightly smaller, at the same height; nothing is cut off.
- Changing the oversampling changes the latency: a host may restart the plugin, which can interrupt the sound for a moment.
- Once the editor has been open, the meters go on measuring while it is closed. The original's stop then.
- As in the original, automating the oversampling prepares filters and buffers on the audio thread, which allocates memory.

Not tested: the page in a native host, long sessions, touch.

## What was changed

- `PluginProcessor.cpp`: no editor with `ZLWARM_HEADLESS`. `module.wasm` plays and has no editor, `ui.wasm` holds a second processor
  that is only edited and shown. `prepareToPlay()` reports the latency: with a state loaded before the first one, as CLAP hosts do,
  it stayed 0 until the oversampling was chosen again.
- `PluginEditor.cpp`: with `ZLWARM_OPEN_SANS`, the editor takes Open Sans in place of MiSans.
- `compact_combobox_look_and_feel.hpp`: the menu opens below its box, as it did with JUCE 7. JUCE 8 lays it over the box.
- `state_definitions.h`: without an include that it doesn't use.

## Licences

- Open Sans SemiBold is Apache-2.0, from the font's own name table. It is the same file as in ZL Inflator.
- MiSans stays in `assets/font/` as the original has it. The WCLAP build doesn't read it.
- The two icons are "shut-down-line" and "split-cells-horizontal" of Remix Icon (Apache-2.0, as in its 4.0.0).
- The cup in the logo is "mug-hot" of Font Awesome Free 6 (CC BY 4.0). The README credits both.
- The rest of the logos comes from the author, in the licensed repository. The README names no exception for them; those of the author's
  newer plugins do.
- The animations are [Friz](https://github.com/bgporter/animator) by Brett g Porter (MIT).
