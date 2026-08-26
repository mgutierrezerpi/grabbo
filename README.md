# Music Track DNA Analyzer

A native C++23 command-line MVP that resolves a song through Deezer, downloads only its short preview, decodes it with FFmpeg, calculates reproducible signal-level audio descriptors, and emits cached JSON.

## Requirements

- CMake 3.20+
- C++23 compiler
- libcurl development package
- SQLite 3 development package
- `json-c` development package
- `ffmpeg` on `PATH`
- Network access during the first CMake configure, to fetch the pinned `sqlite-vec` C/C++ amalgamation used by the taste index

On macOS with Homebrew:

```sh
brew install cmake llvm curl ffmpeg json-c sqlite pkg-config
```

`sqlite-vec` is not currently a Homebrew formula. CMake downloads the official pinned v0.1.9 amalgamation and compiles it into MusicDNA, so no separate system-level installation is needed.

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

## Spotify taste profile

The importer uses a one-time browser approval, then keeps a local refresh-token session. Client credentials alone cannot access personal listening data.

1. In the [Spotify Developer Dashboard](https://developer.spotify.com/dashboard), add this exact Redirect URI to the `grabbo` app:

   ```text
   http://127.0.0.1:37841/callback
   ```

2. Start the login through Keibi:

   ```sh
   keibi run grabbo -- bin/dev spotify login
   ```

   MusicDNA starts a loopback-only server on port `37841`, opens Spotify in your browser, receives the callback, and stores its refresh token in private gitignored local state. Approve the one Spotify consent screen.

3. Import the profile. It refreshes its access token automatically:

```sh
bin/dev spotify import
```

This writes a private, gitignored `taste-profile.json`. It preserves the source evidence—up to 50 most recent plays, saved tracks, every owned/followed playlist (including private and collaborative playlists), plus Spotify top tracks and artists for `short_term`, `medium_term`, and `long_term`. Playlist tracks carry the highest taste weight because they are deliberate curation. Spotify does not expose separate calendar-year top-track lists through this API, so the profile records the provider windows and that limitation explicitly. After this update, run `keibi run grabbo -- bin/dev spotify login` once more to grant the new playlist-reading scopes, then re-import.

## Taste index

Build a small local SQLite taste index from the profile. It analyzes representative tracks using the same native Track DNA pipeline and stores acoustic vectors. Weighting prioritizes repeated and recent plays, then short/medium/long-term top tracks, playlist membership, and finally saved-library membership. Explicit “like” feedback adds further personal weight:

```sh
bin/dev taste build --limit 20
bin/dev taste score "Artist - New Song"
keibi run grabbo -- bin/dev spotify sync
bin/dev taste context
```

To seed/rebuild the database from your full `taste-profile.json` in one command (default: 100 tracks), run:

```sh
bin/seed-taste
# or: TASTE_SEED_LIMIT=200 bin/seed-taste
```

`taste.db` is private and gitignored. It uses SQLite plus embedded `sqlite-vec` `vec0` KNN search, alongside a weighted cosine centroid for the overall taste score.

`spotify sync` stores deduplicated recent-play telemetry locally. `taste context` reports the observed listening-hour distribution (UTC); run sync regularly because Spotify returns at most 50 recent plays per request.

## Recommendations

In the interactive console, type `recommend`. MusicDNA asks what you are doing and how you feel, uses the current local hour, then derives its strongest genre affinities and long-term top artists from `taste-profile.json`. It queries Deezer with those styles and artists, excludes existing indexed tracks, then ranks the new candidates against your local taste index. Acoustic similarity is the primary ranking; activity, mood, and time only provide a bounded BPM-based contextual adjustment. The first pass can take a few minutes because candidates need a preview analysis; later requests reuse the local analysis cache.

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
