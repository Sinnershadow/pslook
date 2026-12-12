# PSLook — standalone PS5 Home video wallpaper

PSLook is a native Home-background payload. It is not a fullscreen player, browser panel, or foreground overlay.

## Independence

- No OnionHEN installation, daemon, toolbox, or runtime library is required.
- The payload contains its own ShellUI injector, process helpers, and x64 detour backend.
- It uses the public PS5 Payload SDK as its toolchain and expects an already jailbroken PS5 payload environment/ELF loader to launch it. It does not contain a jailbreak exploit.
- No kernel patch is written to persistent storage. The media folder is exposed to ShellUI through temporary read-only nullfs mounts under the ShellUI sandboxes' `/system_tmp` paths. PSLook does not remount or modify `/system_ex`.

## Current target

- Primary target: PS5 firmware **10.01**.
- Other firmware versions are not claimed as supported until separately built and tested.
- Video input: `/data/wallpaper/1.mp4`.
- Sony's ShellUI video backend is used to put the video behind Home icons.
- Tested format target: MP4, H.264, up to 1920×1080 at 60 fps. 4K is not supported by this Home video path.

## Build

Install the PS5 Payload SDK v0.50 and run:

```sh
make -C engine/pslook/ps5 PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk clean all
```

The build produces one launchable file: `pslook.elf`. The ShellUI renderer is compiled as an internal build component and embedded into that payload; it is not a second file users need to launch or copy.

GitHub Actions builds the embedded renderer and the final payload, checks their ELF architecture, and publishes only `pslook.elf`.

## Use

1. Create `/data/wallpaper/` on the console.
2. Put the video at `/data/wallpaper/1.mp4`.
3. Launch the single `pslook.elf` payload with a PS5 ELF loader after the console's jailbreak environment is already active.
4. PSLook finds `SceShellUI`, mounts the media directory read-only into its sandbox view, and injects its own background module. It retries when ShellUI restarts.
5. To stop PSLook, create `/system_tmp/pslook/stop`. The payload unmounts its temporary media mounts on exit.

## Important status

A successful CI build proves only that the ELFs compile and have the expected architecture. It does **not** prove successful injection or video presentation on physical hardware. The 10.01 target must still be tested on a console before this can be called a verified release.

## Credits and licensing

The ShellUI video-rendering logic is derived from LiveShell (GPL-3.0). The bundled process-injection components are derived from etaHEN's libNineS (GPL-3.0). HDE64 is included under its BSD-style license. See `THIRD_PARTY_NOTICES.md`.
