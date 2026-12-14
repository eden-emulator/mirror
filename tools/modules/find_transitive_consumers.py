#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Report symbol matches without a direct module import or an allowed legacy include.
# Example: python3 tools/modules/find_transitive_consumers.py common.alignment AlignUp AlignDown --path src/core

import argparse
import re

from _sources import INCLUDE, add_source_options, header_name, sources


def main():
    parser = argparse.ArgumentParser(description="Find likely callers that rely on indirect visibility of an API.")
    add_source_options(parser)
    parser.add_argument("module", help="expected module name, e.g. common.alignment")
    parser.add_argument("symbols", nargs="+", help="literal symbol names to look for")
    parser.add_argument("--old-header", action="append", default=[], metavar="HEADER",
                        help="omit files that directly include this legacy header (repeatable)")
    args = parser.parse_args()

    symbols = re.compile(r"\b(?:" + "|".join(map(re.escape, args.symbols)) + r")\b")
    imports = re.compile(r"^\s*(?:export\s+)?import\s+" + re.escape(args.module) + r"\s*;", re.MULTILINE)
    old_headers = set(args.old_header)
    for path, text in sources(parser, args):
        matches = sorted(set(symbols.findall(text)))
        if (matches and not imports.search(text)
                and not any(header_name(match) in old_headers for match in INCLUDE.finditer(text))):
            print(f"{path}\t{', '.join(matches)}")


if __name__ == "__main__":
    main()
