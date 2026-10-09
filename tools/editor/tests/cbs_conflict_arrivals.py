"""Guard the three formerly refused bounded Studio return catalogs."""
import argparse
import copy
import json
from pathlib import Path
import tempfile

from crowd_transform import quarter_turn
from formation_routing import replay, scenario


def catalog(variation):
    """Original finite catalog and caps; vary ordering and the complete frame."""
    scene = scenario(24, True, 0, True, reverse=True)
    scene["formation"]["settings"]["columns"] = 6
    scene["reservations"]["route_catalog"]["enabled"] = True
    scene["reservations"]["cbs"].update(search_algorithm="bounded_arrival",
                                         maximum_objective_factor=1.25)
    if variation == "order":
        scene["actors"].reverse()
    elif variation == "transform":
        scene = quarter_turn(scene)
    return scene


def execute(executable, output, variation, search="bounded_arrival", validate_refusal=False):
    scene = catalog(variation)
    scene["reservations"]["cbs"]["search_algorithm"] = search
    caps = copy.deepcopy(scene["reservations"]["cbs"])
    try:
        result = replay(executable, output, search + "-return-" + variation, scene)
    except AssertionError:
        if not validate_refusal:
            raise
        result = json.loads((output / "summary.json").read_text(encoding="utf-8"))
        assert result["navigation"] == "failed" and result["catalog"]["status"] == 4, result
        assert result["arrived"] == 0 and result["safety_passed"], result
        assert result["catalog"]["selected_routes"] == [], result
    report = json.loads((output / "report.json").read_text(encoding="utf-8"))
    consumed = report["reservations"]["cbs"]
    assert consumed == caps, (consumed, caps)
    measured = result["catalog"]
    assert measured["expansions"] <= caps["maximum_expansions"], measured
    assert measured["admitted_nodes"] <= caps["maximum_nodes"], measured
    assert measured["search_bytes"] <= caps["maximum_bytes"], measured
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("variation", choices=("standard", "order", "transform"))
    parser.add_argument("--cbs-search", choices=("bounded_arrival", "estimated_arrival"),
                        default="bounded_arrival")
    parser.add_argument("--validate-budget-refusal", action="store_true",
                        help="Validate a typed, safe refusal separately from an arrival")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="run-", dir=args.output)) / args.variation
    result = execute(args.executable.resolve(), work, args.variation, args.cbs_search,
                     args.validate_budget_refusal)
    print(args.variation, "status", result["catalog"]["status"], "arrived", result["arrived"], "work",
          result["catalog"]["expansions"], flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
