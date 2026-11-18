"""Opt-in desktop regression: real GPU/window, explicit fresh output directory."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


def check_profile(directory, samples):
    metrics = re.findall(
        rf"^RGN Studio frame profile metric=(\w+) samples={samples} median_ms=(\d+\.\d+) p95_ms=(\d+\.\d+)$",
        (directory / "run.log").read_text(encoding="utf-8"), re.MULTILINE)
    assert len(metrics) == 4 and {name for name, _, _ in metrics} == {
        "cadence", "update", "render", "submit"}, metrics
    assert all(0 <= float(median) <= float(p95) for _, median, p95 in metrics)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--timeout", type=float, default=30)
    args = parser.parse_args()
    executable = args.executable.resolve(strict=True)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    results = []

    def run(name, options, expected, prepare=None):
        directory = output / name
        directory.mkdir()
        if prepare:
            prepare(directory)
        result = subprocess.run([str(executable), *options], cwd=directory,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                text=True, encoding="utf-8", errors="replace",
                                timeout=args.timeout)
        (directory / "run.log").write_text(result.stdout, encoding="utf-8")
        results.append({"case": name, "arguments": options, "exit": result.returncode})
        assert result.returncode == expected, (name, result.returncode, result.stdout)
        if expected == 0:
            frames = options[options.index("--frames") + 1]
            assert f"RGN Studio: frames={frames}" in result.stdout, result.stdout
        return directory

    directory = run("no-persistent-io", ["--frames", "5"], 0)
    assert {p.name for p in directory.iterdir()} == {"run.log"}
    assert "frame profile" not in (directory / "run.log").read_text(encoding="utf-8")
    directory = run("frame-profile", ["--frames", "8", "--frame-profile", "5"], 0)
    check_profile(directory, 5)
    assert {p.name for p in directory.iterdir()} == {"run.log"}
    for name, width, height, font, share in (("compact", 800, 500, 14, 0.3),
                                           ("large", 1200, 700, 18, 0.27)):
        options = ["--width", str(width), "--height", str(height),
                   "--font-size", str(font), "--inspector-share", str(share),
                   "--yaw", str(-.8 if name == "compact" else 1.15),
                   "--pitch", str(.6 if name == "compact" else .7),
                   "--frames", "5", "--capture", "frame.ppm"]
        if name == "compact":
            options += ["--frame-profile", "3"]
        directory = run(name, options, 0)
        if name == "compact":
            check_profile(directory, 3)
        with (directory / "frame.ppm").open("rb") as capture:
            assert capture.readline() == b"P6\n"
            dimensions = capture.readline().split()
            assert len(dimensions) == 2 and all(int(value) > 0 for value in dimensions)
            assert capture.readline() == b"255\n"
            assert len(capture.read()) == int(dimensions[0]) * int(dimensions[1]) * 3
        assert {p.name for p in directory.iterdir()} == {"run.log", "frame.ppm"}
    directory = run("small-capture-budget", ["--frames", "3", "--capture", "frame.ppm",
                                            "--capture-bytes", "1"], 1)
    assert not (directory / "frame.ppm").exists()
    for name, option in (("target-limit", "--target-bytes"),
                         ("vertex-limit", "--render-vertices"),
                         ("command-limit", "--render-commands")):
        directory = run(name, ["--frames", "3", option, "1"], 1)
        assert {p.name for p in directory.iterdir()} == {"run.log"}
    run("invalid-arguments", ["--width", "-1"], 1)
    directory = run("existing-output", ["--frames", "3", "--capture", "keep.ppm"], 1,
                    lambda path: (path / "keep.ppm").write_bytes(b"caller-owned"))
    assert (directory / "keep.ppm").read_bytes() == b"caller-owned"
    directory = run("missing-parent", ["--frames", "3", "--capture", "absent/frame.ppm"], 1)
    assert not (directory / "absent").exists()
    (output / "summary.json").write_text(json.dumps({
        "executable_sha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
        "cases": results, "categories_passed": 6,
        "scope": "desktop lifecycle, frame profiling, two 3D layouts/cameras, no implicit IO, capture and viewport limits, honest refusals"
    }, indent=2) + "\n", encoding="utf-8")
    print("PASS 6 desktop categories / 11 processes; captures require visual inspection")


if __name__ == "__main__":
    main()
