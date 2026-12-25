# The Scalpel

It was called uFEQ until December 2026. Its files, its presets folder and this repository keep that name, so older sessions find it.

32-band parametric EQ with stereo, mid and side, bell, shelf, notch, high pass and low pass bands. An Umberfield plugin, built as a VST3 and a standalone app with JUCE 8.

## Baxandall section
Three wide tone knobs after the 32 bands: **Bass**, **Middle** and **Treble**, up to 12 dB each way, with a switch. The bass and treble
follow Peter Baxandall's feedback tone control: gentle slopes, and boost and cut that mirror each other. The section is off until
it is used, so older sessions sound the same.

## Presets
The factory presets are starting points by instrument, and the line at the top says why each one does what it does. **A**, **B**, **C** and
**D** compare four gentle master EQs at matched loudness; pressing the lit button again brings back the settings from before.
The bar at the top of the window lists the factory presets and **Your presets**. **<** and **>** step through them. **Save** asks for
a name and stores all the current settings in `Documents / Umberfield Presets / uFEQ` (a small `.ufxpreset` file, safe to copy to another
computer); **Delete** moves one of your presets to the trash, and **Open the presets folder** shows them. The same presets appear in
The Scalpel built into The Workshop.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The VST3 and the standalone app end up in `build/uFEQ_artefacts/Release`. On every push, GitHub Actions builds Windows,
macOS and Linux, runs the DSP test and makes the Windows installer (`TheScalpel-Setup.exe`, under the run's artifacts).
The installer always installs the VST3, optionally the standalone app, and can put a shortcut on the desktop.

## Installing (Windows, Mac and Linux)

Every push builds all three on GitHub. Open the run under **Actions** and download from its artifacts:

- **TheScalpel-Windows** (from *Build*): run `TheScalpel-Setup.exe`. The VST3 goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`, the app to
  `C:\Program Files\Umberfield Audio`, with a Desktop shortcut if you want one.
  A copy from before the Umberfield Audio folder is removed. The bare VST3 is in the download too.
- **TheScalpel-Mac** (from *Build Mac*): open `TheScalpel-Mac.pkg`, for Intel and Apple Silicon, macOS 11 or later. It installs the VST3, the Audio
  Unit (Logic, GarageBand), and the app in *Applications / Umberfield Audio* with a Desktop shortcut if you want one. It is not signed with an Apple developer account, so the first time macOS
  blocks it: open *System Settings > Privacy & Security* and click *Open Anyway*.
- **TheScalpel-Linux** (from *Build*): unpack `TheScalpel-Linux.tar.gz` and run `./install.sh`. The VST3 goes to `~/.vst3/Umberfield Audio`, the app to
  the applications menu, with a Desktop shortcut if you want one.
  `./install.sh --uninstall` removes it. Built on Ubuntu 24.04 (needs glibc 2.39 or later).
