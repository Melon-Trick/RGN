"""Exercise native arrival subregions without rewriting the actors' requested goals."""
import argparse
import json
from pathlib import Path
import tempfile

from crowd_matrix import run
from crowd_scenarios import configure, generate


def fixture(name, count):
    scene = configure(generate(name), count)
    reservation = scene["reservations"]
    reservation.update(enabled=True, delay_departure=True, algorithm="cbs")
    reservation["route_catalog"].update(enabled=True, algorithm="arrival_subregions")
    reservation["cbs"].update(search_algorithm="bounded_arrival", maximum_objective_factor=1.25,
                              budget_mode="time_and_memory", maximum_seconds=1.,
                              maximum_expansions=0, maximum_nodes=0)
    return scene


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--diagnostic", action="store_true", help="Retain all populations, including known refusals")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    rows = []
    single = fixture("doorway64", 1)
    row = run(args.executable.resolve(), output, "single-precision", source_scene=single,
              original_regions=single)
    data = json.loads((output / "single-precision" / "report.json").read_text(encoding="utf-8"))
    row["distinct_execution_regions"] = data["reservations"]["catalog_result"]["prepared_routes"] == 2
    row["passed"] &= row["distinct_execution_regions"]
    rows.append(row)
    for count in ((4, 8, 16) if args.diagnostic else (4,)):
        for name in ("doorway64", "island64", "counterflow64"):
            for transform in ("identity", "quarter-turn"):
                for order in ("forward", "reverse", "shuffle-19"):
                    key = f"{count}-{name}-{transform}-{order}"
                    scene = fixture(name, count)
                    row = run(args.executable.resolve(), output, key, order, transform,
                              source_scene=scene, original_regions=scene)
                    rows.append(row)
                    (output / "summary.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
                    print(key, row.get("arrived"), row["passed"], flush=True)
    return 0 if all(row["passed"] for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
