#!/usr/bin/env python3
import importlib.util
from pathlib import Path
import unittest

script = Path(__file__).resolve().parents[1] / "scripts/prepare-video-config.py"
spec = importlib.util.spec_from_file_location("video_config", script)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

SAMPLE = """[sensor]
sensor_count=1
[main_video_0]
width=1920
height=1080
fps=15
bind_flag=1
target_kbps = 1536 ; keep comment
max_kbps=1536
[sub_video_0]
width=640
height=360
target_kbps=512
"""


class VideoConfigurationTests(unittest.TestCase):
    def test_only_main_bitrate_changes(self):
        expected = SAMPLE.replace("1536", "3000")
        self.assertEqual(module.prepare(SAMPLE), expected)
        self.assertEqual(module.prepare(expected), expected)

    def test_preserves_crlf_and_comments(self):
        sample = SAMPLE.replace("\n", "\r\n")
        self.assertEqual(module.prepare(sample), sample.replace("1536", "3000"))

    def test_rejects_unbound_or_wrong_geometry(self):
        for source in [SAMPLE.replace("bind_flag=1", "bind_flag=0"),
                       SAMPLE.replace("width=1920", "width=1280")]:
            with self.assertRaises(ValueError):
                module.prepare(source)

    def test_rejects_missing_or_duplicate_fields(self):
        for source in [SAMPLE.replace("max_kbps=1536\n", ""),
                       SAMPLE.replace("max_kbps=1536", "max_kbps=1536\nmax_kbps=1536"),
                       SAMPLE + SAMPLE]:
            with self.assertRaises(ValueError):
                module.prepare(source)

    def test_main_fps_and_bitrate_profile(self):
        source = SAMPLE + "[main_video_1]\nfps=15\n"
        expected = source.replace("1536", "4000").replace("fps=15", "fps=25", 1)
        self.assertEqual(module.prepare(source, 4000, 25), expected)

    def test_rejects_invalid_or_ambiguous_fps(self):
        for fps in (0, 14, 26, 30, 60):
            with self.assertRaises(ValueError):
                module.prepare(SAMPLE, 4000, fps)
        for text in (SAMPLE.replace("fps=15\n", ""), SAMPLE.replace("fps=15", "fps=15\nfps=15")):
            with self.assertRaises(ValueError):
                module.prepare(text, 4000, 25)

    def test_rejects_unvalidated_bitrates(self):
        for bitrate in [0, 255, 4001, 8000]:
            with self.assertRaises(ValueError):
                module.prepare(SAMPLE, bitrate)


if __name__ == "__main__":
    unittest.main()
