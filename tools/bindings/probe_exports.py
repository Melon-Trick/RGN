"""Derive or check the exported surface of generated C declarations."""
import argparse
from pathlib import Path
import re

FORMATS = ("elf", "macho", "def")


def declared_symbols(entries, prefix):
    # The emitters use one ordinary C declaration per entry, with a simple
    # return type. Callback typedefs and record fields are separate shapes.
    functions = re.findall(rf"^\w+[ \t]*\*?[ \t]+({prefix}\w+)\(", entries, re.MULTILINE)
    if not functions or len(set(functions)) != len(functions):
        raise RuntimeError("Expected unique C probe entry points")
    return functions


def render(entries, prefix, target):
    functions = declared_symbols(entries, prefix)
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
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--output", type=Path)
    mode.add_argument("--verify-binary", nargs=2, metavar=("TOOL", "LIBRARY"))
    parser.add_argument("headers", type=Path, nargs="+")
    args = parser.parse_args()
    declarations = "\n".join(path.read_text(encoding="utf-8") for path in args.headers)
    if args.verify_binary:
        from binary_exports import verify_exports

        formats = {"def": "pe", "elf": "elf"}
        if args.format not in formats:
            parser.error(f"Binary verification is unavailable for {args.format}")
        tool, library = args.verify_binary
        verify_exports(formats[args.format], tool, Path(library), set(declared_symbols(declarations, "rgn")))
        return
    output = render(declarations, "rgn", args.format)
    data = output.encode("utf-8")
    if not args.output.exists() or args.output.read_bytes() != data:
        args.output.write_bytes(data)


if __name__ == "__main__":
    main()
