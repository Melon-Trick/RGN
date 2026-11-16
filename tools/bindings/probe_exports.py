"""Derive a linker allowlist from the C function declarations emitted by a probe."""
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
