# Music Track DNA Analyzer

A native C++23 command-line MVP that resolves a song through Deezer, downloads only its short preview, decodes it with FFmpeg, calculates reproducible signal-level audio descriptors, and emits cached JSON.

## Requirements

- CMake 3.20+
- C++23 compiler
- libcurl development package
- `ffmpeg` on `PATH`

Essentia is intentionally not a build requirement in this first runnable cut: `NativeTrackAnalyzer` implements the `TrackAnalyzer` boundary with a deterministic C++ DSP fallback. Replacing it with an Essentia implementation does not affect the application flow or its output schema.

## Build and run

```sh
cmake -S . -B build
cmake --build build
./build/musicdna analyze "Radiohead - Nude"
./build/musicdna analyze-file ./song.mp3
./build/musicdna console
```

`console` keeps a prompt open for repeated song requests. Enter a title or artist, choose one of the returned recordings, then type `exit` (or press Ctrl-D) when finished.

## Architecture

The source tree is capability-first. Each capability owns its own layers rather than being split into one global framework layer:

```text
src/
├── analysis/       domain + infrastructure (Track DNA and native DSP)
├── audio/          domain + infrastructure (PCM contract and FFmpeg decoder)
├── cache/          domain + infrastructure (cache contract and filesystem adapter)
├── tracks/         domain (track identity and resolution contract)
├── samples/        domain + infrastructure (preview contract and adapter alias)
├── catalog/        infrastructure (Deezer catalog adapter)
├── track_analysis/ application (the analyze-track use case)
├── boundary/       console CLI and JSON presentation
└── shared/         cross-capability domain primitives
```

Results are cached in `$XDG_CACHE_HOME/musicdna` (or `~/.cache/musicdna`). Use `--no-cache` to force a fresh analysis. Preview audio is held only in a temporary file and is deleted after decoding.

## Current metric notes

The analyzer emits BPM and confidence, onset/beat measures, key/mode strength, RMS/peak/loudness approximation, dynamic range, spectrum descriptors, dissonance, and 13 MFCC means/variances. `integrated_loudness_lufs` is a reproducible RMS-derived approximation; a future Essentia backend can provide standards-compliant EBU R128 loudness under a bumped schema version.
