#!/usr/bin/env python3
"""Read-only PSLook log triage. Does not connect to or modify a console."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


def analyze(daemon: str, shellui: str = "") -> dict:
    combined = daemon + "\n" + shellui
    marker = re.search(r"PSLook ShellUI module starting \(pid (\d+)\)", combined)
    last_marker = re.search(r"last marker PID=(-?\d+)", daemon)
    start_result = re.findall(r"video: start result (-?\d+)", combined)
    hook_fail = "GetVideoPath detour failed" in combined
    transition_fail = "SetBackgroundTransition: FAILED" in combined
    retry_disabled = "Automatic retries are disabled" in daemon
    inject_failed = "INJECT: FAILURE" in daemon

    media_valid = bool(re.search(r"MEDIA: header bytes=\d+ ftyp=yes result=valid", daemon))
    media_invalid = bool(re.search(r"MEDIA: header bytes=\d+ ftyp=no result=invalid", daemon))
    media_open_failed = "MEDIA: open failed" in daemon
    mount_successes = len(re.findall(r"MOUNT: nullfs .* succeeded", daemon))
    mount_failures = len(re.findall(r"MOUNT: nullfs .* failed", daemon))
    control_written = bool(re.search(r"CONTROL: wrote .* \(success\), fsync rc=0", daemon))
    control_failed = (
        "CONTROL: open(" in daemon
        or ("CONTROL: wrote" in daemon and "short write" in daemon)
        or "CONTROL: fsync failed" in daemon
    )

    if hook_fail or any(code == "23" for code in start_result):
        video_state = "sony_video_route_failed_at_get_video_path_hook"
    elif start_result and start_result[-1] == "0":
        video_state = "video_start_reported_success"
    elif start_result:
        video_state = "video_start_failed_other_code"
    else:
        video_state = "video_start_not_reached_or_not_logged"

    marker_state = "no_start_marker_found"
    if marker:
        marker_pid = int(marker.group(1))
        if last_marker:
            parsed_pid = int(last_marker.group(1))
            marker_state = (
                "marker_seen_but_daemon_ack_pid_mismatch"
                if parsed_pid != marker_pid
                else "marker_ack_pid_matches"
            )
        else:
            marker_state = "start_marker_text_found_ack_field_missing"

    return {
        "module_start_pid": int(marker.group(1)) if marker else None,
        "daemon_last_marker_pid": int(last_marker.group(1)) if last_marker else None,
        "marker_state": marker_state,
        "video_state": video_state,
        "media_file_state": (
            "readable_mp4_container_header" if media_valid else
            "invalid_or_unrecognized_mp4_header" if media_invalid else
            "media_open_failed" if media_open_failed else
            "media_validation_not_logged"
        ),
        "mount_state": {
            "successful_mounts": mount_successes,
            "failed_mounts": mount_failures,
            "classification": (
                "at_least_one_mount_succeeded" if mount_successes else
                "mounts_failed" if mount_failures else
                "mount_result_not_logged"
            ),
        },
        "control_file_state": (
            "written_and_synced" if control_written else
            "write_failed_or_short" if control_failed else
            "control_write_not_logged"
        ),
        "get_video_path_hook_failed": hook_fail,
        "background_transition_hook_failed": transition_fail,
        "inject_attempt_failed": inject_failed,
        "automatic_retries_disabled": retry_disabled,
        "evidence": {
            "has_shellui_start_marker": bool(marker),
            "has_daemon_marker_ack": bool(last_marker),
            "has_video_start_result": bool(start_result),
            "has_media_validation": media_valid or media_invalid or media_open_failed,
            "has_mount_result": mount_successes > 0 or mount_failures > 0,
            "has_control_file_result": control_written or control_failed,
        },
        "caution": "Log classification only; it does not establish the cause of a system-software crash.",
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("daemon_log", type=Path)
    parser.add_argument("--shellui", type=Path)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    daemon = args.daemon_log.read_text(errors="replace")
    shellui = args.shellui.read_text(errors="replace") if args.shellui else ""
    result = analyze(daemon, shellui)
    if args.json:
        print(json.dumps(result, indent=2))
    else:
        print("PSLook read-only log report")
        print(f"  Module marker: {result['marker_state']}")
        print(f"  Video route:   {result['video_state']}")
        print(f"  Media file:    {result['media_file_state']}")
        print(f"  Mounts:        {result['mount_state']['classification']} "
              f"(ok={result['mount_state']['successful_mounts']}, "
              f"failed={result['mount_state']['failed_mounts']})")
        print(f"  Control file:  {result['control_file_state']}")
        print(f"  GetVideoPath hook failed: {result['get_video_path_hook_failed']}")
        print(f"  Background transition hook failed: {result['background_transition_hook_failed']}")
        print(f"  Injection attempt failed: {result['inject_attempt_failed']}")
        print(f"  Automatic retries disabled: {result['automatic_retries_disabled']}")
        print(f"  Note: {result['caution']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
