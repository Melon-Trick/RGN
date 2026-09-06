#!/usr/bin/env python3
"""Guard the reviewed baseline of public numeric policy defaults."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
PUBLIC_API = ROOT / "native" / "include" / "beyond_the_stars"
BASELINE = ROOT / "config" / "numeric-defaults-baseline.json"
POLICY_NAME = re.compile(
    r"(?:maximum|minimum|capacity|budget|threshold|radius|distance|speed|count|size|"
    r"tolerance|weight|padding|horizon|duration|samples|worker|voxel)",
    re.IGNORECASE,
)
NUMBER = re.compile(r"(?<![A-Za-z_])(?:0x[0-9A-Fa-f]+|\d[\d']*(?:\.\d*)?)")


def candidates() -> list[str]:
    found: list[str] = []
    # Policies retain the same audit when moving between the five physical pipelines. Generated
    # schema defaults are checked by their generator, not admitted as new handwritten tunables.
    for path in sorted((*PUBLIC_API.rglob("*.h"), *PUBLIC_API.rglob("*.hpp"))):
        if "configuration" in path.parts or path.name == "configuration_defaults.h":
            continue
        relative = path.relative_to(ROOT).as_posix()
        for line in path.read_text(encoding="utf-8").splitlines():
            stripped = line.strip()
            initializer = stripped.partition("{")[2]
            if (
                not initializer
                or "configuration::defaults" in stripped
                or not POLICY_NAME.search(stripped)
                or not NUMBER.search(initializer)
            ):
                continue
            found.append(f"{relative}: {stripped}")
    return sorted(set(found))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--update", action="store_true", help="accept the current reviewed baseline")
    arguments = parser.parse_args()
    current = candidates()
    if arguments.update:
        BASELINE.write_text(json.dumps(current, indent=2) + "\n", encoding="utf-8", newline="\n")
        print(f"Recorded {len(current)} numeric default candidates")
        return 0
    expected = json.loads(BASELINE.read_text(encoding="utf-8")) if BASELINE.exists() else []
    if current == expected:
        print(f"Numeric default baseline unchanged ({len(current)} candidates)")
        return 0
    added = sorted(set(current) - set(expected))
    removed = sorted(set(expected) - set(current))
    print("Public numeric default baseline changed; classify or migrate each difference.")
    for label, values in (("added", added), ("removed", removed)):
        for value in values:
            print(f"  {label}: {value}")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
