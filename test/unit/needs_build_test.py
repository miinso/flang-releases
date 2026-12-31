# Unit: scripts/needs_build.py, whether a pull request has to pass the full build

import contextlib
import io
import pathlib
import subprocess
import sys
import unittest
from unittest import mock

ROOT = pathlib.Path(__file__).parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import needs_build


class NeedsBuild(unittest.TestCase):
    # Scenario: a change that no archive holds goes without a build
    #   Given a pull request with a readme, a unit test and the release workflow
    #   When the script looks at its files
    #   Then it asks for no build
    def test_nothing_to_build(self):
        files = ["README.md", "patches/README.md", "test/unit/rtsig_test.py", ".github/workflows/release.yml"]
        self.assertFalse(needs_build.needs_build(files))

    # Scenario: one file that a build reads is enough
    #   Given a pull request with a readme and one such file
    #   When the script looks at its files
    #   Then it asks for a build
    def test_something_to_build(self):
        for name in (
            "patches/21/flang-rt-fdate.patch",
            "versions.env",
            "cmake/CMakePresets.json",
            "docker/llvm-musl-builder/constants/constants.c",
            "scripts/build_glibc_runtime.sh",
            "test/native/nint.f90",
            ".github/workflows/_build-platform.yml",
            ".github/workflows/ci-full.yml",
        ):
            with self.subTest(name):
                self.assertTrue(needs_build.needs_build(["README.md", name]))

    # Scenario: a file that nobody thought of gets a build
    #   Given a pull request with a new kind of file, or with a list that is empty
    #   When the script looks at it
    #   Then it asks for a build
    def test_unknown(self):
        for files in (["scripts/new_step.py"], ["test/unit.f90"], []):
            with self.subTest(files):
                self.assertTrue(needs_build.needs_build(files))

    # Scenario: the workflow gets the answer as an output
    #   Given the names on stdin, with blank lines
    #   When the workflow runs the script
    #   Then it reads archive=false or archive=true
    def test_output(self):
        for text, expected in (("README.md\n\n", "archive=false\n"), ("README.md\nversions.env\n", "archive=true\n")):
            out = io.StringIO()
            with self.subTest(text), mock.patch.object(sys, "stdin", io.StringIO(text)), contextlib.redirect_stdout(out):
                needs_build.main()
                self.assertEqual(out.getvalue(), expected)

    # Scenario: every name in the list is still a file
    #   Given the list of files that need no build
    #   When somebody renames or deletes one of them
    #   Then this test fails, and the list gets an update
    def test_list_is_current(self):
        tracked = subprocess.run(["git", "ls-files"], cwd=ROOT, check=True, capture_output=True, text=True).stdout.split("\n")
        for pattern in needs_build.NO_BUILD:
            with self.subTest(pattern):
                self.assertTrue(any(needs_build.fnmatch.fnmatchcase(name, pattern) for name in tracked))


if __name__ == "__main__":
    unittest.main()
