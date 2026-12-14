#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Count unique source files that directly include each matching header.
# Example: python3 tools/modules/count_header_consumers.py --path src/video_core --min-count 10

import argparse
from collections import Counter

from _sources import INCLUDE, add_source_options, header_name, sources


def main():
    parser = argparse.ArgumentParser(description="Count unique direct consumers of each header.")
    add_source_options(parser)
    parser.add_argument("--prefix", default="common/", help='include-path prefix (default: common/; use "" for all)')
    parser.add_argument("--min-count", type=int, default=1, help="minimum number of consumers (default: 1)")
    parser.add_argument("--limit", type=int, default=32, help="maximum rows; 0 shows all (default: 32)")
    args = parser.parse_args()
    if args.min_count < 1 or args.limit < 0:
        parser.error("--min-count must be positive and --limit must be nonnegative")

    counts = Counter()
    for _, text in sources(parser, args):
        headers = {header_name(match) for match in INCLUDE.finditer(text)}
        counts.update(header for header in headers if header.startswith(args.prefix))

    rows = sorted(counts.items(), key=lambda item: (-item[1], item[0]))
    for header, count in rows[:args.limit or None]:
        if count >= args.min_count:
            print(f"{count}\t{header}")


if __name__ == "__main__":
    main()
