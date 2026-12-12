# PSLook Firmware Compatibility

**Requested target range: PS5 firmware 4.03–13.60.**

This is a target range for investigation, not a claim of compatibility.

| Component | Status |
|---|---|
| Portable PSLook C++ core | Host-testable |
| PS5 media decoder/player | Not implemented |
| Native Home renderer behind icons | Not implemented |
| PSLook PS5 ELF | Not built |
| Firmware 4.03–13.60 | Not verified |

An upstream platform project's firmware claims do not automatically establish compatibility for PSLook. The preserved LiveShell reference has dependencies on OnionHEN internal components and does not currently provide a verified standalone PSLook build path.

A firmware version may only be marked supported after the PS5 payload builds, starts, renders the wallpaper behind Home icons, plays video/audio, and passes stability tests on that exact firmware.

Do not advertise untested firmware versions as supported.
