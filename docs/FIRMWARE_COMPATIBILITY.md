# PSLook Firmware Compatibility

**Target coverage: PS5 firmware 4.03–13.60.**

This document distinguishes the upstream platform's firmware claims from PSLook's own compatibility status.

## Current evidence

| Component | Firmware range | Status |
|---|---:|---|
| OnionHEN v1.0.0-beta6 | 4.03–13.60 | Declared by its release notes |
| Imported LiveShell source in PSLook | 4.03–13.60 | Not independently verified |
| PSLook native ELF | 4.03–13.60 | Not built / not verified |
| PSLook Studio | Browser-based | Does not depend on PS5 firmware |

OnionHEN's release range is not proof that an independently imported LiveShell payload works across the same range.

## Why PSLook is not marked supported yet

The imported LiveShell C/C++ build definition links against OnionHEN's internal ShellUI, platform, process, detour and loader components. Its upstream build script expects an OnionHEN source tree. The current public OnionHEN repository provides documentation and release assets, but not the source layout required by that script. A newer PS5 Payload SDK by itself does not supply those missing components.

## Verification policy

A PSLook firmware version can only be marked verified after all of the following are independently established:

- The native project builds against documented, compatible interfaces.
- The resulting artifact is checked for the intended target.
- The feature set is tested on hardware running that exact firmware.
- Stability and recovery behavior are recorded.

Until then, **4.03–13.60 is the target range, not a compatibility guarantee**. The project will not label untested versions as supported.
