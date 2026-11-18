"""Compare the full native export table with an expected declaration inventory."""
import os
from pathlib import Path
import re
import subprocess


def pe_symbols(output):
    counts = re.search(r"^\s*Export Address Table\s+([0-9a-fA-F]+)\s*\n"
                       r"\s*\[Name Pointer/Ordinal\] Table\s+([0-9a-fA-F]+)\s*$",
                       output, re.MULTILINE)
    _, _, table = output.partition("[Ordinal/Name Pointer] Table\n")
    names = re.findall(r"^[ \t]*\[\s*\d+\][ \t]+(\S+)[ \t]*$",
                       table.split("\n\n", 1)[0], re.MULTILINE)
    # RGN exports named functions. An ordinal-only entry must not bypass
    # the check by being absent from the name table.
    if counts is None or not names or len(set(names)) != len(names) or any(
        int(count, 16) != len(names) for count in counts.groups()
    ):
        raise SystemExit("Expected a complete PE export table with one name per entry")
    return set(names)


def dumpbin_symbols(output):
    counts = re.findall(r"^\s*(\d+) number of (?:functions|names)\s*$", output, re.MULTILINE)
    header = re.search(r"^[ \t]*ordinal\s+hint\s+RVA\s+name\s*$", output, re.MULTILINE)
    names = [] if header is None else re.findall(
        r"^[ \t]*\d+[ \t]+[0-9a-fA-F]+[ \t]+[0-9a-fA-F]+[ \t]+(\S+)",
        output[header.end():], re.MULTILINE)
    if len(counts) != 2 or not names or len(set(names)) != len(names) or any(
        int(count) != len(names) for count in counts
    ):
        raise SystemExit("Expected a complete dumpbin export table with one name per entry")
    return set(names)


def exported_symbols(binary_format, tool, library):
    dumpbin = binary_format == "pe" and Path(tool).stem.lower() == "dumpbin"
    options = {
        "pe": ["/nologo", "/exports"] if dumpbin else ["-p"],
        "elf": ["-D", "--defined-only", "--format=posix"],
        "macho": ["-gUj"],
    }[binary_format]
    environment = {**os.environ, "VSLANG": "1033"} if dumpbin else None
    result = subprocess.run([tool, *options, library], check=True, capture_output=True,
                            text=True, encoding="utf-8", timeout=30, env=environment)
    if binary_format == "pe":
        return dumpbin_symbols(result.stdout) if dumpbin else pe_symbols(result.stdout)
    if binary_format == "macho":
        names = result.stdout.split()
        if not names or len(set(names)) != len(names) or not all(name.startswith("_") for name in names):
            raise SystemExit("Expected unique Mach-O C symbols with leading underscores")
        return {name[1:] for name in names}
    return {line.split()[0] for line in result.stdout.splitlines() if line.strip()}


def verify_exports(binary_format, tool, library, declared):
    exported = exported_symbols(binary_format, tool, library)
    if exported != declared:
        raise SystemExit(f"Missing exports: {sorted(declared - exported)}\n"
                         f"Unexpected exports: {sorted(exported - declared)}")
    print(f"{library.name}: {len(exported)} declared exports")
