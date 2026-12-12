# PSLook — standalone PS5 Home video wallpaper

PSLook is intended to render a silent, looping video in the native PS5 Home background behind the Home icons. It is not designed as a fullscreen player or foreground overlay.

## Beta status

**Beta / experimental.** The current build is a development candidate. A successful CI build verifies compilation and ELF packaging only; it does not prove that ShellUI injection, video playback, or stable Home rendering works on a physical console.

## Firmware and offset handling

The payload uses the PS5 Payload SDK v0.50 runtime firmware detector and its firmware-specific kernel offset profiles. It checks the running firmware before proceeding and refuses to start if the SDK does not report a matching profile.

The SDK v0.50 profile list covering the requested range is:

- 4.03, 4.50, 4.51
- 5.00, 5.02, 5.10, 5.50
- 6.00, 6.02, 6.50
- 7.00, 7.01, 7.20, 7.40, 7.60, 7.61
- 8.00, 8.20, 8.40, 8.60
- 9.00, 9.05, 9.20, 9.40, 9.60
- 10.00, 10.01, 10.20, 10.40, 10.60
- 11.00, 11.20, 11.40, 11.60
- 12.00, 12.02, 12.20, 12.40, 12.60, 12.70
- 13.00, 13.20, 13.40, 13.42, 13.60

This is **SDK kernel-offset coverage**, not a claim that the PSLook ShellUI hooks and Sony's video classes have been verified on every listed firmware. ShellUI/Mono API differences still require real-console testing on each firmware family. No physical PS5 test has been completed for this Beta candidate.

The process lookup path avoids the old fixed struct-proc process-name offset and uses the public process-list sysctl plus the SDK's firmware-aware process lookup. Credential access uses the SDK accessors instead of local hard-coded ucred member offsets.

## Requirements

- A PS5 already running a compatible homebrew payload environment and ELF loader.
- Video file at **/data/wallpaper/1.mp4**.
- MP4, H.264, up to 1920×1080 at 60 fps is the intended input. 4K is not supported by this Home video path.

## Single-file package

The user-facing package contains exactly one launchable file: **pslook.elf**. The ShellUI renderer is built as an internal ELF component and embedded into the final payload; users do not copy or launch a second ELF.

## Build

Install PS5 Payload SDK v0.50 and run:

```sh
make -C engine/pslook/ps5 PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk clean all
```

GitHub Actions builds the renderer and final payload, verifies the final ELF architecture, and uploads a one-file ZIP artifact.

## Use

1. Create /data/wallpaper/ on the console.
2. Put the video at /data/wallpaper/1.mp4.
3. Launch pslook.elf with the console's ELF loader after the compatible homebrew environment is active.
4. The payload checks the firmware profile, finds SceShellUI, mounts the media directory read-only into its sandbox view, and attempts to inject the native Home renderer.
5. To stop PSLook, create /system_tmp/pslook/stop. The payload asks the renderer to stop and then unmounts its temporary media mounts.

## Beta release checklist

- [ ] CI build passes.
- [ ] ZIP contains only pslook.elf.
- [ ] Smoke test on a physical PS5 at 10.01.
- [ ] Test at least one console from each remaining firmware family.
- [ ] Confirm Home remains responsive, the video is behind icons, looping is seamless, and audio/UI controls are absent.
- [ ] Confirm stop and ShellUI-restart behavior.

Until hardware checks are completed, firmware support must be treated as **offset-profile compatible / unverified**, not confirmed working.

## Credits and licensing

The ShellUI video-rendering logic is derived from LiveShell (GPL-3.0). The bundled process-injection components are derived from etaHEN's libNineS (GPL-3.0). HDE64 is included under its BSD-style license. See THIRD_PARTY_NOTICES.md.
