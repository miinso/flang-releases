# Unit: scripts/generate_release_metadata.py, the checksums of a release

import hashlib
import json
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).parents[2] / "scripts"))
import generate_release_metadata as release


class Metadata(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.path = pathlib.Path(self.dir.name)

    def run_script(self):
        values = {
            "artifacts-dir": self.path, "version": "21.1.8", "tag-name": "v21.1.8", "build-run-id": "1", "release-run-id": "2",
            "commit-sha": "abc", "rebuild": "True", "metadata-path": self.path / "metadata.json", "sha256-path": self.path / "SHA256SUMS",
        }
        argv = ["x"] + [f"--{name}={value}" for name, value in values.items()]
        with mock.patch.object(sys, "argv", argv):
            release.main()

    # Scenario: a user can check every file of a release
    #   Given two archives and a file that is none
    #   When the script writes the checksums
    #   Then both archives and the metadata are listed with their own sum, and the other file is not
    def test_checksums(self):
        (self.path / "b.zip").write_bytes(b"windows")
        (self.path / "a.tar.gz").write_bytes(b"linux")
        (self.path / "notes.txt").write_bytes(b"no archive")

        self.run_script()

        lines = (self.path / "SHA256SUMS").read_text().splitlines()
        expected = [hashlib.sha256((self.path / n).read_bytes()).hexdigest() + "  " + n for n in ("a.tar.gz", "b.zip", "metadata.json")]
        self.assertEqual(lines, expected)
        metadata = json.loads((self.path / "metadata.json").read_text())
        self.assertEqual([(a["name"], a["size_bytes"]) for a in metadata["artifacts"]], [("a.tar.gz", 5), ("b.zip", 7)])
        self.assertIs(metadata["rebuild"], True)

    # Scenario: a release without archives does not go out
    #   Given a folder with no archive
    #   When the script runs
    #   Then it stops
    def test_no_archives(self):
        with self.assertRaises(SystemExit):
            self.run_script()


if __name__ == "__main__":
    unittest.main()
