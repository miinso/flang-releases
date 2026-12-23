#!/usr/bin/env python3
"""Fail when a macOS binary in the install tree needs a newer macOS than we promise.

every Mach-O file and every member of a static library carries the oldest macOS
it is built for. without a deployment target that is the macOS of the CI runner,
which moves on its own.

usage: check_macos_target.py --install-dir install --target 11.0
"""

import argparse
import struct
import sys
from pathlib import Path

MACHO_64 = b"\xcf\xfa\xed\xfe"
UNIVERSAL = b"\xca\xfe\xba\xbe"
ARCHIVE = b"!<arch>\n"
LC_VERSION_MIN_MACOSX = 0x24
LC_BUILD_VERSION = 0x32
LC_VERSION_MIN_OTHERS = (0x25, 0x2F, 0x30)  # ios, tvos, watchos
PLATFORM_MACOS = 1
OTHER_SYSTEM = (0, 0)


def macho_target(data: bytes):
    """(major, minor) that one 64-bit little-endian Mach-O file is built for, None if it does not say.

    compiler-rt has libraries for ios and its relatives too: OTHER_SYSTEM.
    """
    ncmds = struct.unpack_from("<I", data, 16)[0]
    at = 32
    for _ in range(ncmds):
        cmd, size = struct.unpack_from("<II", data, at)
        version = None
        if cmd == LC_BUILD_VERSION:
            platform, version = struct.unpack_from("<II", data, at + 8)
            if platform != PLATFORM_MACOS:
                return OTHER_SYSTEM
        elif cmd == LC_VERSION_MIN_MACOSX:
            version = struct.unpack_from("<I", data, at + 8)[0]
        elif cmd in LC_VERSION_MIN_OTHERS:
            return OTHER_SYSTEM
        if version is not None:
            return version >> 16, (version >> 8) & 0xFF
        at += size
    return None


def archive_members(data: bytes):
    """(name, bytes) of each member of a static library."""
    at = len(ARCHIVE)
    while at + 60 <= len(data):
        name = data[at : at + 16].decode("ascii", "replace").strip()
        size = int(data[at + 48 : at + 58])
        body = data[at + 60 : at + 60 + size]
        if name.startswith("#1/"):  # the name is in front of the contents
            length = int(name[3:])
            name = body[:length].rstrip(b"\0").decode("utf-8", "replace")
            body = body[length:]
        yield name, body
        at += 60 + size + (size & 1)


def slices(data: bytes):
    """the parts of a universal file, one per architecture, or the file itself."""
    if not data.startswith(UNIVERSAL):
        return [data]
    count = struct.unpack_from(">I", data, 4)[0]
    parts = [struct.unpack_from(">IIIII", data, 8 + 20 * k) for k in range(count)]
    return [data[at : at + size] for _, _, at, size, _ in parts]


def targets(path: Path):
    """(where, target) for each Mach-O file in path, which may be a static library, a universal file or both."""
    for data in slices(path.read_bytes()):
        if data.startswith(ARCHIVE):
            for name, body in archive_members(data):
                if body.startswith(MACHO_64):
                    yield f"{path}({name})", macho_target(body)
        elif data.startswith(MACHO_64):
            yield str(path), macho_target(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--install-dir", required=True)
    parser.add_argument("--target", required=True, help="oldest macOS the archive has to run on, like 11.0")
    args = parser.parse_args()

    limit = tuple(int(part) for part in args.target.split("."))[:2]
    checked, newer, silent = 0, [], []
    for path in sorted(Path(args.install_dir).rglob("*")):
        if path.is_symlink() or not path.is_file():
            continue
        for where, target in targets(path):
            if target == OTHER_SYSTEM:
                continue
            checked += 1
            if target is None:
                silent.append(where)
            elif target > limit:
                newer.append((where, target))

    print(f"{checked} macOS binaries and library members, {len(silent)} without a target")
    for where in silent[:10]:
        print(f"  no target: {where}")
    for where, target in newer[:40]:
        print(f"  needs macOS {target[0]}.{target[1]}: {where}")
    if newer:
        print(f"FAIL: {len(newer)} of them need a newer macOS than {args.target}")
        sys.exit(1)
    if checked == 0:
        print("FAIL: found no macOS binary to check")
        sys.exit(1)
    print(f"PASS: all of them run on macOS {args.target}")


if __name__ == "__main__":
    main()
