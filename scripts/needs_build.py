#!/usr/bin/env python3
"""Tell from the changed files whether a pull request has to pass the full build.

Reads one name per line from stdin, and prints archive=true or archive=false.
"""

import fnmatch
import sys

# the full build reads none of these. a file that is not here gets a build
NO_BUILD = [
    "*.md",
    "LICENSE",
    ".github/dependabot.yml",
    ".github/workflows/auto-update.yml",
    ".github/workflows/backfill-releases.yml",
    ".github/workflows/ci-pr.yml",
    ".github/workflows/release.yml",
    "scripts/check-patches.sh",
    "scripts/check_llvm_updates.py",
    "scripts/generate_release_metadata.py",
    "test/unit/*",
]


def needs_build(files):
    """an empty list means that something went wrong on the way here."""
    return not files or any(not any(fnmatch.fnmatchcase(name, p) for p in NO_BUILD) for name in files)


def main():
    files = [line.strip() for line in sys.stdin if line.strip()]
    print("archive=" + ("true" if needs_build(files) else "false"))


if __name__ == "__main__":
    main()
