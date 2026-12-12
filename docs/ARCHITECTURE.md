# PSLook architecture

## Product layers

### 1. PSLook Studio (started)

A lightweight web application for desktop/mobile browsers:

- Local video import and preview
- Media library and metadata
- Playlist organization
- Visual preferences for dimming, vignette and haze
- Firmware/build status visibility
- Future transport adapter for a console-side service

The current Studio is a local-only prototype. It uses browser storage and object URLs; it does not claim network pairing or console control.

### 2. PSLook Engine (not implemented yet)

The PS5-side runtime is responsible for media playback and any integration with the Home shell. This is not equivalent to drawing an overlay window: native wallpaper behavior requires the appropriate system-side integration and must be validated on each supported environment.

## LiveShell research

LiveShell 1.7.0 is the closest public reference project found. Its README describes:

- Video wallpapers on the PS5 Home screen
- A payload plus a ShellUI-side component
- Local/USB media, playlists, per-game videos, audio and visual effects
- A build based on the OnionHEN source tree and PS5 Payload SDK

Its source CMake configuration builds two outputs: a ShellUI component and the main payload. The documented build script copies LiveShell sources into an OnionHEN source tree and invokes the `liveshell` CMake target.

## Critical dependency status

The current public OnionHEN README says the project is closed-source and provides prebuilt releases. This means the old LiveShell instructions that expect a locally available OnionHEN source tree are not a reproducible build recipe against the current public repository.

PSLook must not:
- Pretend a generic ELF can provide native Home-shell wallpaper integration.
- Label firmware versions compatible without a build and test.
- Bundle undocumented exploit or security-bypass steps.

## Planned integration boundary

Keep the Studio independent from the console runtime. Define a documented, versioned local API only after a supported console-side service exists. Until then, the UI must label console actions as unavailable rather than simulate success.

## Firmware matrix

Requested investigation range: 4.03 through 13.60.

A firmware row can move through these states:

1. **Research** — SDK/API and runtime requirements identified.
2. **Buildable** — reproducible CI build completed.
3. **Boot-tested** — payload starts on the exact firmware.
4. **Feature-tested** — wallpaper playback, audio and shell behavior verified.

Only the final state is user-facing "Supported".
