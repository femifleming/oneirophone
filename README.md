# Oneirophone

An instrument of difference tones (VST3 · AU · LV2 · stand-alone; macOS universal, Windows, Linux), after Alex Chechile,
*Practical Applications of Difference Tones in Electronic Music Composition and Synthesis* (Stanford, 2020, CC BY-NC 3.0).

Two sine tones play in the room; the ear makes the rest. Oneirophone solves the acoustic primaries for the ear tones you ask for
(the Ear Tone Toolbox equations: DiffTone, f1·ratio, f1/f2·half, three-tone, DP spectrum, plus the Sensations of Tone VII scale),
predicts what the ear will make (power-series model, salience from the dissertation's listening study), and adds the techniques of
the pieces: pulsation threshold, masking noise, beating clusters, drift, tremor, cavern reverb, blur delay, and a compressed night
of sleep (hypnogram + EEG bands) that moves the sound.

Look: a dark, mirror-symmetric page in the style of the dissertation's own tables and figures. Parameters are numbered tables
(the right-hand ones mirrored), heat-shaded like Tables 3.5-3.8; the centre axis carries live figures (every distortion product
in the colours of Fig. 2.1, the ear tones against the 0.229 detection threshold, the night); a keyboard runs along the foot and
plays from the mouse or the computer keys A-K, so the stand-alone app needs no controller. Earlier visual studies (Ronin plates,
openFrameworks sketches, academic mockups) are kept in `art/` and `mockups/`.

Manual: `docs/manual/Oneirophone Manual.pdf` (`python3 docs/manual/make.py`).

Request log: [REQUESTS.md](REQUESTS.md).

## Formats

| | macOS (Apple silicon + Intel) | Windows | Linux |
|---|---|---|---|
| Stand-alone app | yes | yes | yes |
| VST3 | yes | yes | yes |
| AU | yes | | |
| LV2 | | | yes |

No VST2. Every push is built and tested on all three systems (GitHub Actions); the packages are attached to each run.

## Install (from a build or a CI package)

- **macOS:** `Oneirophone.vst3` → `~/Library/Audio/Plug-Ins/VST3/`, `Oneirophone.component` → `~/Library/Audio/Plug-Ins/Components/`, `Oneirophone.app` → `/Applications` (or `~/Applications`).
- **Windows:** `Oneirophone.vst3` → `C:\Program Files\Common Files\VST3\`; `Oneirophone.exe` runs from anywhere.
- **Linux:** `Oneirophone.vst3` → `~/.vst3/`, `Oneirophone.lv2` → `~/.lv2/`; `Oneirophone` (the stand-alone) runs from anywhere (ALSA or JACK).

## Build

    git clone --recursive https://github.com/femifleming/oneirophone
    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target Oneirophone_All OneiroTest
    build/OneiroTest_artefacts/Release/OneiroTest            # engine + preset checks
    OneiroTest --wav renders   |   OneiroTest --shot ui.png <preset>

- macOS builds universal (arm64 + x86_64, macOS 11+). Add `-DONEIRO_COPY_AFTER_BUILD=ON` to install into the plug-in folders.
- Windows: `cmake -B build -A x64` then `cmake --build build --config Release --target Oneirophone_All OneiroTest` (Visual Studio 2022).
- Linux needs the usual JUCE packages: `ninja-build libasound2-dev libjack-jackd2-dev libfreetype6-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libxi-dev libgl1-mesa-dev`.

## Licence

AGPL-3.0 (see LICENSE), like the maker's other plug-ins; built on [JUCE](https://juce.com) (AGPLv3). The Ronin submodule (renders the art/ plates) is Hundred Rabbits' Ronin, used as a git submodule (its code is MIT).
The model follows Alex Chechile's dissertation (CC BY-NC 3.0), which is not included here; the code, names and interface are this project's own.
