# PSLook — PS5 engine

PSLook is an engine-only project. There is no web panel, Studio, remote UI, or playlist manager.

## Current deliverables
- Portable C++ core with host-side tests.
- A PS5-targeted ELF **probe** built with the public PS5 Payload SDK.
- Fixed media contract: `/data/wallpaper/1.mp4`.

The PS5 probe checks whether the configured MP4 exists and has an MP4 `ftyp` signature, then reports the result through a console notification. It is a real PS5-targeted diagnostic payload, **not a video player**.

## Feature status

| Feature | Status |
|---|---|
| Host core and tests | Implemented |
| PS5 ELF probe | Built by GitHub Actions |
| Check `/data/wallpaper/1.mp4` | Implemented in probe |
| Decode and play video/audio | Not implemented |
| Render behind PS5 Home icons | Not implemented |
| Standalone native Home integration | No supported interface established |
| Firmware 4.03–13.60 | Target range only; not verified |

A generic ELF loader starts a payload; it does not provide a Home background rendering layer. PSLook will only claim the behind-icons feature after a supported renderer exists and is tested on hardware. A fullscreen player or foreground overlay is not an acceptable substitute.

## PS5 build
Open **Actions → PSLook PS5 Build**. The workflow downloads the pinned PS5 Payload SDK v0.50 release, verifies its SHA-256, builds `pslook_probe.elf`, checks that the output is an x86-64 ELF, and uploads it as an artifact.

The SDK is work-in-progress and does not provide full homebrew application support. A successful ELF build does not prove native Home rendering or video playback.

## Host tests
```bash
cmake -S engine/pslook -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Source layout
- `engine/pslook/` — portable core, PS5 probe, and tests.
- `.github/workflows/` — reproducible CI builds.

No exploit, kernel patch, Shell injection, or security-bypass implementation is included.
