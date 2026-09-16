"""Replay the new contracts against pre-fix implementations without changing owned sources."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[4]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--revision", default="3090eb1f")
    args = parser.parse_args()
    candidate, reference, output = (p.resolve() for p in
                                    (args.candidate, args.reference, args.output))
    output.mkdir(parents=True, exist_ok=False)
    results = {}

    def run(name, command, expected=0, cwd=ROOT):
        result = subprocess.run([str(x) for x in command], cwd=cwd,
                                capture_output=True, text=True, timeout=180)
        (output / (name + ".log")).write_text(result.stdout + result.stderr)
        results[name] = dict(command=[str(x) for x in command], exit_code=result.returncode,
                             expected=expected)
        if result.returncode != expected:
            raise RuntimeError(f"{name}: {result.returncode}, expected {expected}")

    # C keeps its ABI; the previous DLL must reject the new contract assertions.
    old_c = output / "old-c"
    old_c.mkdir()
    probe = candidate / "native/tests/beyond-the-stars.c-api-volume-corridor.exe"
    shutil.copy2(probe, old_c / probe.name)
    library = reference / "native/libbeyond_the_stars_c.dll"
    shutil.copy2(library, old_c / library.name)
    run("old-corridor", [old_c / probe.name], expected=1)

    # C++ is not an ABI: compile the old frame implementation with CURRENT headers,
    # then resolve its symbols before the current archive. No mixed struct layouts.
    file = "native/src/engine/world/navigation_reference_frame_system.cpp"
    old_source = subprocess.check_output(["git", "show", f"{args.revision}:{file}"], cwd=ROOT)
    source = output / "reference_frames.cpp"
    source.write_bytes(old_source)
    compiler = ROOT / "build/toolchains/llvm-mingw-20260826-ucrt-aarch64/bin/aarch64-w64-mingw32-clang++.exe"
    obj = output / "reference_frames.obj"
    run("compile-old-frames", [compiler, "-std=c++20", "-O3", "-DNDEBUG",
        "-DNOMINMAX", "-I" + str(ROOT / "native/include"),
        "-I" + str(ROOT / "native/internal"), "-c", source, "-o", obj])
    exe = output / "old-frames.exe"
    run("link-old-frames", [compiler, "-O3", "-static", "-static-libgcc", "-static-libstdc++",
        candidate / "native/tests/CMakeFiles/beyond-the-stars.corridor-geometry.dir/corridor_geometry_tests.cpp.obj",
        obj, "-o", exe, candidate / "native/libbeyond_the_stars_native.a",
        candidate / "native/tests/libbeyond_the_stars_test_support.a",
        candidate / "native/libbeyond_the_stars_native.a", "-lpthread"])
    run("old-frames", [exe], expected=1)
    results["reference"] = dict(revision=args.revision,
        source_sha256=hashlib.sha256(old_source).hexdigest(),
        library_sha256=hashlib.sha256(library.read_bytes()).hexdigest())
    (output / "summary.json").write_text(json.dumps(results, indent=2) + "\n")
    print("Both pre-fix implementations fail the retained contracts as expected")


if __name__ == "__main__":
    main()
