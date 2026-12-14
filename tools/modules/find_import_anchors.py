#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Find old includes and nearby declarations that can anchor an import edit.
# Example: python3 tools/modules/find_import_anchors.py common/old_helpers.h --path src/core

import argparse
from itertools import islice
import re

from _sources import INCLUDE, add_source_options, header_name, sources

ANCHOR = re.compile(r"^\s*(?:(?:export\s+)?(?:module|import)\b|(?:inline\s+)?namespace\b)")


def main():
    parser = argparse.ArgumentParser(description="Find module, import, and namespace lines after old includes.")
    add_source_options(parser)
    parser.add_argument("headers", nargs="+", help="exact include paths to find, without quotes or brackets")
    parser.add_argument("--lookahead", type=int, default=75, help="lines to search after each include (default: 75)")
    parser.add_argument("--count", type=int, default=2, help="maximum anchors per include (default: 2)")
    args = parser.parse_args()
    if args.lookahead < 1 or args.count < 1:
        parser.error("--lookahead and --count must be positive")

    headers = set(args.headers)
    for path, text in sources(parser, args):
        lines = text.splitlines()
        for match in INCLUDE.finditer(text):
            if header_name(match) not in headers:
                continue
            number = text.count("\n", 0, match.start()) + 1
            print(f"{path}:{number}: {lines[number - 1].strip()}")
            anchors = (f"{i}: {line.strip()}" for i, line in
                       enumerate(lines[number:number + args.lookahead], number + 1) if ANCHOR.match(line))
            for anchor in islice(anchors, args.count):
                print(f"  {anchor}")


if __name__ == "__main__":
    main()
