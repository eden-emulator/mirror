#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Check for whitespace errors and references to retired headers or module partitions.
# Example: python3 tools/modules/check_stale_references.py 'common/old_helpers\.h' 'import :old_helpers' --path src

import argparse
import subprocess

from _sources import DEFAULT_PATHS, add_source_options


def main():
    parser = argparse.ArgumentParser(
        description="Check for stale references and git diff whitespace errors. Exit 0 if clean, 1 for findings, 2 on tool errors.")
    add_source_options(parser)
    parser.add_argument("patterns", nargs="+", help="Git extended regular expressions to reject")
    parser.add_argument("--no-diff-check", action="store_true", help="skip staged and unstaged whitespace checks")
    args = parser.parse_args()

    paths = args.path or DEFAULT_PATHS
    status = 0
    try:
        if not args.no_diff_check:
            for options in ([], ["--cached"]):
                result = subprocess.run(["git", "diff", *options, "--check", "--", *paths], cwd=args.repo)
                if result.returncode not in (0, 2):
                    return 2
                if result.returncode:
                    status = 1

        command = ["git", "grep", "-n", "-I", "-E"]
        if args.untracked:
            command.append("--untracked")
        for pattern in args.patterns:
            command.extend(["-e", pattern])
        result = subprocess.run([*command, "--", *paths], cwd=args.repo)
        if result.returncode == 0:
            return 1
        return status if result.returncode == 1 else 2
    except OSError as error:
        parser.error(str(error))


if __name__ == "__main__":
    raise SystemExit(main())
