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

    def test_no_crash_cause_claim(self):
        self.assertIn("does not establish", analyze("anything")["caution"])


if __name__ == "__main__":
    unittest.main()
