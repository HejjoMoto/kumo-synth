# Kumo Synth

A VST3 instrument for FL Studio (and any VST3 host) made for bright, cute
"kawaii future bass" and lo-fi sounds: detuned saw/square plucks, FM bell keys,
soft pads, and one-click chords and progressions.

It is an original instrument inspired by the genre. It does not contain any other
artist's presets, samples, names or branding.

## What's inside

**Sound**
- **OSC**: 1 to 7 voice unison saw/square blend with detune and stereo spread, plus a sub sine.
- **FM BELL**: a 2-operator FM bell/electric-piano tone with its own brightness decay.
- **FILTER**: resonant low-pass with its own ADSR envelope (the "pluck" sound comes from here).
- **AMP**: ADSR and velocity sensitivity.
- **FX**: chorus, tempo-synced ping-pong delay (follows FL's tempo), reverb, master volume, and a
  soft safety limiter so the output never goes over 0 dBFS.
- **8 presets** (in FL's preset arrows / plugin menu, and the drop-down at top right):
  Init, Sugar Pluck, Bell Keys, Cloud Pad, Square Lead, Glass Chords, Toy Box, Future Saw Stack.
  Presets only change the sound, never your chord settings.

**Chords**
- **Chord buttons** (20): Major, Minor, Maj7, Min7, 7, Maj9, Min9, 9, Add9, Sus2, Sus4, 7sus4,
  Min11, 6/9, Maj7#11, 7#9, 7b9, m7b5, Dim7, Aug.
  Click one to hear it (on the Key/Root note) and to make it the chord for Chord mode.
- **Chord Mode**
  - *Off*: normal single notes.
  - *Chord*: every key you play becomes the selected chord on that note. Draw single notes in
    the FL piano roll and you get full chords.
  - *Progression*: the white keys **C D E F G** play the steps of the chosen progression in the
    chosen key, in whatever octave you press them. Black keys and unused white keys play single notes.
- **Progressions** (each step also has a click-to-play button):
  - Royal Road: IVmaj7 - V7 - iii7 - vi7 (the classic J-pop/anime progression)
  - Royal Road, lush: the same with 9ths
  - Two of Us: IVmaj7 - III7 - vi7 - v7 - I7
  - Sweet Pop: Imaj9 - V7sus4 - vi9 - IVmaj9
  - Komuro: vi7 - IVmaj7 - V7sus4 - Iadd9
  - Jazzy: ii9 - V7b9 - Imaj9 - VI7#9
  - Dreamy: Imaj7 - IVmaj7#11 (repeat)
- **Voicing** (Close, Drop 2, Wide), **Inversion** (0 to 3), **Octave** (-2 to +2) and **Strum**
  (0 to 150 ms, notes roll upward like a harp/guitar).

Good to know: clicking the on-screen chord buttons plays sound, but FL Studio does not record those
clicks. To put chords in a song, use Chord or Progression mode and draw or play single notes.
FL's piano roll names middle C "C5", and so does the plugin's keyboard.

## Building

See [BUILD.md](BUILD.md). Short version on Windows: install Visual Studio 2022 (with
"Desktop development with C++"), CMake and Git, then double-click `build-windows.bat`.

## Licence note

The plugin is built on JUCE 8. JUCE is free to use under the AGPLv3, or under JUCE's own
licences (including a free "Starter" licence for small revenue). If you only use the plugin
yourself, nothing to do. If you plan to sell or share it, check https://juce.com/get-juce/
for which licence fits. The VST3 SDK that JUCE bundles is under Steinberg's VST3 licence or GPLv3
(see its LICENSE.txt inside JUCE).
