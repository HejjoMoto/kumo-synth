# Building Kumo Synth

The plugin is a JUCE 8 / CMake project. CMake downloads JUCE 8.0.10 automatically on first
configure, so you only need the tools below.

## Windows (for FL Studio)

### Option A: one click
1. Install, with default options:
   - **Visual Studio 2022 Community** (free). In the installer tick **Desktop development with C++**.
   - **CMake** (https://cmake.org/download/, tick "Add CMake to the PATH").
   - **Git** (https://git-scm.com/download/win).
2. Unzip the `KumoSynth` source folder somewhere without special permissions, e.g. `C:\dev\KumoSynth`.
3. Double-click **`build-windows.bat`**. The first build takes 5 to 15 minutes.
   It builds the plugin, runs the tests (they must say `ALL TESTS PASSED`) and copies
   `Kumo Synth.vst3` to `C:\Program Files\Common Files\VST3` (Windows asks for admin permission).

### Option B: by hand
Open "x64 Native Tools Command Prompt for VS 2022" in the source folder:
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```
The plugin is `build\KumoSynth_artefacts\Release\VST3\Kumo Synth.vst3` (a folder). Copy the whole
`Kumo Synth.vst3` folder to `C:\Program Files\Common Files\VST3\`.

A standalone app is built too: `build\KumoSynth_artefacts\Release\Standalone\Kumo Synth.exe`.
It is handy to try the sound without FL (set your audio device in its Options).

### Option C: let GitHub build it
Push the folder to a GitHub repository (private is fine). The included workflow
`.github/workflows/build.yml` builds on Windows with Visual Studio, runs every test plus
pluginval, and attaches `KumoSynth-Windows-VST3` to the run under **Actions -> Artifacts**.

## Loading it in FL Studio
1. **Options -> Manage plugins -> Find installed plugins** (make sure
   `C:\Program Files\Common Files\VST3` is in the search paths; it is by default).
2. Tick the star next to **Kumo Synth** to add it to your favourites.
3. **Channel Rack -> + -> Kumo Synth**.
4. Presets: use FL's preset arrows at the top of the plugin window, or the drop-down inside the plugin.

## Running the tests yourself
After building (any OS):
```
build/tests/ChordEngineTests_artefacts/Release/ChordEngineTests
build/tests/HostRenderTest_artefacts/Release/HostRenderTest "build/KumoSynth_artefacts/Release/VST3/Kumo Synth.vst3" renders
build/tests/InProcessTest_artefacts/Release/InProcessTest renders
```
- **ChordEngineTests**: every chord, inversion, voicing and progression step is the right notes;
  every note-on gets its note-off (also with strum, overlapping chords and settings changed mid-chord).
- **HostRenderTest**: loads the built VST3 like a DAW, renders every preset, all 20 chord types and
  the Royal Road progression to WAV files in `renders/`, and checks: not silent, never clips,
  no NaN, notes fully die away after release, works at 44.1/48/88.2/96 kHz with block sizes 1 to
  4096, and save/restore of the state.
- **InProcessTest**: presses every chord and progression button in the real editor and checks
  that each one plays and releases, that closing the window mid-chord doesn't leave a stuck note,
  and saves a screenshot `renders/editor.png`.

For a full host-compatibility check, run Tracktion's free **pluginval** at strictness 10:
`pluginval --strictness-level 10 --validate "path\to\Kumo Synth.vst3"`.

## macOS / Linux
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```
Linux needs the usual JUCE packages: `libasound2-dev libx11-dev libxrandr-dev libxinerama-dev
libxcursor-dev libfreetype-dev libfontconfig1-dev libgl1-mesa-dev`. Tests that open the editor
need a display (`xvfb-run` works).

## Changing the name
The plugin name, company and IDs are at the top of `CMakeLists.txt` (`PRODUCT_NAME`,
`COMPANY_NAME`, `PLUGIN_MANUFACTURER_CODE`, `PLUGIN_CODE`). If you change `PLUGIN_CODE` or the
manufacturer code, FL treats it as a different plugin, so projects saved with the old one won't
find it.
