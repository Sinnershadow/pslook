# PSLook

**A PS5 live-wallpaper engine and customization studio.**

PSLook uses two separate parts:

- **PS5 Engine:** native C/C++ homebrew payload based on the GPL-3.0 LiveShell Engine.
- **PSLook Studio:** browser-based companion UI for organizing and previewing media. Studio is not the ELF and does not replace the console engine.

## Engine source

The upstream LiveShell source is preserved under [engine/LiveShell](engine/LiveShell):

- C/C++ payload: `liveshell_daemon.cpp`, `liveshell_web.cpp`, `liveshell_tile.cpp`, `liveshell_apng.cpp`
- ShellUI component: `liveshell_shellui.cpp`
- Internal UI assets used by the engine: `liveshell_page.html`, `liveshell_remote.html`
- Build definition, helper scripts, icon and upstream license/readme.

The HTML files are embedded/served by the native C/C++ application; they are not the executable. The expected output is `liveshell.elf`.

Upstream project: [ZiZc3/LiveShell](https://github.com/ZiZc3/LiveShell). LiveShell is GPL-3.0; see [engine/LiveShell/LICENSE](engine/LiveShell/LICENSE) and [upstream README](engine/LiveShell/UPSTREAM_README.md). The imported source is kept identifiable as upstream; PSLook-specific changes must be documented separately.

## Building the ELF

The upstream build script is at `engine/LiveShell/tools/build.sh`. It expects:

1. A compatible OnionHEN source tree with the required ShellUI / payload build components.
2. The PS5 Payload SDK.
3. Linux or WSL with CMake, Ninja, and the matching toolchain.

Example:

```bash
ONIONHEN=/path/to/onionHEN PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk \
  engine/LiveShell/tools/build.sh
```

The script outputs `liveshell.elf`. A successful source import is not the same as a successful ELF build: the required compatible OnionHEN source dependency must be present. No prebuilt ELF is advertised until CI can build it and its target firmware is verified.

## Firmware compatibility

**Target range: PS5 4.03–13.60.** This is the project's requested coverage range, not a claim that the current PSLook ELF works on every version.

The current OnionHEN v1.0.0-beta6 release notes declare 4.03–13.60 support. That does not automatically make this imported LiveShell build compatible: its upstream build definition depends on OnionHEN's internal ShellUI and platform components. The public OnionHEN repository currently exposes documentation and release assets, but not the source tree expected by the imported LiveShell build script. The PS5 Payload SDK alone cannot replace those dependencies.

See [the firmware compatibility matrix](docs/FIRMWARE_COMPATIBILITY.md). All PSLook firmware entries remain **unverified** until the native engine can be built against compatible public interfaces and tested on the corresponding hardware. No firmware-specific ELF is advertised as ready.

## Studio

Open [studio/index.html](studio/index.html) locally, or use the GitHub Pages deployment when enabled. Studio currently provides local media import, preview and organization. Console transfer/control is not yet connected.

## License

PSLook's original Studio and documentation are MIT licensed. The imported LiveShell engine remains GPL-3.0 and its license/attribution are preserved. Any modifications to the GPL engine must remain compliant with GPL-3.0.
