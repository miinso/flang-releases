# Unit: scripts/summarize_sccache_log.py, the cache errors of a build in public

import pathlib
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).parents[2] / "scripts"))
import summarize_sccache_log as summary


def run_script(log):
    with tempfile.TemporaryDirectory() as tmp:
        path, out = pathlib.Path(tmp) / "log", pathlib.Path(tmp) / "out"
        if log is not None:
            path.write_text(log)
        with mock.patch.object(sys, "argv", ["x", "--log", str(path), "--output", str(out)]):
            assert summary.main() == 0
        return out.read_text()


class Summary(unittest.TestCase):
    # Scenario: no address and no key of the cache gets out
    #   Given a warning with the address of the bucket and a key
    #   When the script sums up the log
    #   Then the warning is there without both
    def test_masks(self):
        text = run_script("2026-12-11T10:00:00Z WARN https://account.example.com/x failed for 0123456789abcdef0123\n")
        self.assertIn("WARN <endpoint>", text)
        self.assertNotIn("example.com", text)
        self.assertNotIn("0123456789abcdef", text)

    # Scenario: the same error counts once per kind
    #   Given two errors that differ in time and key, a cache miss and a plain line
    #   When the script sums up the log
    #   Then it shows one error with a count of two, and one miss
    def test_counts(self):
        text = run_script(
            "2026-12-11T10:00:00Z ERROR write path=a/1 status 429\n"
            "2026-12-11T10:00:09Z ERROR write path=b/2 status 503\n"
            "2026-12-11T10:00:10Z WARN read failed NotFound\n"
            "2026-12-11T10:00:11Z DEBUG compiled\n"
        )
        self.assertIn("log lines: 4, cache misses: 1, kept: 2, distinct: 1", text)
        self.assertIn("2 x ERROR write path=<key> status N", text)

    # Scenario: a build without a log goes on
    #   Given no log
    #   When the script runs
    #   Then it says so, and does not fail
    def test_no_log(self):
        self.assertIn("unavailable", run_script(None))


if __name__ == "__main__":
    unittest.main()
