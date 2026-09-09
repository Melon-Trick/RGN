"""Run native assertions and publish fresh captures/images only after successful rendering."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile


CAPTURES = [f"{name}{suffix}.json" for name in ("wall", "margin")
            for suffix in ("", *(f"-{index}" for index in range(6)))]
IMAGES = [f"obstacle-{name}.png" for name in ("cycle", "margin", "3d")]
ARTIFACTS = [*CAPTURES, *IMAGES, "motion-loop.json", "motion-loop.png", "environment.json"]


def run(executable, trajectory_executable, output, configuration):
    output.mkdir(parents=True, exist_ok=True)
    # Invalidate the previous run first. Only this runner's named files are removed.
    for name in ["complete.json", *ARTIFACTS]:
        (output / name).unlink(missing_ok=True)
    system = "WSL" if "microsoft" in platform.release().lower() else platform.system()
    machine = platform.machine()
    architecture = {"aarch64": "ARM64", "arm64": "ARM64", "amd64": "x86_64"}.get(
        machine.lower(), machine)
    environment = {
        "label": f"{configuration or 'Configuration inconnue'} · {system} {architecture}",
        "configuration": configuration,
        "system": system,
        "architecture": architecture,
        "captured_at": datetime.now(timezone.utc).isoformat(),
    }
    # A failed test or renderer leaves no published images from an earlier run.
    with tempfile.TemporaryDirectory(prefix=".obstacle-evidence-", dir=output) as temporary:
        stage = Path(temporary)
        subprocess.run([str(executable), str(stage)], check=True, timeout=90)
        subprocess.run([str(trajectory_executable), str(stage / "motion-loop.json")], check=True, timeout=90)
        (stage / "environment.json").write_text(json.dumps(environment, ensure_ascii=False), encoding="utf-8")
        subprocess.run([sys.executable, str(Path(__file__).with_name("render_obstacle_evidence.py")),
                        str(stage), str(stage)], check=True, timeout=90)
        subprocess.run([sys.executable, str(Path(__file__).with_name("render_motion_loop_evidence.py")),
                        str(stage), str(stage / "motion-loop.png")], check=True, timeout=90)
        for name in ARTIFACTS:
            if not (stage / name).is_file() or (stage / name).stat().st_size == 0:
                raise RuntimeError(f"Missing or empty visual artifact: {name}")
        for name in ARTIFACTS:
            os.replace(stage / name, output / name)
        # Consumers must require this marker, published after every artifact.
        (stage / "complete.json").write_text(json.dumps({
            "artifacts": ARTIFACTS, "environment": environment,
        }, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        os.replace(stage / "complete.json", output / "complete.json")
    print(f"Native assertions passed; 12 obstacle captures, loop progression and 4 images: {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--trajectory-executable", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--configuration", required=True)
    args = parser.parse_args()
    run(args.executable.resolve(), args.trajectory_executable.resolve(), args.output.resolve(), args.configuration)
