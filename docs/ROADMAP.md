# PSLook engine roadmap

## Phase 1 — Minimal core
- [x] Remove the web Studio from the active repository.
- [x] Fix the first media path at `/data/wallpaper/1.mp4`.
- [x] Add a portable media-path resolver and file check.
- [x] Define a renderer boundary without pretending a renderer exists.
- [x] Add host-side automated tests.

## Phase 2 — PS5 media backend
- [ ] Identify a documented and compatible PS5 media decoding/playback API.
- [ ] Implement MP4 video playback and audio.
- [ ] Handle missing, unsupported, or damaged media with clear logs.
- [ ] Validate memory, CPU/GPU usage, and playback stability.

## Phase 3 — Native Home background
- [ ] Identify a supported Home-background rendering interface.
- [ ] Implement a PS5 renderer that places video behind Home icons.
- [ ] Verify focus changes, Home navigation, suspend/resume, and game launch behavior.
- [ ] Do not substitute fullscreen playback or a floating overlay.

## Phase 4 — Firmware verification
- [ ] Establish a reproducible PS5 toolchain.
- [ ] Build and test one exact firmware first.
- [ ] Expand toward the requested 4.03–13.60 range only when evidence exists.

## Out of scope for the initial engine
- Web panel or browser dashboard
- Playlists and collections
- Remote upload/control
- Wallpaper effects and per-game profiles
