# PSLook — Independent Runtime Design (theoretical completion)

Status: architecture and verification contract; not a claim of a finished or console-tested ELF.  
Target baseline: PS5 firmware 10.01.  
Required user-visible result: a looping MP4 behind the Home icons, with normal Home interaction preserved.  
Non-goal: depending on OnionHEN being installed or running.

## 1. Product contract

PSLook is one user-installed payload package with its own lifecycle, configuration, media validation, logging, and recovery state. The user supplies:

- Video: `/data/wallpaper/1.mp4`
- Runtime logs/status: `/system_tmp/pslook/`
- A single configured playback policy: loop continuously, preserve aspect ratio, and avoid blocking Home interaction.

The acceptance result is not “the ELF was produced”. It is all of the following together:

1. The Home background displays the selected video behind the icon and menu layers.
2. Icons, navigation, overlays, rest-mode return, and normal Home transitions remain responsive.
3. Invalid/missing media leaves the stock Home background intact.
4. A failed startup does not create an automatic restart/re-entry loop.
5. Stopping PSLook restores the normal background and leaves no stale status that prevents a later intentional start.
6. No OnionHEN binary, header, service, or runtime initialization is required.

## 2. Current source inventory

The inspected PS5 build currently has these source-level responsibilities:

| Area | Current file(s) | Responsibility |
|---|---|---|
| Payload entry | `main.c` | Starts the PSLook process |
| Daemon and lifecycle | `pslook_daemon.cpp` | Media checks, status, process discovery, startup coordination |
| PS5 runtime wrappers | `pslook_runtime.cpp` | In-tree wrappers around PS5 SDK/kernel interfaces |
| Home renderer | `pslook_shellui.cpp` | Adapted LiveShell renderer and Home UI integration |
| Local detour code | `detour.cpp/.h` | In-tree detour component |
| Process/ELF helpers | `third_party/nines` | Bundled etaHEN libNineS lineage |
| Instruction decoder | `third_party/hde64` | Bundled HDE64 implementation |
| Embedded module packaging | `embed_shellui.S` and Makefile | Packages the renderer object with the payload |

The repository notice says the LiveShell renderer was adapted and its OnionHEN header/runtime calls were removed. The Makefile links the PSLook runtime and bundled third-party objects, not an OnionHEN library. Therefore “no direct OnionHEN runtime dependency” is a fair source-level description. “Entirely original code” or “no third-party lineage” would be inaccurate.

## 3. Independence boundary

Independence is measured at runtime, not by repository naming:

- No OnionHEN SDK/header is needed to compile.
- No OnionHEN symbol is imported or dynamically resolved.
- No OnionHEN service or daemon must be running.
- No OnionHEN-owned shared object is required at runtime.
- The package owns its own configuration, status, logs, media selection, and failure state.
- Third-party code remains explicitly attributed and license-compliant.

A textual CI scan can catch accidental direct references, but it cannot prove the absence of transitive dependencies. The release audit must also inspect the final link/import metadata and package contents.

## 4. Runtime responsibilities and lifecycle

The design is divided into independently testable responsibilities:

### A. Media subsystem
Owns path validation, file readability, basic container/stream checks, and playback configuration. It must fail closed: if media validation fails, do not disturb the current Home background.

### B. Lifecycle coordinator
Owns the one-shot startup decision, module-ready status, timeout reporting, and shutdown state. It must never interpret a log message alone as proof that the renderer is healthy. A positive ready state must include a matching process/session identity and a subsequent heartbeat.

### C. Home rendering subsystem
Owns the actual visual presentation behind the Home interface. This is the platform-specific integration boundary. Its implementation is not interchangeable with an ordinary foreground video player: it must participate in the Home background composition while preserving Sony's foreground layers and input behavior.

### D. Diagnostics subsystem
Owns structured, bounded logs and explicit states such as:
- `media_validated`
- `runtime_started`
- `renderer_start_requested`
- `renderer_ready`
- `playback_started`
- `degraded`
- `stopped`

Every state transition should include a timestamp, session ID, and result code. Logs should distinguish “request sent”, “module started”, “first frame presented”, and “steady playback”; these are not equivalent.

## 5. Lessons from the recorded 10.01 test

The supplied diagnostics previously established:

- The media file passed the daemon's validation.
- The daemon's control file write and fsync succeeded.
- The process table parser found the ShellUI process.
- The process attach stage was reached in that historical build.
- Two remote symbol lookups returned zero.
- A later attempt showed a ShellUI startup line arriving over IPC while the daemon's stored ready PID remained `-1`.
- ShellUI logs reported background-transition failure, video start result 23, and a failed video-path detour.
- The daemon could retry after a failed readiness wait; a later change disabled automatic retries after one attempt.

These observations prove that media validation and some coordination steps worked, but they do not prove successful playback. They also do not identify a definitive cause of the system-software error. The ready-marker mismatch is a concrete diagnostics defect to isolate; the video-start and background-transition errors are separate renderer/platform failures and must not be conflated.

## 6. Required verification plan

| Test | Expected evidence | Pass condition |
|---|---|---|
| Source independence | source scan + build/import audit | no direct or transitive OnionHEN runtime requirement |
| Media absent | daemon log/status | stock Home remains unchanged |
| Invalid MP4 | validation result | clean rejection; no renderer transition |
| Valid MP4 | media and playback status | first-frame confirmation |
| Renderer readiness | matching session ID + heartbeat | no false-ready state |
| Startup timeout | bounded diagnostic state | no automatic re-entry loop |
| Home navigation | manual acceptance checklist | input and foreground layers remain responsive |
| Rest-mode return | manual acceptance checklist | no stale renderer or duplicate state |
| Intentional stop | lifecycle status | normal Home background restored |
| Repeated user start | new session ID | exactly one active session |

## 7. Release gates

Do not call a build “working” based only on compilation. Use these labels:

- **Source-audited:** dependency and provenance review completed.
- **CI-built:** the expected workflow completed successfully.
- **Artifact-checked:** the produced package and imports were inspected.
- **Console-smoke-tested:** it was tested on the stated firmware with logs.
- **Feature-verified:** video was visibly confirmed behind Home icons and interaction checks passed.

A release for firmware 10.01 must not imply support for other firmware versions without separate evidence.

## 8. Known open items

1. Reconcile the `pslook_shellui.cpp` header's reference to `pslookHEN` with the third-party notice's LiveShell and libNineS attributions. Record file-level provenance instead of guessing.
2. Verify that every vendored source has its required license and corresponding source availability.
3. Validate final binary imports and package contents for unintended runtime dependencies.
4. Separate daemon readiness from renderer readiness and first-frame presentation in diagnostic reporting.
5. Investigate the observed video-start result 23 and background-transition failure as independent renderer issues; current logs do not establish their root cause.
6. Preserve the one-attempt fail-closed policy until a reliable, non-duplicating lifecycle contract is established.

## 9. Definition of theoretical completion

The architecture is theoretically complete when the responsibilities, state transitions, failure behavior, dependency boundary, and acceptance tests above are implemented and covered by CI. It is not a substitute for the platform-specific Home rendering integration or a real-console feature test.

This document intentionally does not claim that a safe, supported public PS5 API exists for placing arbitrary video behind Home icons. The current project achieves that target through platform-specific Home integration, so firmware compatibility and stability remain empirical questions.
