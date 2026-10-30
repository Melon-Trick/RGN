"""Audit explicit departure windows and preserve legacy short-window refusals."""
import argparse
import json
from pathlib import Path
import tempfile

from arrival_subregions import fixture
from crowd_matrix import run


def execute(executable, output, name, scene, order="forward", transform="identity", *,
            expected_step, expect_arrival=True):
    row = run(executable, output, name, order, transform,
              source_scene=scene, original_regions=scene)
    data = json.loads((output / name / "report.json").read_text(encoding="utf-8"))
    reservations = data["reservations"]
    expected_window = scene["reservations"]["maximum_delay_steps"] * expected_step
    row["configuration_passed"] = (
        reservations["delay_step_seconds"] == expected_step
        and reservations["configured_maximum_delay_seconds"] == expected_window
        and data["scene"]["reservations"]["delay_step_seconds"] == expected_step)
    row["expected_outcome"] = "arrival" if expect_arrival else "noPath"
    row["catalog_status"] = reservations["catalog_result"]["status"]
    outcome = row["passed"] if expect_arrival else (
        row["arrived"] == 0 and row["catalog_status"] == 2
        and not row["navigation_passed"])
    row["contract_passed"] = outcome and row["configuration_passed"] and row["safety_passed"]
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    executable = args.executable.resolve()
    rows = []
    for topology in ("doorway64", "island64", "counterflow64"):
        for transform in ("identity", "quarter-turn"):
            for order in ("forward", "reverse", "shuffle-19"):
                scene = fixture(topology, 8)
                scene["editor_schema"] = 4
                scene["reservations"]["delay_step_seconds"] = .05
                name = f"explicit-{topology}-{transform}-{order}"
                rows.append(execute(executable, output, name, scene, order, transform,
                                    expected_step=.05))
    legacy = fixture("island64", 8)
    # IEEE binary32 1/60 is the historical Studio simulation clock, promoted to double.
    legacy_step = 0.01666666753590107
    rows.append(execute(executable, output, "legacy-short-window", legacy,
                        expected_step=legacy_step, expect_arrival=False))
    short = fixture("island64", 8)
    short["editor_schema"] = 4
    short["reservations"]["delay_step_seconds"] = .01
    rows.append(execute(executable, output, "explicit-short-window", short,
                        expected_step=.01, expect_arrival=False))
    (output / "summary.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
    for row in rows:
        print(row["case"], row["expected_outcome"], row["contract_passed"], flush=True)
    return 0 if all(row["contract_passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
