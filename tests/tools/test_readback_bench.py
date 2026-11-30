import pathlib
import tempfile
import unittest

from tool_run import ROOT, run

TOOL = ROOT / "tools" / "readback_bench.py"

BENCH = """==== every 1
second 1 painted 120 captured 50
second 2 painted 150 captured 55
second 3 painted 160 captured 55
second 4 painted 155 captured 55
pixels checked 210 held 210
==== none 1
second 1 painted 160 captured 55
second 2 painted 165 captured 55
second 3 painted 165 captured 55
second 4 painted 164 captured 55
pixels checked 0 held 0
==== end
"""


class ReadbackBench(unittest.TestCase):
    def write(self, folder, text):
        path = pathlib.Path(folder) / "readback-bench.txt"
        path.write_text(text.replace("\n", "\r\n"))
        return path

    def test_each_mode_is_averaged_after_its_first_second_and_a_file_that_held_passes(self):
        with tempfile.TemporaryDirectory() as folder:
            done = run(TOOL, self.write(folder, BENCH))
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertIn("every  runs 1  presents/s after the first second: mean  155.0  min  155.0  frames checked 210 held 210",
                      done.stdout)
        self.assertIn("none   runs 1  presents/s after the first second: mean  164.7  min  164.7  frames checked 0 held 0",
                      done.stdout)

    def test_a_checked_frame_that_did_not_hold_its_content_fails_the_file(self):
        with tempfile.TemporaryDirectory() as folder:
            done = run(TOOL, self.write(folder, BENCH.replace("checked 210 held 210", "checked 210 held 209")))
        self.assertEqual(done.returncode, 1)
        self.assertIn("did not hold", done.stdout)

    def test_a_line_the_bench_does_not_write_is_refused_with_its_place(self):
        with tempfile.TemporaryDirectory() as folder:
            done = run(TOOL, self.write(folder, BENCH.replace("second 3 painted 160", "third 3 painted 160")))
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("readback-bench.txt:4", done.stderr)


if __name__ == "__main__":
    unittest.main()
