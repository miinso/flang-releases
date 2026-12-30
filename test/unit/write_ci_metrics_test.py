# Unit: scripts/write_ci_metrics.py, the times of a build

import json
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).parents[2] / "scripts"))
import write_ci_metrics as metrics


class Metrics(unittest.TestCase):
    # Scenario: the times of the steps add up, and a broken line does no harm
    #   Given two times, a line without a number and one without a name, and no cache statistics
    #   When the script writes the metrics
    #   Then both times and their sum are there
    def test_times(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp)
            (path / "times").write_text("build=100\ntest = 5\nbroken=x\n=7\nno value\n")
            names = ["platform-id", "target-triple", "llvm-version", "run-id", "run-attempt", "repo", "sha"]
            argv = ["x"] + [f"--{name}={name}" for name in names]
            argv += [f"--timings-file={path / 'times'}", f"--sccache-file={path / 'none'}", f"--output={path / 'out'}"]
            with mock.patch.object(sys, "argv", argv):
                metrics.main()
            written = json.loads((path / "out").read_text())
        self.assertEqual(written["step_durations_seconds"], {"build": 100, "test": 5})
        self.assertEqual(written["timed_total_seconds"], 105)
        self.assertEqual(written["sccache_stats_raw"], "sccache stats unavailable")


if __name__ == "__main__":
    unittest.main()
