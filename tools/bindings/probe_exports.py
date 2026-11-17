"""Derive a linker allowlist from generated C function declarations."""
import argparse
from pathlib import Path
import re

FORMATS = ("elf", "macho", "def")


def render(entries, prefix, target):
    # The emitters use one ordinary C declaration per entry, with a simple
    # return type. Callback typedefs and record fields are separate shapes.
    functions = re.findall(rf"^\w+[ \t]*\*?[ \t]+({prefix}\w+)\(", entries, re.MULTILINE)
    if not functions or len(set(functions)) != len(functions):
        raise RuntimeError("Expected unique C probe entry points")
    if target == "elf":
        names = "".join(f"    {name};\n" for name in functions)
        return "{\n  global:\n" + names + "  local: *;\n};\n"
    if target == "macho":
        return "".join(f"_{name}\n" for name in functions)
    if target == "def":
        return "EXPORTS\n" + "".join(f"    {name}\n" for name in functions)
    raise ValueError("Unsupported C probe export format: " + target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--format", choices=FORMATS, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("headers", type=Path, nargs="+")
    args = parser.parse_args()
    declarations = "\n".join(path.read_text(encoding="utf-8") for path in args.headers)
    output = render(declarations, "rgn", args.format)
    data = output.encode("utf-8")
    if not args.output.exists() or args.output.read_bytes() != data:
        args.output.write_bytes(data)


if __name__ == "__main__":
    main()
