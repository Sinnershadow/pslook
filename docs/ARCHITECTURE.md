# PSLook engine architecture

## Product scope

PSLook is currently engine-only. There is no browser panel, web dashboard, remote UI, or playlist manager in the active product.

The first media contract is fixed:

```text
/data/wallpaper/1.mp4
```

## Runtime layers

1. **Wallpaper source** — resolves and checks the fixed media path.
2. **Media backend** — future PS5-specific video/audio decoder and playback lifecycle.
3. **Home background backend** — future supported renderer that places video behind Home icons.
4. **Engine lifecycle** — initializes the backends, reports failures, and shuts down cleanly.

The portable C++ core currently implements the first layer and defines the backend boundary. It does not decode video or draw to the PS5 Home screen yet.

## Non-negotiable rendering goal

The target is native Home wallpaper **behind the icons**. A fullscreen video app or a floating overlay is not an equivalent implementation and must not be reported as completion.

A normal ELF loader only starts a payload. It does not, by itself, grant access to undocumented Home rendering internals. The PS5-specific renderer must use a supported, compatible interface. Until such an interface is established, the renderer remains explicitly unimplemented.

## Upstream LiveShell reference

`engine/LiveShell/` preserves the GPL-3.0 upstream source for research. Its CMake project builds both a ShellUI component and a payload and links against OnionHEN internal components. It is not the active PSLook core and is not currently a reproducible standalone build.

Do not silently copy upstream implementation into the PSLook core or describe it as independent. Preserve its license and attribution for any future reuse.

## Firmware policy

Requested target range: 4.03–13.60. This is a research target, not a support statement.

A firmware version is supported only after:
- a reproducible PS5 build for that version,
- successful payload startup,
- actual behind-icons rendering,
- video and audio tests,
- lifecycle and stability tests on that exact firmware.
