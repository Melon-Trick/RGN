"""Regenerate or verify the source inventories in docs/RGN_AI_MAPPING.md."""

import argparse
from collections import defaultdict
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
MAPPING = ROOT / "docs/RGN_AI_MAPPING.md"


def inventory_table(groups, columns):
    rows = [f"| {columns[0]} | {columns[1]} |", "|---|---|"]
    for group, names in sorted(groups.items()):
        entries = ", ".join(f"`{name}`" for name in sorted(names))
        rows.append(f"| `{group}` | {entries} |")
    return "\n".join(rows)


def cpp_inventory():
    include = ROOT / "modules/rgn-kernel/include/rgn"
    groups = defaultdict(list)
    for root in (include, ROOT / "dsl/cpp/include/rgn"):
        for path in root.rglob("*.h"):
            group = path.relative_to(root).parent.as_posix()
            headers = groups[group + "/" if group != "." else "root"]
            if path.name in headers:
                raise ValueError(f"Duplicate installed header: {group}/{path.name}")
            headers.append(path.name)
    if not (include / "version.h.in").is_file():
        raise ValueError("Missing native version header template")
    groups["root"].append("version.h")
    return inventory_table(groups, ("Header directory", "Installed headers"))


def java_inventory():
    src = ROOT / "modules/rgn-java-bindings/src"
    groups = defaultdict(set)
    package_pattern = re.compile(r"^\s*package\s+(rgn(?:\.\w+)*)\s*;", re.MULTILINE)
    paths = sorted([*(src / "main/java/rgn").rglob("*.java"),
                    *(ROOT / "dsl/java/src/main/java/rgn").rglob("*.java"),
                    *(src / "generated").rglob("*.java")])
    for path in paths:
        source = path.read_text(encoding="utf-8")
        package = package_pattern.search(source)
        if not package:
            continue
        package_name = package[1]
        if package_name == "rgn.internal" or package_name.startswith("rgn.internal."):
            continue
        declaration = (r"^\s*public\s+(?:(?:abstract|final|sealed|non-sealed|strictfp)\s+)*"
                       r"(?:class|interface|enum|record|@interface)\s+" + re.escape(path.stem) + r"\b")
        if re.search(declaration, source, re.MULTILINE):
            if path.stem in groups[package_name]:
                raise ValueError(f"Duplicate Java type: {package_name}.{path.stem}")
            groups[package_name].add(path.stem)
    return inventory_table(groups, ("Package", "Public top-level types"))


def c_inventory():
    cmake = (ROOT / "modules/rgn-c-bindings/CMakeLists.txt").read_text(encoding="utf-8")
    # These are the families whose generated headers CMake installs in the C SDK.
    match = re.search(r"foreach\(family\s+IN\s+ITEMS\s+([\w\s]+)\)", cmake)
    if not match:
        raise ValueError("Missing C binding family declaration")
    families = match[1].split()
    if len(families) != len(set(families)) or not all(
        (ROOT / f"tools/bindings/{family}_c.py").is_file() for family in families
    ):
        raise ValueError("Invalid C binding family declaration")
    headers = "  ".join(f"{family}.h" for family in families)
    return f"```text\n{headers}\n```"


def replace_inventory(document, name, content):
    start = f"<!-- BEGIN GENERATED {name} INVENTORY -->"
    end = f"<!-- END GENERATED {name} INVENTORY -->"
    if document.count(start) != 1 or document.count(end) != 1:
        raise ValueError(f"Missing or duplicate inventory markers: {name}")
    before, _, remaining = document.partition(start)
    _, separator, after = remaining.partition(end)
    if not separator:
        raise ValueError(f"Inventory markers out of order: {name}")
    return f"{before}{start}\n{content}\n{end}{after}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail if the mapping is out of date")
    args = parser.parse_args()
    original = MAPPING.read_text(encoding="utf-8")
    document = original
    for name, inventory in (("CPP", cpp_inventory), ("JAVA", java_inventory), ("C ABI", c_inventory)):
        document = replace_inventory(document, name, inventory())
    if args.check:
        if document != original:
            parser.exit(1, "AI mapping inventories are out of date; run python -B tools/docs/update_ai_mapping.py\n")
        print("PASS AI mapping C++, Java and C API inventories")
    elif document != original:
        MAPPING.write_text(document, encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
