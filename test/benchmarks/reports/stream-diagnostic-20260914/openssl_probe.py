"""Observe clocks with the installed OpenSSL speed workload, without parallel options."""

import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "tools/test"))
from regression.core import digest
from regression.telemetry import ProcessResourceReport
from regression.timing import environment

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--output", type=Path, required=True)
args = parser.parse_args()
report = ProcessResourceReport(args.output, purpose="external-clock-observation", timing_environment=environment())
binary = Path("/usr/bin/openssl")
report.data["binary_sha256"] = digest(binary)
report.data["version"] = report.run("version", [binary, "version"], 10).strip()
for name, options in (("elapsed", ["-elapsed"]), ("cpu", [])):
    report.run(name, [binary, "speed", "-seconds", "3", "-bytes", "16384", *options, "sha256"], 60)
    stage = report.data["stages"][-1]
    cpu = sum(stage["process_resources"][key] for key in ("user_cpu_ms", "system_cpu_ms"))
    stage["cpu_over_elapsed_ratio"] = cpu / stage["elapsed_ms"]
report.data["experiment_completed"] = True
# Completion is not a claim that these clocks are consistent or that performance passed.
report.save()
