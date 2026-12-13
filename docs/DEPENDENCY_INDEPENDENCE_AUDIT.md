# PSLook dependency independence audit

Audit date: 2026-12-13  
Reviewed ref: `main` at the repository state inspected for this report.

## Finding

The current PSLook build does **not** link against OnionHEN or require an OnionHEN runtime service. The repository's own third-party notice says the former OnionHEN header/runtime calls were removed and that PSLook uses its own local runtime/daemon integration.

That means the requested *OnionHEN runtime independence* is already substantially present in the inspected source. It should not be described as a completed, fully original implementation: PSLook still contains and links other third-party components.

## What the current build contains

| Component | Current source / role | Independence status |
|---|---|---|
| PSLook daemon | `pslook_daemon.cpp` | In-tree PSLook code |
| PS5 runtime wrappers | `pslook_runtime.cpp` | In-tree wrappers over PS5 Payload SDK APIs |
| Video renderer | `pslook_shellui.cpp` | Adapted from LiveShell; GPL-3.0 notice is present |
| Process / ELF helper library | `third_party/nines` | Bundled etaHEN libNineS lineage; GPL-3.0 notice is present |
| Detour decoder | `third_party/hde64` | Bundled HDE64 component; BSD-style notice is present |
| Target toolchain | PS5 Payload SDK v0.50 | Downloaded by CI; not an OnionHEN runtime dependency |

The PS5 Makefile links the in-tree daemon/runtime objects, the embedded renderer object, and the bundled NineS/HDE64 objects. It does not list an OnionHEN library or SDK.

## Important source-provenance mismatch to resolve

The header comment in `pslook_shellui.cpp` currently names `aydencharles/pslookHEN` as the base for the injector/detour/Mono-driving approach. `THIRD_PARTY_NOTICES.md` instead identifies the renderer as adapted from LiveShell and the process/ELF helpers as etaHEN libNineS.

These statements may describe different layers, but the repository does not currently explain the relationship. Before publishing, verify the exact file-level provenance and ensure all required GPL/BSD notices and source-offer obligations are met. Do not silently replace one attribution with another.

## What this audit does not claim

- It does not establish that the current payload works on a physical PS5.
- It does not establish compatibility of the Home UI implementation across firmware versions.
- It does not establish that all third-party code has been replaced with original PSLook code.
- It does not constitute a runtime or stability test.

## Next safe engineering work

1. Keep the distinction between **no OnionHEN runtime dependency** and **no third-party dependencies** explicit in the README.
2. Reconcile the renderer/injector provenance comments with the actual imported source files and licenses.
3. Add a CI source audit that flags accidental OnionHEN headers, libraries, or runtime symbols, while allowing historical attribution in notices and documentation.
4. Keep build success separate from console-runtime validation in release notes.
