#!/usr/bin/env python3
"""Reject explicit debt markers from first-party production sources."""

from __future__ import annotations

import re
import subprocess
from pathlib import Path


REPOSITORY_ROOT = Path(__file__).resolve().parents[2]
PRODUCTION_ROOTS = (
    REPOSITORY_ROOT / "native" / "include",
    REPOSITORY_ROOT / "native" / "internal",
    REPOSITORY_ROOT / "native" / "src",
    REPOSITORY_ROOT / "bindings" / "java" / "src",
    REPOSITORY_ROOT / "platforms" / "minecraft" / "common",
    REPOSITORY_ROOT / "platforms" / "minecraft" / "fabric-26.1" / "src",
)
SOURCE_SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".java", ".kt", ".kts"}
DEBT_MARKER = re.compile(r"\b(?:TODO|FIXME|HACK)\b", re.IGNORECASE)
GIT_DEBT_MARKER = r"(^|[^[:alnum:]_])(TODO|FIXME|HACK)([^[:alnum:]_]|$)"


def production_sources() -> list[Path]:
    return sorted(
        source
        for root in PRODUCTION_ROOTS
        if root.is_dir()
        for source in root.rglob("*")
        if source.is_file() and source.suffix.lower() in SOURCE_SUFFIXES
    )


def git_scan() -> tuple[int, list[str]] | None:
    if not (REPOSITORY_ROOT / ".git").exists():
        return None
    roots = [root.relative_to(REPOSITORY_ROOT).as_posix() for root in PRODUCTION_ROOTS if root.is_dir()]
    listed = subprocess.run(
        [
            "git",
            "-c",
            "safe.directory=*",
            "-C",
            str(REPOSITORY_ROOT),
            "ls-files",
            "--cached",
            "--others",
            "--exclude-standard",
            "--",
            *roots,
        ],
        check=True,
        capture_output=True,
        text=True,
    )
    source_count = sum(
        Path(path).suffix.lower() in SOURCE_SUFFIXES for path in listed.stdout.splitlines()
    )
    searched = subprocess.run(
        [
            "git",
            "-c",
            "safe.directory=*",
            "-C",
            str(REPOSITORY_ROOT),
            "grep",
            "--untracked",
            "-nI",
            "-i",
            "-E",
            GIT_DEBT_MARKER,
            "--",
            *roots,
        ],
        check=False,
        capture_output=True,
        text=True,
    )
    if searched.returncode not in (0, 1):
        raise RuntimeError(searched.stderr.strip() or "git grep failed")
    failures = [
        match
        for match in searched.stdout.splitlines()
        if Path(match.split(":", maxsplit=1)[0]).suffix.lower() in SOURCE_SUFFIXES
    ]
    return source_count, failures


def main() -> int:
    result = git_scan()
    if result is None:
        sources = production_sources()
        failures = []
        for source in sources:
            for line_number, line in enumerate(
                source.read_text(encoding="utf-8", errors="replace").splitlines(), start=1
            ):
                if DEBT_MARKER.search(line):
                    relative = source.relative_to(REPOSITORY_ROOT).as_posix()
                    failures.append(f"{relative}:{line_number}: {line.strip()}")
        source_count = len(sources)
    else:
        source_count, failures = result

    if failures:
        print("Unresolved production debt markers:")
        print("\n".join(f"  - {failure}" for failure in failures))
        return 1
    print(f"Verified zero explicit debt markers in {source_count} production sources")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
