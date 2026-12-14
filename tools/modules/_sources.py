# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later

# Shared source discovery and include matching for the module migration tools.

import os
from pathlib import Path
import re
import subprocess

REPO = Path(__file__).resolve().parents[2]
DEFAULT_PATHS = ("src", "tools")
SOURCE_SUFFIXES = {
    ".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".hxx", ".inc", ".inl", ".ipp", ".ixx", ".cppm", ".mm",
}
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*(?:"([^"\n]+)"|<([^>\n]+)>)', re.MULTILINE)


def add_source_options(parser):
    parser.add_argument("--repo", type=Path, default=REPO, help="repository root (default: this checkout)")
    parser.add_argument("--path", action="append", metavar="PATHSPEC",
                        help="Git pathspec to scan, relative to the repository (repeatable; default: src and tools)")
    parser.add_argument("--untracked", action="store_true", help="also scan non-ignored untracked files")


def sources(parser, args):
    command = ["git", "ls-files", "-z", "--cached"]
    if args.untracked:
        command.extend(["--others", "--exclude-standard"])
    command.extend(["--", *(args.path or DEFAULT_PATHS)])
    try:
        result = subprocess.run(command, cwd=args.repo, capture_output=True, check=True)
        for name in sorted(set(filter(None, result.stdout.split(b"\0")))):
            relative = os.fsdecode(name)
            path = args.repo / relative
            if path.suffix.lower() in SOURCE_SUFFIXES and not path.is_symlink() and path.is_file():
                yield relative, path.read_text(encoding="utf-8", errors="replace")
    except (OSError, subprocess.CalledProcessError) as error:
        if isinstance(error, subprocess.CalledProcessError):
            parser.error(os.fsdecode(error.stderr).strip() or str(error))
        parser.error(str(error))


def header_name(match):
    return match[1] or match[2]
