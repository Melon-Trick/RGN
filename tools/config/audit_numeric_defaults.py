#!/usr/bin/env python3
"""Guard the reviewed baseline of public numeric policy defaults."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
BASELINE = ROOT / "config" / "numeric-defaults-baseline.json"
POLICY_NAME = re.compile(
    r"(?:maximum|minimum|capacity|budget|threshold|radius|distance|speed|count|size|"
    r"tolerance|weight|padding|horizon|duration|samples|worker|voxel)",
    re.IGNORECASE,
)
NUMBER = re.compile(r"(?<![A-Za-z_0-9])(?:0x[0-9A-Fa-f]+|\d[\d']*(?:\.\d*)?)")
TOKEN = re.compile(
    r'(?P<comment>//[^\n]*|/\*[\s\S]*?\*/)'
    r'|(?:u8|[uUL])?R"(?P<delimiter>[^\s()\\]{0,16})\([\s\S]*?\)(?P=delimiter)"'
    r'|(?:u8|[uUL])?(?:"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\')'
    r"|(?:0[xX][0-9A-Fa-f']+(?:\.[0-9A-Fa-f']*)?(?:[pP][+-]?\d+)?"
    r"|(?:\d[\d']*(?:\.[\d']*)?|\.\d[\d']*)(?:[eE][+-]?\d+)?)[A-Za-z_0-9]*"
    r"|[A-Za-z_]\w*|<=>|>>=|<<=|->\*|\.\.\.|##|::|->|\+\+|--|&&|\|\|"
    r"|[<>!=+*/%&|^-]=|<<|>>|[^\s]"
)


def tokens(text: str) -> list[str]:
    """Keep literal/operator identities; discard only comments and spacing."""
    return [match.group() for match in TOKEN.finditer(text) if not match.group("comment")]


def declarations(text: str):
    """Join preprocessing continuations and wrapped braced values, never function bodies."""
    text = re.sub(r"\\\r?\n", "", text)
    # Leave literals intact, including comment-like text inside strings/raw strings.
    text = TOKEN.sub(lambda match: "\n" * match.group().count("\n")
                     if match.group("comment") else match.group(), text)
    lines = iter(text.splitlines())
    for line in lines:
        parts = tokens(line)
        if "{" in parts:
            prefix = parts[:parts.index("{")]
            containers = {"struct", "class", "union", "namespace", "extern", "template",
                          "return", "public", "private", "protected", ":"}
            wrapped = (prefix and "enum" in prefix[:2]) or (
                prefix and prefix[0] not in containers
                and not {"struct", "class", "union", "namespace"}.intersection(prefix)
                and "(" not in prefix and "[" not in prefix)
            balance = parts.count("{") - parts.count("}")
            if wrapped:
                while balance > 0:
                    following = next(lines, None)
                    if following is None:
                        raise ValueError("Unterminated numeric-default declaration")
                    more = tokens(following)
                    balance += more.count("{") - more.count("}")
                    parts.extend(more)
        yield " ".join(parts)


def candidates(root: Path = ROOT) -> list[str]:
    found: list[str] = []
    # Policies retain the same audit when moving between the five physical pipelines. Generated
    # schema defaults are checked by their generator, not admitted as new handwritten tunables.
    public_api = root / "modules" / "rgn-engine" / "include" / "rgn"
    for path in sorted((*public_api.rglob("*.h"), *public_api.rglob("*.hpp"))):
        if "configuration" in path.parts or path.name == "configuration_defaults.h":
            continue
        relative = path.relative_to(root).as_posix()
        for stripped in declarations(path.read_text(encoding="utf-8")):
            initializer = stripped.partition("{")[2]
            if (
                not initializer
                or "configuration :: defaults" in stripped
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
