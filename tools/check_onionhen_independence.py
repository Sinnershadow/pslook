#!/usr/bin/env python3
"""Guard against accidentally reintroducing direct OnionHEN runtime dependencies.

This is a source-level tripwire only. It cannot prove that vendored code has no
historical lineage or that a compiled ELF has no transitive dependency.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import re
import sys

PATTERNS = (
    re.compile(r"onionhen", re.IGNORECASE),
    re.compile(r"ONION_PLUGIN"),
    re.compile(r"onion_plugin"),
)
DEFAULT_ROOTS = ("engine/pslook/ps5",)


def scan(root: Path, roots: tuple[str, ...] = DEFAULT_ROOTS) -> list[str]:
    failures: list[str] = []
    for relative in roots:
        base = root / relative
        if not base.exists():
            continue
        for path in sorted(p for p in base.rglob("*") if p.is_file()):
            if path.suffix.lower() not in {
                ".c", ".cc", ".cpp", ".h", ".hpp", ".s", ".S".lower(),
                ".mk", ".cmake", ".txt", ".yml", ".yaml",
            } and path.name not in {"Makefile", "makefile"}:
                continue
            try:
                content = path.read_text(encoding="utf-8")
            except (UnicodeDecodeError, OSError):
                continue
            for line_number, line in enumerate(content.splitlines(), 1):
                if any(pattern.search(line) for pattern in PATTERNS):
                    failures.append(f"{path.relative_to(root)}:{line_number}: {line.strip()}")
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    failures = scan(args.root.resolve())
    if failures:
        print("Possible direct OnionHEN dependency reference(s) found:")
        print("\n".join(failures))
        return 1
    print("No direct OnionHEN runtime references found in PSLook source/build files.")
    print("Note: this is a textual check, not a transitive dependency or provenance proof.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
