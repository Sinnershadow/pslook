# PSLook roadmap

## Phase 1 — Studio foundation
- [x] Repository structure and architecture notes
- [x] Local video import and preview
- [x] Local media library
- [x] Playlist data model
- [x] Visual preference controls
- [ ] Responsive polish and accessibility pass
- [ ] Automated browser tests

## Phase 2 — Console integration research
- [ ] Pin the exact LiveShell upstream revision and review its license/attribution requirements
- [ ] Confirm currently available OnionHEN integration interfaces and supported firmware
- [ ] Identify a reproducible, permitted build environment
- [ ] Define a versioned Studio-to-console API
- [ ] Test media transfer and playback on one exact firmware

## Phase 3 — Engine MVP
- [ ] One verified firmware target
- [ ] Home wallpaper playback
- [ ] Pause/resume lifecycle handling
- [ ] Media discovery and safe cleanup
- [ ] Audio behavior and resource limits

## Phase 4 — Good Lock-style customization
- [ ] Wallpaper collections and playlists
- [ ] Per-title assignments where supported
- [ ] Dim, vignette and haze controls
- [ ] Startup/randomization preferences
- [ ] Phone/PC remote library management

## Firmware coverage
Do not create a broad 4.03–13.60 matrix until each SDK/toolchain combination is known. Build artifacts must be tagged with exact firmware/SDK metadata and test status.
