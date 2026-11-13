# Oneirophone

An instrument of difference tones (VST3 · VST2 · AU · stand-alone, macOS universal), after Alex Chechile,
*Practical Applications of Difference Tones in Electronic Music Composition and Synthesis* (Stanford, 2020, CC BY-NC 3.0).

Two sine tones play in the room; the ear makes the rest. Oneirophone solves the acoustic primaries for the ear tones you ask for
(the Ear Tone Toolbox equations: DiffTone, f1·ratio, f1/f2·half, three-tone, DP spectrum, plus the Sensations of Tone VII scale),
predicts what the ear will make (power-series model, salience from the dissertation's listening study), and adds the techniques of
the pieces: pulsation threshold, masking noise, beating clusters, drift, tremor, cavern reverb, blur delay, and a compressed night
of sleep (hypnogram + EEG bands) that moves the sound.

Look: static plates drawn with [Ronin](https://github.com/hundredrabbits/Ronin) (`art/*.lisp`, rendered by `art/make_art.py`
through Ronin's own interpreter in headless Chrome); the living ear in plate ii is a field of contour lines after Zach Lieberman's line studies.

Manual: `docs/manual/Oneirophone Manual.pdf` (`python3 docs/manual/make.py`).

## Build

    git submodule update --init
    cmake -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DONEIRO_COPY_AFTER_BUILD=ON
    cmake --build build-release --target Oneirophone_All
    build-release/OneiroTest_artefacts/Release/OneiroTest            # checks (target OneiroTest)
    OneiroTest --wav renders   |   OneiroTest --shot ui.png <preset>
