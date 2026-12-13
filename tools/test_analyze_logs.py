import unittest

from analyze_logs import analyze


class AnalyzeLogsTests(unittest.TestCase):
    def test_marker_text_without_ack_is_not_called_success(self):
        report = analyze("IPC RX ShellUI log: PSLook ShellUI module starting (pid 103)")
        self.assertEqual(report["marker_state"], "start_marker_text_found_ack_field_missing")
        self.assertIsNone(report["daemon_last_marker_pid"])

    def test_matching_marker_ack(self):
        daemon = "last marker PID=103"
        shellui = "PSLook ShellUI module starting (pid 103)"
        self.assertEqual(analyze(daemon, shellui)["marker_state"], "marker_ack_pid_matches")

    def test_mismatching_marker_ack(self):
        daemon = "last marker PID=-1"
        shellui = "PSLook ShellUI module starting (pid 103)"
        self.assertEqual(analyze(daemon, shellui)["marker_state"], "marker_seen_but_daemon_ack_pid_mismatch")

    def test_video_route_23(self):
        report = analyze("video: start result 23 (/data/wallpaper/1.mp4)")
        self.assertEqual(report["video_state"], "sony_video_route_failed_at_get_video_path_hook")

    def test_video_route_success(self):
        self.assertEqual(analyze("video: start result 0")["video_state"], "video_start_reported_success")

    def test_media_header_and_control_file_success(self):
        log = """MEDIA: header bytes=12 ftyp=yes result=valid
MOUNT: nullfs /data/wallpaper -> /system_tmp/pslook_media succeeded (read-only)
CONTROL: wrote /system_tmp/pslook/video.txt (success), fsync rc=0"""
        report = analyze(log)
        self.assertEqual(report["media_file_state"], "readable_mp4_container_header")
        self.assertEqual(report["mount_state"]["successful_mounts"], 1)
        self.assertEqual(report["control_file_state"], "written_and_synced")

    def test_invalid_media_header_and_mount_failure(self):
        log = """MEDIA: header bytes=12 ftyp=no result=invalid
MOUNT: nullfs /data/wallpaper -> /system_tmp/pslook_media failed errno=1"""
        report = analyze(log)
        self.assertEqual(report["media_file_state"], "invalid_or_unrecognized_mp4_header")
        self.assertEqual(report["mount_state"]["classification"], "mounts_failed")

    def test_absent_media_diagnostics_are_unknown_not_failure(self):
        report = analyze("daemon started")
        self.assertEqual(report["media_file_state"], "media_validation_not_logged")
        self.assertEqual(report["control_file_state"], "control_write_not_logged")

    def test_control_fsync_failure_is_not_reported_as_success(self):
        report = analyze("CONTROL: wrote /system_tmp/pslook/video.txt (success), CONTROL: fsync failed errno=5")
        self.assertEqual(report["control_file_state"], "write_failed_or_short")

    def test_no_crash_cause_claim(self):
        self.assertIn("does not establish", analyze("anything")["caution"])


if __name__ == "__main__":
    unittest.main()
