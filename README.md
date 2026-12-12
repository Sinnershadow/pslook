# PSLook

**A minimal PS5 wallpaper-engine project. No web panel.**

The first runtime target is intentionally small:

- Load exactly one video: `/data/wallpaper/1.mp4`
- Keep media discovery independent from the renderer.
- Keep the Home-background backend behind a narrow interface.
- Do not claim that a normal ELF can draw behind Home icons without a supported Home-rendering integration.

## Current status

| Component | Status |
|---|---|
| Fixed wallpaper path contract | Implemented in portable C++ core |
| File availability check | Implemented |
| Engine/backend interface | Defined |
| Actual PS5 video decoder/player | Not implemented |
| Native Home background backend (behind icons) | Not implemented / requires a supported system integration |
| PS5 ELF artifact | Not built |
| Firmware 4.03–13.60 | Target range only; not verified |

The repository currently contains a small, host-testable engine core. It is not yet a working PS5 wallpaper payload. In particular, the core does not pretend that checking for an MP4 file is the same as decoding it or displaying it behind Home icons.

## Repository layout

- `engine/pslook/` — PSLook-owned C++ engine core and tests.
- `engine/LiveShell/` — preserved upstream GPL-3.0 reference source; not the active PSLook implementation.
- `docs/` — engine architecture and compatibility notes.

## Default media

Place the selected video at:

```text
/data/wallpaper/1.mp4
```

The core checks this exact path. No web UI, playlist manager, remote control, or extra configuration is required for the initial target.

## Build and test the portable core

```bash
cmake -S engine/pslook -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

This validates the portable C++ core on the build host. It does **not** produce a PS5 ELF.

## Native Home integration

The desired result is a video rendered **behind the Home icons**, not a fullscreen player or floating overlay. That requires a compatible, supported Home-background rendering interface and a PS5-specific media backend. Those pieces are not present in this commit, so no fake ELF or unsupported compatibility claim is published.

## Firmware target

Requested investigation range: **PS5 4.03–13.60**. Each version remains unverified until the actual PS5 backend builds and the Home wallpaper feature is tested on that exact firmware. See [the compatibility matrix](docs/FIRMWARE_COMPATIBILITY.md).

## Upstream reference and licensing

The preserved [LiveShell source](engine/LiveShell) is GPL-3.0 and remains separately attributed. Its original build expects OnionHEN internal components; it is retained as research/reference material, not represented as a standalone PSLook engine. See [its upstream README](engine/LiveShell/UPSTREAM_README.md) and [license](engine/LiveShell/LICENSE).
