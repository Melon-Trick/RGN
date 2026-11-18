"""Check the JNI library's exported surface against the headers from javac -h."""
import argparse
from pathlib import Path
import re

from binary_exports import verify_exports


def declared_symbols(headers):
    names = []
    for header in headers.glob("*.h"):
        names.extend(re.findall(r"\bJNICALL\s+(Java_\w+)\s*\(", header.read_text(encoding="utf-8")))
    if not names or len(set(names)) != len(names):
        raise SystemExit("Expected a nonempty inventory of unique javac -h declarations")
    return set(names)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("format", choices=("pe", "elf", "macho"))
    parser.add_argument("tool")
    parser.add_argument("library", type=Path)
    parser.add_argument("headers", type=Path)
    args = parser.parse_args()

    verify_exports(args.format, args.tool, args.library, declared_symbols(args.headers))


if __name__ == "__main__":
    main()
