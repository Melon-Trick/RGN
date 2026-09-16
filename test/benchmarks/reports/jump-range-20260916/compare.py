"""Replay the unchanged benchmark policy when the reference has a known editor failure."""

import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "tools/test"))
from regression.cmake import cache, manifest, protected_files
from regression.core import Report, digest
from regression.timing import environment, measure_benchmark


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--resume", type=Path,
                        help="Retain completed measurements from an interrupted report")
    args = parser.parse_args()
    policy = json.loads((ROOT / "tools/test/regression/profiles/native-common.json").read_text())
    report = Report(args.output, scope="benchmarks only; CTest results retained separately",
                    timing_environment=environment(), policy=policy)
    builds = {"reference": args.reference.resolve(), "candidate": args.candidate.resolve()}
    configs = {version: cache(build, policy["build"]) for version, build in builds.items()}
    for key in policy["build"]["equal_cache"]:
        key = key.format(configuration=policy["build"]["configuration"].upper())
        if configs["reference"].get(key) != configs["candidate"].get(key):
            raise ValueError(f"Different compiler/options: {key}")
    sources = {v: Path(c["CMAKE_HOME_DIRECTORY"]) for v, c in configs.items()}
    report.data["source_commits"] = {
        v: report.run(f"revision-{v}", ["git", "-C", source, "rev-parse", "HEAD"], 30).strip()
        for v, source in sources.items()}
    report.data["protected_files"] = {
        name: protected_files(sources, patterns)
        for name, patterns in policy["protected_files"].items()}
    manifests = {version: manifest(build, policy["build"]) for version, build in builds.items()}
    if not manifests["reference"].keys() <= manifests["candidate"].keys():
        raise ValueError("Historical benchmark removed")
    report.data["binaries_sha256"] = {
        v: {name: digest(Path(argv[0])) for name, argv in entries.items()}
        for v, entries in manifests.items()}
    if args.resume:
        previous = json.loads(args.resume.read_text())
        if previous["policy"] != policy or previous["binaries_sha256"] != report.data["binaries_sha256"]:
            raise ValueError("Cannot resume different binaries or measurement policy")
        report.data["resumed_from"] = dict(path=str(args.resume.resolve()), sha256=digest(args.resume))
        report.data["benchmarks"] = {name: entry for name, entry in previous["benchmarks"].items()
                                    if "timing" in entry}
    errors = {}
    for name in manifests["reference"]:
        try:
            entry = report.data.get("benchmarks", {}).get(name)
            if entry is None:
                entry = measure_benchmark(name, {v: entries[name] for v, entries in manifests.items()},
                                          policy["timing"], policy["metrics"], report,
                                          policy["timeouts"]["benchmark"])
            if not entry["timing"]["passed"]:
                errors[name] = entry["timing"]["verdict"]
        except (ValueError, RuntimeError) as error:
            errors[name] = str(error)
        print(name, errors.get(name, "passed"), flush=True)
    report.data.update(errors=errors, passed=not errors)
    report.save()
    return bool(errors)


if __name__ == "__main__":
    sys.exit(main())
