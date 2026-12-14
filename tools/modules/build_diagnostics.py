#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Run Ninja, stream selected diagnostics, and preserve the build's exit status.
# Example: python3 tools/modules/build_diagnostics.py -C build/gcc -j 8 -k 4 common video_core

import argparse
from collections import deque
import re
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description="Run Ninja and show a bounded set of build diagnostics.")
    parser.add_argument("-C", "--build-dir", default="build", help="Ninja build directory (default: build)")
    parser.add_argument("-j", "--jobs", type=int, help="parallel jobs (default: Ninja's default; 0 means unlimited)")
    parser.add_argument("-k", "--keep-going", type=int, help="stop after this many failed jobs (0 keeps going)")
    parser.add_argument("--match", default=r"FAILED|error:|ninja:|undefined reference",
                        help="Python regular expression selecting diagnostic lines")
    parser.add_argument("--max-lines", type=int, default=70, help="maximum output lines; 0 is unlimited (default: 70)")
    parser.add_argument("--context", type=int, default=0, help="preceding lines to show per match (default: 0)")
    parser.add_argument("targets", nargs="*", help="Ninja targets (default: configured default targets)")
    args = parser.parse_args()
    if any(value is not None and value < 0 for value in (args.jobs, args.keep_going, args.max_lines, args.context)):
        parser.error("jobs, keep-going, max-lines, and context must be nonnegative")
    try:
        match = re.compile(args.match)
        command = ["ninja", "-C", args.build_dir, "--quiet"]
        for option, value in (("-j", args.jobs), ("-k", args.keep_going)):
            if value is not None:
                command.extend([option, str(value)])
        with subprocess.Popen([*command, "--", *args.targets], stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True, errors="replace") as process:
            context = deque(maxlen=args.context)
            tail = deque(maxlen=min(args.max_lines or 20, 20))
            shown = 0
            last_printed = 0
            for number, line in enumerate(process.stdout, 1):
                tail.append(line)
                if match.search(line):
                    for index, output in (*context, (number, line)):
                        if index > last_printed and (not args.max_lines or shown < args.max_lines):
                            print(output, end="", flush=True)
                            last_printed = index
                            shown += 1
                context.append((number, line))
            status = process.wait()
            if status and not shown:
                sys.stdout.writelines(tail)
            return status if status >= 0 else 128 - status
    except (OSError, re.error) as error:
        parser.error(str(error))


if __name__ == "__main__":
    raise SystemExit(main())
