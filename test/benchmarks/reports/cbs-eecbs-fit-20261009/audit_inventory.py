"""Reproduce source-size and lexical reachability evidence; not a disuse test."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


ROOT = Path(__file__).resolve().parents[4]
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"](rgn/[^>"]+)[>"]', re.MULTILINE)


def revision(path):
    return subprocess.check_output(
        ["git", "-C", str(path), "rev-parse", "HEAD"], text=True).strip()


def describe(path, base):
    data = path.read_bytes()
    return {"path": path.relative_to(base).as_posix(),
            "lines": len(data.decode("utf-8-sig").splitlines()),
            "sha256": hashlib.sha256(data).hexdigest()}


def group(paths, base):
    files = [describe(path, base) for path in sorted(paths)]
    return {"files": len(files), "lines": sum(item["lines"] for item in files),
            "manifest": files}


def reachable(paths, graph):
    found = set()
    pending = [include for path in paths
               for include in INCLUDE.findall(path.read_text(encoding="utf-8-sig"))]
    while pending:
        key = pending.pop()
        if key not in found:
            found.add(key)
            pending.extend(graph.get(key, ()))
    return found


def audit(reference):
    headers = {}
    for base in (ROOT / "native/include", ROOT / "native/internal"):
        for path in base.rglob("*.h"):
            key = path.relative_to(base).as_posix()
            if key in headers:
                raise ValueError(f"Ambiguous include: {key}")
            headers[key] = path
    graph = {key: set(INCLUDE.findall(path.read_text(encoding="utf-8-sig")))
             & headers.keys() for key, path in headers.items()}
    cbs = {key for key in headers if key.startswith("rgn/motion/control/cbs/")}
    production = reachable((ROOT / "native/src").rglob("*.cpp"), graph) & cbs
    consumers = reachable([
        *(ROOT / "native/tests").rglob("*.cpp"),
        *(ROOT / "native/tests").rglob("*.h"),
        *(ROOT / "native/tools").rglob("*.cpp"),
        *(ROOT / "tools/editor").rglob("*.cpp")], graph) & cbs
    groups = {"private_cbs": cbs,
              "search_and_retention": {key for key in cbs if "/cbs/search/" in key},
              "production_lexically_reachable": production,
              "test_tool_only_lexically": consumers - production,
              "not_reached_by_selected_roots": cbs - production - consumers}
    upstream_headers = [path for path in (reference / "inc").iterdir()
                        if path.suffix in (".h", ".hpp")]
    upstream_sources = list((reference / "src").glob("*.cpp"))
    return {
        "date": "2026-10-09", "rgn_revision": revision(ROOT),
        "eecbs_revision": revision(reference),
        "rgn": {name: group([headers[key] for key in keys], ROOT)
                for name, keys in groups.items()},
        "eecbs": {"inc": group(upstream_headers, reference),
                  "src": group(upstream_sources, reference),
                  "documentation": group([reference / "README.md", reference / "license.md",
                                           reference / "CMakeLists.txt"], reference)},
        "limits": ["Line counts include comments and blank lines; scopes differ.",
                   "RGN shared services, public API and scheduler are outside private_cbs.",
                   "Lexical includes are an upper bound, without preprocessing/instantiation.",
                   "Unreached headers require full CMake/CI/script/import/docs discovery before removal.",
                   "No solver execution, CPU/RSS measurement or architectural certification."]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference", type=Path,
                        default=ROOT / "build/references/eecbs-20261009")
    parser.add_argument("--output", type=Path,
                        default=Path(__file__).with_name("inventory.json"))
    args = parser.parse_args()
    receipt = audit(args.reference.resolve())
    args.output.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({family: {name: {key: values[key] for key in ("files", "lines")}
                              for name, values in receipt[family].items()}
                      for family in ("rgn", "eecbs")}, indent=2))


if __name__ == "__main__":
    main()
