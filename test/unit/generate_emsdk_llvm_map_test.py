# Unit: scripts/generate_emsdk_llvm_map.py, which emsdk has which LLVM

import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).parents[2] / "scripts"))
import generate_emsdk_llvm_map as emsdk
from generate_emsdk_llvm_map import SemVer


class Sources(unittest.TestCase):
    # Scenario: the changelog names LLVM under the heading of a release
    #   Given two releases, and one of them mentions two LLVM versions
    #   When the script reads the sections
    #   Then that release has the higher one, and the other has none
    def test_changelog(self):
        text = "4.0.2 (in development)\n----------------------\n- LLVM 9.0.0 then LLVM 21.0.0\n\n4.0.1 - 01/10/25\n----------------\n- no news\n"
        sections = emsdk.parse_changelog_sections(text)
        self.assertEqual(list(sections), ["4.0.2", "4.0.1"])
        self.assertEqual(emsdk.highest_llvm_version_in_section(sections["4.0.2"]), SemVer(21, 0, 0))
        self.assertIsNone(emsdk.highest_llvm_version_in_section(sections["4.0.1"]))

    # Scenario: the checksums stay with their release
    #   Given a revisions.bzl with two releases
    #   When the script reads it
    #   Then each release has its own fields
    def test_revisions(self):
        text = """
    "4.0.2": struct(
        hash = "aa",
        sha_linux = "bb",
    ),
    "4.0.1": struct(
        hash = "cc",
    ),
"""
        self.assertEqual(emsdk.parse_revisions_bzl(text), {"4.0.2": {"hash": "aa", "sha_linux": "bb"}, "4.0.1": {"hash": "cc"}})

    # Scenario: only plain releases count
    #   Given a list with a release and one of the asserts builds
    #   When the script reads it
    #   Then the release is in, and the other is not
    def test_release_hashes(self):
        text = '{"releases": {"4.0.1": "aa", "4.0.1-asserts": "bb"}}'
        self.assertEqual(emsdk.parse_emsdk_release_hashes(text), {"4.0.1": "aa"})


class Inference(unittest.TestCase):
    # Scenario: a release without a note has the LLVM of its neighbours
    #   Given 4.0.1 to 4.0.10, and notes for 4.0.2 and 4.0.10 alone
    #   When the script fills the gaps
    #   Then 4.0.9 has the one of 4.0.2, and 4.0.1 the first one that is known
    def test_fills_gaps(self):
        known = {"4.0.1": None, "4.0.2": SemVer(20, 0, 0), "4.0.9": None, "4.0.10": SemVer(21, 0, 0), "3.1.5": None}
        filled = emsdk.infer_branch_versions(known)
        self.assertEqual(filled["4.0.1"], (SemVer(20, 0, 0), "4.0.2", "backward_fill"))
        self.assertEqual(filled["4.0.9"], (SemVer(20, 0, 0), "4.0.2", "forward_fill"))
        self.assertEqual(filled["4.0.10"], (SemVer(21, 0, 0), "4.0.10", "explicit"))
        self.assertEqual(filled["3.1.5"], (None, None, "unknown"))

    # Scenario: flang takes the latest emsdk of the LLVM before its own
    #   Given emsdk 4.0.2 and 4.0.10 with LLVM 20, and an old one with LLVM 15
    #   When the script picks for flang 20 to 22
    #   Then flang 21 gets 4.0.10, and the others get none
    def test_policy(self):
        latest = emsdk.latest_release_per_llvm_major(
            {"4.0.2": SemVer(20, 0, 0), "4.0.10": SemVer(20, 0, 0), "3.1.5": SemVer(15, 0, 0), "3.1.6": None}, 16
        )
        self.assertEqual(latest, {"20": "4.0.10"})
        self.assertEqual(emsdk.flang_prev_major_policy_map(latest, 20, 22), {"20": None, "21": "4.0.10", "22": None})


if __name__ == "__main__":
    unittest.main()
