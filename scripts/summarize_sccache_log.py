#!/usr/bin/env python3
"""Sum up an sccache debug log: which cache errors happened, and how often.

sccache counts cache write errors in its stats but only says why in its debug
log. This prints each distinct error message once, with a count. Hosts and long
hex strings are masked, so the result is safe to publish.
"""

import argparse
import collections
import re
import sys

# lines worth keeping: any warning or error, plus the debug lines that explain the stats
KEEP = re.compile(
    r"\b(WARN|ERROR)\b|Error executing cache write|Cache read error|"
    r"shutting down|storage write check|panicked",
)
# a cache miss: the store answers 404 for a key it does not hold yet
MISS = re.compile(r"read failed NotFound")
KEY = re.compile(r"\bpath=\S+")
PREFIX = re.compile(r"^\[?\d{4}-\d\d-\d\dT[\d:.]+Z?\s+")
HOST = re.compile(r"https?://[^\s/\"']+")
HEX = re.compile(r"\b[0-9a-fA-F]{16,}\b")
NUMBER = re.compile(r"\b\d+\b")
PATH = re.compile(r"(?:[A-Za-z]:)?[\\/][^\s\"']+")


def mask(line):
    line = HOST.sub("<endpoint>", line)
    return HEX.sub("<hex>", line)


def shape(line):
    """the message without what differs from one compile to the next."""
    line = PREFIX.sub("", mask(line))
    line = KEY.sub("path=<key>", line)
    line = PATH.sub("<path>", line)
    return NUMBER.sub("N", line)[:300]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--log", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--top", type=int, default=25)
    args = parser.parse_args()

    counts = collections.Counter()
    first = {}
    total = 0
    misses = 0
    try:
        with open(args.log, encoding="utf-8", errors="replace") as log:
            for line in log:
                total += 1
                if not KEEP.search(line):
                    continue
                if MISS.search(line):
                    misses += 1
                    continue
                key = shape(line.rstrip())
                counts[key] += 1
                first.setdefault(key, mask(line.rstrip())[:600])
    except OSError as error:
        with open(args.output, "w", encoding="utf-8") as out:
            out.write("sccache log unavailable: {}\n".format(error.strerror))
        return 0

    with open(args.output, "w", encoding="utf-8") as out:
        out.write(
            "log lines: {}, cache misses: {}, kept: {}, distinct: {}\n".format(
                total, misses, sum(counts.values()), len(counts)
            )
        )
        for key, count in counts.most_common(args.top):
            out.write("\n{:>6} x {}\n         first: {}\n".format(count, key, first[key]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
