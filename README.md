# PSLook

**Make your PS5 your own.**

PSLook is a customization project built around a clear split:

- **PSLook Studio** — a browser-based control surface for organizing and previewing wallpaper media.
- **PSLook Engine** — the future PS5-side runtime for Home-screen wallpaper playback and device integration.

## Current status

The first commit establishes the Studio foundation and project architecture. The browser Studio currently supports local video preview and a local media library in the browser. It does **not** yet send files to a PS5 or control the console.

Native Home-screen video wallpaper playback is a separate console-side integration task. It depends on firmware-specific system interfaces and the upstream LiveShell/OnionHEN integration. Firmware builds are not advertised as compatible until they are actually built and tested.

## Open PSLook Studio

After GitHub Pages is enabled by the Actions workflow, open:

`https://sinnershadow.github.io/pslook/`

You can also open `studio/index.html` locally in a modern browser.

## Project structure

```
studio/                 PSLook Studio web interface
docs/                   Architecture, compatibility and roadmap
.github/workflows/      CI and GitHub Pages deployment
```

## Upstream research and attribution

The PS5 wallpaper-engine research starts from [LiveShell Engine](https://github.com/ZiZc3/LiveShell) by ZiZc3 (GPL-3.0). LiveShell documents a PS5 payload plus a ShellUI component and credits OnionHEN and the PS5 Payload SDK.

Important build constraint: the current public OnionHEN repository states that its source is closed and that prebuilt releases are distributed instead. Therefore, LiveShell's documented source-tree build instructions cannot be assumed to work with the current public OnionHEN repository. PSLook will not claim a reproducible ELF build until the required, legally available source/dependencies and a verified firmware target are available.

## Firmware policy

Target range requested: **4.03–13.60**.

This is a requested investigation range, not a compatibility claim. Each firmware/SDK target needs a reproducible toolchain and a real test result before it can be marked supported. No exploit, kernel bypass, or security-circumvention code is included in this repository.

## Development

The Studio is plain HTML/CSS/JavaScript and needs no package manager:

1. Open `studio/index.html`.
2. Import an MP4/WebM video using **Add media**.
3. Preview it and organize it in the local browser library.

Browser storage is local to that browser profile. Clearing site data removes its saved library entries.

## License

PSLook's original Studio and documentation are MIT licensed. LiveShell remains a separate GPL-3.0 upstream project; see its repository for its source and license terms. No LiveShell source files are copied into this initial PSLook commit.
