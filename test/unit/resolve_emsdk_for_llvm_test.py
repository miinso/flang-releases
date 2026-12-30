# Unit: scripts/resolve_emsdk_for_llvm.py, the emsdk that a build takes

import contextlib
import io
import json
import pathlib
import sys
import unittest
from unittest import mock

ROOT = pathlib.Path(__file__).parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import resolve_emsdk_for_llvm as resolve


def run_script(version):
    argv = ["x", "--map-file", str(ROOT / "emsdk-llvm-map.json"), "--llvm-version", version]
    out = io.StringIO()
    with mock.patch.object(sys, "argv", argv), contextlib.redirect_stdout(out):
        resolve.main()
    return dict(line.split("=", 1) for line in out.getvalue().splitlines())


class Resolve(unittest.TestCase):
    # Scenario: every version that we build has an emsdk, one LLVM major behind
    #   Given the versions of versions-matrix.json
    #   When a build asks for its emsdk
    #   Then it gets a release, a hash, and the major before its own
    def test_versions_of_the_matrix(self):
        for entry in json.loads((ROOT / "versions-matrix.json").read_text())["versions"]:
            version = entry["llvm_version"]
            with self.subTest(version):
                values = run_script(version)
                self.assertRegex(values["EMSDK_VERSION"], r"^\d+\.\d+\.\d+$")
                self.assertRegex(values["EMSDK_HASH"], r"^[0-9a-f]{40}$")
                self.assertEqual(int(values["EMSDK_EXPECTED_LLVM_MAJOR"]), int(version.split(".")[0]) - 1)

    # Scenario: a version without an emsdk ends the build
    #   Given an LLVM that the map does not know, and a text that is no version
    #   When a build asks for its emsdk
    #   Then the script stops
    def test_unknown(self):
        with self.assertRaisesRegex(SystemExit, "99"):
            run_script("99.1.0")
        with self.assertRaisesRegex(ValueError, "21"):
            run_script("21")


if __name__ == "__main__":
    unittest.main()
