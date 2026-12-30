# Unit: scripts/check_llvm_updates.py, the daily look for new LLVM versions

import json
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).parents[2] / "scripts"))
import check_llvm_updates as updates


class FindLatestPatch(unittest.TestCase):
    # Scenario: the highest patch release wins, as a number
    #   Given the tags 21.1.9 and 21.1.10
    #   When the script looks for the latest 21.1
    #   Then it finds 21.1.10
    def test_compares_numbers(self):
        tags = ["llvmorg-21.1.9", "llvmorg-21.1.10", "llvmorg-21.1.2"]
        self.assertEqual(updates.find_latest_patch(tags, "21.1"), "21.1.10")

    # Scenario: candidates and other lines do not count
    #   Given a release candidate, another line and a tag of another kind
    #   When the script looks for the latest 21.1
    #   Then it finds the one release of that line
    def test_skips_candidates_and_other_lines(self):
        tags = ["llvmorg-21.1.9-rc1", "llvmorg-22.1.0", "llvmorg-2.21.1", "llvmorg-22-init", "llvmorg-21.1.8"]
        self.assertEqual(updates.find_latest_patch(tags, "21.1"), "21.1.8")

    # Scenario: a line without a release is an error
    #   Given tags of other lines only
    #   When the script looks for the latest 23.1
    #   Then it stops, and names the line
    def test_unknown_line(self):
        with self.assertRaisesRegex(RuntimeError, "23.1"):
            updates.find_latest_patch(["llvmorg-21.1.8"], "23.1")


class Update(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.path = pathlib.Path(self.dir.name)

    def run_script(self, *args, tags):
        output = self.path / "output"
        argv = ["check_llvm_updates.py", "--github-output", str(output), *args]
        with mock.patch.object(updates, "list_llvm_tags", return_value=tags), mock.patch.object(sys, "argv", argv):
            updates.main()
        return dict(line.split("=", 1) for line in output.read_text().splitlines())

    # Scenario: a new patch release goes into the matrix, and nothing else changes
    #   Given a matrix with 20.1.8 and 21.1.8
    #   When 21.1.9 comes out and the script writes
    #   Then the matrix has 20.1.8 and 21.1.9, and the output says so
    def test_matrix(self):
        matrix = self.path / "matrix.json"
        entries = [
            {"llvm_version": "20.1.8", "tracked_minor": "20.1", "patches_dir": "patches/20"},
            {"llvm_version": "21.1.8", "tracked_minor": "21.1", "patches_dir": "patches/21"},
        ]
        matrix.write_text(json.dumps({"versions": entries}))

        output = self.run_script(
            "--multi", "--write", "--matrix-file", str(matrix), tags=["llvmorg-20.1.8", "llvmorg-21.1.8", "llvmorg-21.1.9"]
        )

        entries[1]["llvm_version"] = "21.1.9"
        self.assertEqual(json.loads(matrix.read_text()), {"versions": entries})
        self.assertEqual(output["any_update"], "true")
        self.assertEqual([u["needs_update"] for u in json.loads(output["updates_json"])], [False, True])

    # Scenario: versions.env keeps its comments and its other values
    #   Given a versions.env at 21.1.8
    #   When 21.1.9 comes out and the script writes
    #   Then the version and the ref of the source change, line by line
    def test_versions_env(self):
        env = self.path / "versions.env"
        env.write_text("# note\nLLVM_VERSION=21.1.8\nTRACKED_LLVM_MINOR=21.1\nLLVM_FORK_REF=llvmorg-21.1.8\nNINJA_VERSION=1.13.2\n")

        output = self.run_script("--write", "--versions-file", str(env), tags=["llvmorg-21.1.9"])

        self.assertEqual(
            env.read_text(),
            "# note\nLLVM_VERSION=21.1.9\nTRACKED_LLVM_MINOR=21.1\nLLVM_FORK_REF=llvmorg-21.1.9\nNINJA_VERSION=1.13.2\n",
        )
        self.assertEqual(output["needs_update"], "true")
        self.assertEqual(output["resolved_fork_ref"], "llvmorg-21.1.9")


if __name__ == "__main__":
    unittest.main()
