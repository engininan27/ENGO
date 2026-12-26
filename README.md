# ENGO Melody Generator

VST3 instrument for Windows: 10 genres, 8 moods, 8-bar melodies, editable piano roll, MIDI export.

**Status:** the melody engine and MIDI writer are compiled and tested. The JUCE plugin and
interface have NOT yet been compiled or run; the first Windows build is that test.

## Build, option A: on GitHub (nothing to install)
1. Create a GitHub repository and upload everything here, keeping the `.github` folder.
2. Open Actions > Build Windows VST3 > Run workflow.
3. When it is green, download the ENGO-Melody-Generator-VST3 artifact and unzip it.

## Build, option B: on your PC
Install Visual Studio 2022 (workload "Desktop development with C++"), CMake and Git,
then double-click `build.bat`. JUCE downloads automatically.

## Install in FL Studio
1. Copy the whole `ENGO Melody Generator.vst3` folder to `C:\Program Files\Common Files\VST3\`.
2. In FL Studio: Options > Manage plugins > Find installed plugins.
3. Add "ENGO Melody Generator" from the plugin list to the Channel rack.

## Use
- GENERATE uses the menus. REGENERATE reuses the settings of the melody on screen.
- It loops in sync with FL's transport; PLAY auditions while FL is stopped.
- Drag a note to move it, drag its right edge to resize, Alt for no snap.
  Double-click to add or remove, right-click or Delete to remove, mouse wheel to scroll.
- Drag EXPORT MIDI onto a channel, or click it, save, then in FL's piano roll use
  menu > File > Import MIDI file.
- To drive another instrument live: set a MIDI output port in ENGO's wrapper settings, give the
  target instrument the same input port, and turn off "Preview sound".

## Extending
Add genres and moods in `Source/Engine/Styles.h`. JUCE has its own licence (AGPLv3 or
commercial); check it before selling the plugin.
