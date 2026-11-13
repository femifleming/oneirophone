# Oneirophone

An instrument of difference tones (VST3 · VST2 · AU · stand-alone, macOS universal), after Alex Chechile,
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

## Build

    git submodule update --init
    cmake -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DONEIRO_COPY_AFTER_BUILD=ON
    cmake --build build-release --target Oneirophone_All
    build-release/OneiroTest_artefacts/Release/OneiroTest            # checks (target OneiroTest)
    OneiroTest --wav renders   |   OneiroTest --shot ui.png <preset>
