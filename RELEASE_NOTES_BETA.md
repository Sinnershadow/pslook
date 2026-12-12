# PSLook Beta

PSLook is an experimental native PS5 Home video-wallpaper payload.

## Package

- One user-facing file: pslook.elf
- Video path: /data/wallpaper/1.mp4
- Intended output: silent looping video in the native Home background behind the icons.
- The package is not a fullscreen player or foreground overlay.

## Firmware offset profiles

This build uses PS5 Payload SDK v0.50's runtime firmware detector and offset profiles. The code checks the firmware before continuing. Offset-profile coverage includes 4.03, 4.50, 4.51; the listed 5.xx through 13.60 point releases in the README.

**Offset-profile coverage is not equivalent to confirmed PSLook compatibility.** ShellUI hooks, Mono methods, Sony's video classes, injection, and Home stability have not been verified on every firmware. Hardware testing is still required.

## Important

- Beta software; use only on a console you own or are authorized to test.
- A successful CI build verifies compilation and package structure only.
- Use MP4/H.264 up to 1920×1080 at 60 fps as the intended media format.
- This release contains no claim of physical-console validation unless a later release explicitly lists tested firmware and test results.

See README.md and THIRD_PARTY_NOTICES.md for setup, limitations, credits, and licenses.
