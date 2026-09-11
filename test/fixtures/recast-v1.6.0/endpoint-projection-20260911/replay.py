"""Compile the same endpoint regression against both builds and render native captures."""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys


def main():
    root = Path(__file__).resolve().parents[4]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference-source", type=Path, required=True)
    parser.add_argument("--reference-build", type=Path, required=True)
    parser.add_argument("--candidate-build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--compiler", default="c++")
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    results = {}
    for name, source, build, expected in (
            ("before", args.reference_source.resolve(), args.reference_build.resolve(), 1),
            ("after", root, args.candidate_build.resolve(), 0)):
        cache = (build / "CMakeCache.txt").read_text()
        if "CMAKE_BUILD_TYPE:STRING=Release\n" not in cache:
            raise ValueError(f"Expected a Release build: {build}")
        library = build / "native/libbeyond_the_stars_native.a"
        executable = out / name
        command = [args.compiler, "-std=c++20", "-O3", "-DNDEBUG",
                   "-DBEYONDTHESTARS_HAS_GROUND=1", "-DBEYONDTHESTARS_HAS_AVOIDANCE=1",
                   f"-I{source / 'native/include'}", f"-I{root / 'native/tests'}",
                   str(root / "native/tests/ground_streaming_tests.cpp"), str(library),
                   "-ldl", "-pthread", "-o", str(executable)]
        with (out / f"{name}-compile.log").open("w") as log:
            subprocess.run(command, cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
        capture = out / f"{name}.json"
        with (out / f"{name}.log").open("w") as log:
            run = subprocess.run([executable, capture], cwd=root, stdout=log,
                                 stderr=subprocess.STDOUT, timeout=120)
        results[name] = {"compile": command, "exit_code": run.returncode,
                         "expected_exit_code": expected,
                         "library_sha256": hashlib.sha256(library.read_bytes()).hexdigest()}
        (out / "validation.json").write_text(json.dumps(results, indent=2) + "\n")
        if run.returncode != expected:
            raise RuntimeError(f"Unexpected {name} result; inspect {out / (name + '.log')}")
        data = json.loads(capture.read_text())
        if data["reference"]["points"] or bool(data["streamed"]["points"]) != (name == "before"):
            raise ValueError(f"Unexpected native endpoint capture: {capture}")
        title = ("Avant · faux succès à l'étage inférieur" if name == "before"
                 else "Après · aucun trajet entre les deux étages")
        subprocess.run([sys.executable, root / "tools/visualization/render_ground_evidence.py",
                        capture, out / f"{name}.png", "--title", title,
                        "--context", "Release · WSL ARM64"], cwd=root, check=True)
    print(f"Before fails, after passes; native images: {out}")


if __name__ == "__main__":
    main()
