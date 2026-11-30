# EVENT HORIZON

![Event Horizon screenshot](docs/screenshot.png)

A drifting memory station for dark ambient: a long-memory delay / reverb / granular effect in which
nothing ever loops the same way twice. VST3, CLAP and standalone, for Windows 11.

Inspired by the *behaviour* of SOMA Laboratory's COSMOS (see `RESEARCH.md`); the design, name and
look are its own.

## How it works

Your sound goes into a memory of several delay lines whose lengths are all **different prime numbers**
of samples. They never line up again, so the echoes slowly drift apart and recombine. Their read heads
and stereo positions are moved by slow, asynchronous LFOs, whose rates are themselves pushed around by
a chaotic signal (a slowed-down Lorenz attractor).

## The 12 algorithms (click a dot around the black hole, or scroll over it)

Bigger dot = longer memory.

| Family | Sizes | What it is |
|---|---|---|
| **BINARY** | ~2.5 s / 9.5 s / 22 s | two prime-length delay lines drifting against each other |
| **QUAD** | ~2.5 s / 8.5 s / 11.5 s | four lines, with a richer exchange between them |
| **VOID** | Huge / Vast / Infinite | a reverb several kilometres wide, with distant walls you hear as separate echoes |
| **DUST** | Small / Medium / Nebula | asynchronous granular stereo delay; Nebula adds a third, central grain cloud |

Switching algorithm keeps the memory: it is poured into the new algorithm and processed in a new way.
The short soft gap you hear when switching is deliberate.

## Controls

- **FEEDBACK**: below 1.0 the memory fades, at 1.0 it lasts forever, above 1.0 it swells into a soft
  tape-like limiter. Just under 1.0 is the sweet spot.
- **BLUR**: cross-feedback between the delay lines (it permanently smears what's recorded). In DUST it
  scatters the grain positions.
- **DRIFT**: moves the lines / grains around the stereo field.
- **DRIVE**: gentle overdrive.
- **SUP | COM**: left = suppressor (new playing pushes the old memory out), right = compressor (quiet
  memories rise, noise and all), centre = off.
- **MIX**, **IN**, **OUT**. The LED by IN is red when the input clips; the LED by OUT is red when the
  output limiter is working.

Footswitches:
- **HPF / LPF**: fixed filters inside the feedback loop, so each repeat gets thinner or darker. Click to step through Off and 3 settings.
- **ERASE**: hold to erase. BINARY/QUAD erase what you're hearing; VOID/DUST erase deep inside the memory.
- **REVERSE**: plays the memory backwards. **HALF**: half speed, an octave down.
- **RECORD**: Off (the memory keeps playing, so you can solo over it) / Group A (left input) / Group B (right input) / All.
- **CLEAR ALL**: wipes the whole memory.

## Building

Requirements: Visual Studio 2022 Build Tools (C++), CMake 3.22+, Git.

```
git submodule update --init --recursive
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target EventHorizon_VST3 EventHorizon_CLAP EventHorizon_Standalone
```

Then run `install.ps1` from an administrator PowerShell.

Tests: `EventHorizonRender` runs every preset plus a stress run through all algorithms and footswitches,
writes WAVs and UI snapshots; `EventHorizonHostTest <path to .vst3>` loads the built plugin like a DAW.

## License

Event Horizon is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License, version 3 (see [LICENSE](LICENSE)). It comes with no warranty.

Copyright (C) 2026 Cthimothy. It uses JUCE (AGPL v3) and clap-juce-extensions (MIT).
