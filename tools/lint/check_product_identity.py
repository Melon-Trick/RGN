"""Reject retired product identities in owned sources and packaging."""

from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
RETIRED = re.compile(r"beyond[\s_-]?the[\s_-]?stars?|\bbts(?:\b|_|[A-Z])", re.IGNORECASE)
EXCLUDED = {
    "tools/lint/check_product_identity.py",
    "tools/test/test_product_identity.py",
    "docs/product_identity.md",
}
READ_ONLY_ARCHIVE_HEADERS = {
    "modules/rgn-engine/tests/math_svo_tests.cpp": {
        'legacyVolume.replace(0, 8, "BTSVOL01");',
        'legacyChunk.replace(0, 8, "BTSCHK01");',
    },
    "modules/rgn-engine/tests/production_runtime_tests.cpp": {
        'legacyArchive.replace(0, 8, "BTSWLD01");',
        'legacyArchive.replace(0, 8, "BTSNAVW1");',
    },
}


def excluded(name):
    return (
        name in EXCLUDED
        or name.startswith(("test/integrations/foxglove/", "test/benchmarks/reports/", "test/fixtures/"))
        or "/vendor/" in name
    )


def violations(name, content):
    if excluded(name):
        return []
    found = [f"retired identity in path: {name}"] if RETIRED.search(name) else []
    accepted = READ_ONLY_ARCHIVE_HEADERS.get(name, set())
    for number, line in enumerate(content.splitlines(), 1):
        if RETIRED.search(line) and line.strip() not in accepted:
            found.append(f"{name}:{number}: retired product identity")
    return found


def main():
    names = subprocess.check_output(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=ROOT
    ).decode().split("\0")
    errors = []
    checked = 0
    for name in sorted(set(filter(None, names))):
        path = ROOT / name
        if excluded(name) or not path.is_file():
            continue
        try:
            content = path.read_bytes().decode("utf-8")
        except UnicodeDecodeError:
            continue
        checked += 1
        errors.extend(violations(name, content))
    if errors:
        print("\n".join(errors))
        return 1
    print(f"RGN product identity: {checked} owned text files checked")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
