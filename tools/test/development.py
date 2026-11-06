"""Explicit, bounded feedback while RGN's replacement architecture is being designed."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
REPORT = ROOT / "test/benchmarks/reports/refoundation-20261103/retirement.json"
DOCUMENTS = ["README.md", "AGENTS.md", "remaining.md", "objectif.md", "docs/developpement.md",
             "docs/architecture.md",
             "docs/build.md",
             "docs/studio.md",
             "docs/navigation.md",
             "docs/kernel.md",
             "cahier_des_charges.md", "third_party.md",
             "docs/research/refoundation_sources.md", "reference/studio/README.md",
             "test/fixtures/README.md", "test/benchmarks/README.md", "tools/profiling/README.md",
             "tools/test/DEVELOPMENT.md",
             "test/benchmarks/reports/refoundation-20261103/README.md"]
REFERENCE_NOTES = {"reference/studio/README.md", "test/fixtures/README.md"}


def normalized(data):
    if b"\0" not in data:
        try:
            data.decode("utf-8")
        except UnicodeDecodeError:
            pass
        else:
            return data.replace(b"\r\n", b"\n")
    return data


def retirement():
    for name in ("modules/rgn-engine", "config",
                 "test/lab", "test/runtime", "test/benchmarks/src"):
        assert not (ROOT / name).exists(), f"Old implementation still present: {name}"
    assert (ROOT / "docs/edgn/steering.txt").is_file(), "Missing user steering input"


def entrypoints():
    for name in ("reference/studio/CMakeLists.txt", "reference/studio/build.gradle",
                 "reference/studio/run.ps1", "reference/studio/run.sh",
                 "tools/profiling/run_flamegraphs.sh", "tools/profiling/run_flamegraphs.ps1"):
        assert not (ROOT / name).exists(), f"Retired product entry point: {name}"
    workflows = sorted(p.name for p in (ROOT / ".github/workflows").glob("*.yml"))
    assert workflows == ["refoundation.yml"], f"Unexpected active workflows: {workflows}"
    for name in ("settings.gradle.kts", "build.gradle.kts", "modules/rgn-kernel/CMakeLists.txt"):
        assert (ROOT / name).is_file(), f"Missing approved foundation: {name}"


def preserved():
    # This frozen reference gate checks retirement only; replace it when approved
    # implementation work supersedes the reference material. An explicitly
    # authorized documentation pruning has its own snapshot; the original
    # retirement manifest is retained unchanged as historical evidence.
    documentation = REPORT.with_name("markdown-cleanup.json")
    snapshot = documentation if documentation.exists() else REPORT
    relocation_file = ROOT / "reference/relocations.json"
    relocations = (json.loads(relocation_file.read_text(encoding="utf-8"))["relocations"]
                   if relocation_file.exists() else [])
    for group in json.loads(snapshot.read_text(encoding="utf-8"))["preserved"]:
        prefix = ROOT / group["path"]
        paths = [(p.relative_to(ROOT).as_posix(), p) for p in prefix.rglob("*") if p.is_file()
                 and "__pycache__" not in p.parts
                 and p.relative_to(ROOT).as_posix() not in REFERENCE_NOTES]
        for move in relocations:
            old = move["from"]
            if not (old == group["path"] or old.startswith(group["path"] + "/")):
                continue
            origin, destination = ROOT / old, (ROOT / move["to"]).resolve()
            assert not origin.exists() and destination.is_relative_to(ROOT), move
            assert destination.exists(), move
            moved = [destination] if destination.is_file() else [p for p in destination.rglob("*") if p.is_file()]
            paths.extend((old if destination.is_file() else old + "/" + p.relative_to(destination).as_posix(), p)
                         for p in moved)
        paths.sort(key=lambda pair: pair[0])
        digest = hashlib.sha256()
        for logical_name, path in paths:
            content = hashlib.sha256(normalized(path.read_bytes())).hexdigest()
            digest.update((logical_name + "\0" + content + "\n").encode("utf-8"))
        assert len(paths) == group["files"], f"Reference file count changed: {prefix}"
        assert digest.hexdigest() == group["sha256_normalized_tree"], f"Reference content changed: {prefix}"


def documents():
    for name in DOCUMENTS:
        path = ROOT / name
        text = path.read_text(encoding="utf-8")
        # Code spans and backtick-fenced examples can contain patterns such
        # as [.] followed by a group. Those are literal Markdown, not links.
        text = re.sub(r"(?<!`)(`+)(?!`).*?(?<!`)\1(?!`)", "", text, flags=re.DOTALL)
        for link in re.findall(r"\]\(([^)]+)\)", text):
            if "://" not in link and not link.startswith("#"):
                target = (path.parent / link.split("#")[0]).resolve()
                assert target.is_relative_to(ROOT) and target.exists(), f"Broken link: {name}: {link}"


def grounding():
    backend = ROOT / "modules/rgn-kernel/src/world/ground/recast"
    if backend.exists():
        manifest = json.loads((backend / "manifest.json").read_text(encoding="utf-8"))
        listed = set()
        for item in manifest["files"]:
            name = item["path"]
            assert Path(name).name == name and name not in listed, "Invalid/duplicate backend path"
            listed.add(name)
            assert hashlib.sha256((backend / name).read_bytes()).hexdigest() == item["sha256"], name
        assert {p.name for p in backend.iterdir() if p.is_file()} == listed | {"manifest.json"}
    sources = (ROOT / "docs/research/refoundation_sources.md").read_text(encoding="utf-8")
    proposals = []
    for line in (ROOT / "cahier_des_charges.md").read_text(encoding="utf-8").splitlines():
        if re.match(r"\| P\d+", line):
            ids = set(re.findall(r"S\d+", line))
            works = {"ORCA-RVO2" if value in {"S05", "S06"} else value for value in ids}
            assert len(works) >= 3 and all(f"| {value} |" in sources for value in ids), line
            proposals.append(line.split("|")[1].strip())
    assert proposals and len(proposals) == len(set(proposals)), "Missing or duplicate proposal IDs"
    lock = (ROOT / "tools/profiling/analysis-tools.lock").read_text(encoding="utf-8")
    assert re.search(r"^FlameGraph\|https://github.com/brendangregg/FlameGraph.git\|[^|]+\|[0-9a-f]{40}$",
                     lock, re.MULTILINE), "FlameGraph must remain pinned"


CHECKS = {"retired-implementation": retirement, "approved-foundation-entrypoints": entrypoints,
          "preserved-reference-inputs": preserved, "active-document-links": documents,
          "proposal-grounding-and-flamegraph": grounding}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scope", required=True, choices=("refoundation", "foundation", "profiling-bootstrap"))
    parser.add_argument("--python-test", action="append", default=[])
    parser.add_argument("--plan", action="store_true")
    args = parser.parse_args()
    if args.scope == "profiling-bootstrap":
        if args.python_test != ["test_analysis_bootstrap.py"]:
            parser.error("Select exactly --python-test test_analysis_bootstrap.py")
        command = [sys.executable, str(ROOT / "tools/profiling/test_analysis_bootstrap.py")]
        if args.plan:
            print(json.dumps(command))
            return 0
        if sys.platform != "linux":
            parser.error("Profiling bootstrap contracts require Linux/WSL; a skip is not a pass")
        return subprocess.run(command, cwd=ROOT, check=False).returncode
    if args.python_test:
        parser.error("The refoundation scope runs five structural checks, no Python suite")
    if args.plan:
        print(json.dumps(list(CHECKS)))
        return 0
    for name, check in CHECKS.items():
        check()
        print(f"PASS {name}")
    print("5/5 source foundation checks; no compiled navigation, Studio or performance qualification.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
