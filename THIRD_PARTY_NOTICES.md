# Third-party notices

## LiveShell — ShellUI renderer base

- Project: https://github.com/ZiZc3/LiveShell
- Source used: `src/liveshell_shellui.cpp`, adapted as `engine/pslook/ps5/pslook_shellui.cpp`.
- License: GNU GPL v3.0.
- Changes: renamed PSLook paths and symbols, removed the OnionHEN header/runtime calls, and connected the renderer to PSLook's bundled injector and local detour implementation.

## etaHEN libNineS — process and ELF injection components

- Project: https://github.com/etaHEN/etaHEN
- Source used: `Source Code/libNineS` process, ptrace, ELF loader, and credential helpers, bundled under `engine/pslook/ps5/third_party/nines`.
- License: GNU GPL v3.0.
- Changes: unused remote-library helpers were removed; PSLook supplies its own payload entry point and daemon.

## Hacker Disassembler Engine 64

- Project: https://github.com/TsudaKageyu/minhook
- Source used: `hde64.c`, `hde64.h`, and `table64.h`.
- Copyright: Vyacheslav Patkov, 2008–2009.
- License: BSD-style; see `engine/pslook/ps5/third_party/hde64/LICENSE`.

## PS5 Payload SDK

- Project: https://github.com/ps5-payload-dev/sdk
- Used as the PS5 target toolchain and runtime SDK; it is downloaded by CI and is not vendored in this repository.
- License: GNU GPL v3.0.
