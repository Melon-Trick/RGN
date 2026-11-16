"""Check the JNI library's exported surface against the headers from javac -h."""
import argparse
from pathlib import Path
import re
import subprocess


def declared_symbols(headers):
    names = []
    for header in headers.glob("*.h"):
        names.extend(re.findall(r"\bJNICALL\s+(Java_\w+)\s*\(", header.read_text(encoding="utf-8")))
    if not names or len(set(names)) != len(names):
        raise SystemExit("Expected a nonempty inventory of unique javac -h declarations")
    return set(names)


def pe_symbols(output):
    counts = re.search(r"^\s*Export Address Table\s+([0-9a-fA-F]+)\s*\n"
                       r"\s*\[Name Pointer/Ordinal\] Table\s+([0-9a-fA-F]+)\s*$",
                       output, re.MULTILINE)
    _, _, table = output.partition("[Ordinal/Name Pointer] Table\n")
    names = re.findall(r"^[ \t]*\[\s*\d+\][ \t]+(\S+)[ \t]*$",
                       table.split("\n\n", 1)[0], re.MULTILINE)
    # RGN exports named JNI functions. An ordinal-only entry must not bypass
    # the check by being absent from the name table.
    if counts is None or not names or len(set(names)) != len(names) or any(
        int(count, 16) != len(names) for count in counts.groups()
    ):
        raise SystemExit("Expected a complete PE export table with one name per entry")
    return set(names)


def exported_symbols(binary_format, tool, library):
    options = ["-p"] if binary_format == "pe" else ["-D", "--defined-only", "--format=posix"]
    result = subprocess.run([tool, *options, library], check=True, capture_output=True,
                            text=True, encoding="utf-8", timeout=30)
    if binary_format == "pe":
        return pe_symbols(result.stdout)
    return {line.split()[0] for line in result.stdout.splitlines() if line.strip()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("format", choices=("pe", "elf"))
    parser.add_argument("tool")
    parser.add_argument("library", type=Path)
    parser.add_argument("headers", type=Path)
    args = parser.parse_args()

    declared = declared_symbols(args.headers)
    exported = exported_symbols(args.format, args.tool, args.library)
    if exported != declared:
        raise SystemExit(f"Missing exports: {sorted(declared - exported)}\n"
                         f"Unexpected exports: {sorted(exported - declared)}")
    print(f"{args.library.name}: {len(exported)} declared JNI exports")


if __name__ == "__main__":
    main()
