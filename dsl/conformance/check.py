"""Verify the design inventory and optionally check an old Java client surface."""
import argparse
import csv
import os
from pathlib import Path
import re
import subprocess
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent
LEGACY = ("GroundNavigation", "GroundProfile", "VolumeNavigation", "MixedNavigation")


def read(path, columns):
    with path.open(encoding="utf-8", newline="") as stream:
        rows = csv.DictReader(stream)
        if rows.fieldnames != columns:
            raise ValueError(f"{path}: expected columns {columns}")
        result = {}
        for row in rows:
            key = row["id"]
            if None in row or not all((value or "").strip() for value in row.values()):
                raise ValueError(f"{path}:{rows.line_num}: incomplete row")
            if key in result:
                raise ValueError(f"{path}:{rows.line_num}: duplicate {key}")
            result[key] = row
        return result


def inventory(root):
    cases = read(root / "scenarios/cases.csv", ["id", "lot", "owner", "experiment"])
    outcomes = read(root / "expected/outcomes.csv", ["id", "invariant"])
    required = {f"T{i:02d}" for i in range(1, 49)}
    for rows in (cases, outcomes):
        if rows.keys() != required:
            raise ValueError(f"Unexpected or missing cases {sorted(rows.keys() ^ required)}")
    if {row["lot"] for row in cases.values()} != {str(n) for n in range(1, 11)}:
        raise ValueError("Check delivery lot assignments")
    print(f"Mapped {len(cases)} cases to owners and assertions. No runtime results inferred.")


def quickstarts(root):
    guide = (root / "README.md").read_text(encoding="utf-8")
    for language, example in (("cpp", "cpp/local.h"), ("java", "java/example/LocalJourney.java")):
        snippets = re.findall(rf"^```{language}\n(.+?)\n```$", guide, re.MULTILINE | re.DOTALL)
        source = (root / "examples" / example).read_text(encoding="utf-8")
        if not snippets or any(" ".join(code.split()) not in " ".join(source.split())
                               for code in snippets):
            raise ValueError(f"{language} quick start differs from {example}")
    print("Both quick starts match the compiled example sources.")


def source_ownership(root):
    retired = root.parent / "modules/rgn-java-bindings/src/main/java/rgn/dsl"
    if retired.exists():
        raise ValueError(f"Retired Java DSL directory reintroduced: {retired}")
    package = root / "java/src/main/java/rgn/dsl"
    for name in (*LEGACY, "Rgn"):
        if not (package / f"{name}.java").is_file():
            raise ValueError(f"Missing Java DSL entry point: {name}")


def binaries(path):
    if path.is_dir():
        names = [entry.relative_to(path).as_posix()
                 for entry in (path / "rgn/dsl").glob("*.class")]
    else:
        with ZipFile(path) as jar:
            names = jar.namelist()
    result = set()
    for entry in names:
        if not entry.startswith("rgn/dsl/") or not entry.endswith(".class"):
            continue
        name = entry[:-6].replace("/", ".")
        if name.split("$")[0] not in {"rgn.dsl." + root for root in LEGACY}:
            continue
        if name in result:
            raise ValueError(f"Duplicate binary {name} in {path}")
        result.add(name)
    for root in LEGACY:
        if "rgn.dsl." + root not in result:
            raise ValueError(f"Missing {root} in {path}")
    return result


def signatures(path, names, javap):
    output = subprocess.check_output(
        [javap, "-public", "-s", "-classpath", path, *sorted(names)], text=True)
    owner = declaration = None
    members = set()
    for raw in output.splitlines():
        line = raw.strip()
        if line.startswith("public ") and line.endswith("{"):
            owner = line
            members.add(owner)
        elif line.startswith("public "):
            declaration = line
        elif line.startswith("descriptor:"):
            if not owner or not declaration:
                raise ValueError("Unrecognized javap output")
            members.add((owner, declaration, line))
            declaration = None
    if sum(isinstance(entry, str) for entry in members) != len(names):
        raise ValueError("Could not inspect every public type")
    return members


def compatibility(before, after):
    home = os.environ.get("JAVA_HOME")
    javap = Path(home) / "bin" / ("javap.exe" if os.name == "nt" else "javap") if home else "javap"
    names = binaries(before)
    missing = names - binaries(after)
    if missing:
        raise ValueError(f"Removed classes {sorted(missing)}")
    expected = signatures(before, names, javap)
    changes = expected - signatures(after, names, javap)
    if changes:
        raise ValueError(f"Removed or changed public declarations {sorted(map(str, changes))}")
    print(f"Preserved {len(names)} Java types and {len(expected) - len(names)} public members.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--java-api", nargs=2, type=Path, metavar=("BEFORE", "AFTER"))
    args = parser.parse_args()
    inventory(ROOT)
    source_ownership(ROOT.parent)
    quickstarts(ROOT.parent)
    if args.java_api:
        compatibility(*args.java_api)
