# Unit: scripts/check_tool_llvm_major.py, the guard for the LLVM of emsdk

import pathlib
import subprocess
import sys
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).parents[2] / "scripts"))
import check_tool_llvm_major as check


def tool(stdout="", stderr="", returncode=0):
    result = subprocess.CompletedProcess([], returncode, stdout, stderr)
    return mock.patch.object(check.subprocess, "run", return_value=result)


class DetectMajor(unittest.TestCase):
    # Scenario: the major comes out of the version text
    #   Given a tool that prints its version, on stdout or on stderr
    #   When the script asks for the major
    #   Then it gets the first number
    def test_reads_version(self):
        for streams in ({"stdout": "LLVM version 20.1.8\n"}, {"stderr": "llvm-nm 20.0.0git"}):
            with self.subTest(streams), tool(**streams):
                self.assertEqual(check.detect_llvm_major("llvm-nm"), 20)

    # Scenario: a tool that fails, or prints no version, is an error
    #   Given such a tool
    #   When the script asks for the major
    #   Then it stops, and names the tool
    def test_no_version(self):
        for result in ({"stdout": "20.1.8", "returncode": 1}, {"stdout": "no version"}):
            with self.subTest(result), tool(**result), self.assertRaisesRegex(RuntimeError, "llvm-nm"):
                check.detect_llvm_major("llvm-nm")

    # Scenario: another major than the expected one ends the build
    #   Given a tool of LLVM 20
    #   When the build expects 20, and when it expects 21
    #   Then the first passes and the second stops
    def test_mismatch(self):
        with tool(stdout="LLVM version 20.1.8"):
            with mock.patch.object(sys, "argv", ["x", "--expected-major", "20"]):
                check.main()
            with mock.patch.object(sys, "argv", ["x", "--expected-major", "21"]), self.assertRaises(SystemExit):
                check.main()


if __name__ == "__main__":
    unittest.main()
