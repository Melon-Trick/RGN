"""Verify every internally pinned dependency byte without downloading or modifying it."""

import hashlib
import json
from pathlib import Path


def main():
    root = Path(__file__).resolve().parent / "vendor"
    manifest = json.loads((root / "manifest.json").read_text(encoding="utf-8"))
    count = 0
    for name, entry in manifest.items():
        expected = set(entry["files"])
        actual = {str(path.relative_to(root / name)).replace("\\", "/")
                  for path in (root / name).rglob("*") if path.is_file()}
        if expected != actual:
            raise ValueError(f"{name}: manifest file set differs from local copy")
        for filename, digest in entry["files"].items():
            if hashlib.sha256((root / name / filename).read_bytes()).hexdigest() != digest:
                raise ValueError(f"{name}/{filename}: modified dependency")
            count += 1
    print(f"Verified {count} files in {len(manifest)} pinned dependencies")


if __name__ == "__main__":
    main()
