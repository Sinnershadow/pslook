# PSLook — PS5 wallpaper engine

PSLook is being built as a native Home-background engine, not a fullscreen video player or foreground overlay.

## Engine core implemented
- Wallpaper library: add/remove/select entries, previous/next navigation, repeat modes (off/one/all), and shuffle setting.
- Playback controller: explicit empty/ready/playing/paused/stopped/error states; load, play, pause, stop, and restart operations.
- Backend contract: the controller talks to a decoder/renderer interface, so platform-specific media and Home integration remain separate from the portable engine.
- Portable C++17 core with host-side tests.
- PS5 ELF probe checks `/data/wallpaper/1.mp4` and reports diagnostics.

## What is not falsely claimed
The library and playback state machine are implemented, but no PS5 video decoder or native Home background renderer is connected yet. `PlaybackBackend` is an interface, not a pretend implementation. A generic ELF loader does not grant access to the Home compositor. The required platform integration must submit decoded frames to the Home background layer behind icons; fullscreen windows and foreground overlays are not substitutes.

## Media layout
- `/data/wallpaper/` — intended wallpaper media directory.
- `/data/wallpaper/1.mp4` — initial default media path retained for compatibility.
- The library supports multiple entries in memory; on-device scanning and persistent settings are future platform tasks.

## Build and test portable engine

```bash
cmake -S engine/pslook -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## PS5 build
Open **Actions → PSLook PS5 Build**. The workflow builds a PS5-targeted diagnostic ELF with the pinned public PS5 Payload SDK and verifies its ELF architecture. The probe is not the wallpaper renderer and does not play video.

A successful CI build is not proof of hardware execution or Home rendering. Firmware 4.03–13.60 remains an unverified target range.

No exploit chain, kernel patch, Shell injection, or security-bypass implementation is included.
