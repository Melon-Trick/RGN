"""Replay new Studio combinations; each generated scene remains editable in the GUI."""
import argparse
import copy
import json
from pathlib import Path
import subprocess
import tempfile

from crowd_transform import quarter_turn
from formation_routing import replay, scenario


def variants(gpu=False, obstacles=False, domain="all"):
    strategies = [("lpa-field", 0, True, 0), ("dstar-route", 1, False, 0),
                  ("bellman-field", 2, True, 0)]
    if gpu:
        strategies = [("vulkan-field", 2, True, 1)]
    for flight in (False, True):
        if domain != "all" and flight != (domain == "volume"):
            continue
        for count in ((3,) if obstacles else (3, 5)):
            for label, algorithm, flow, backend in strategies:
                for reverse in (False, True):
                    name = f"{'volume' if flight else 'ground'}-{count}-{label}-{reverse}"
                    scene = scenario(count, flight, algorithm, flow, mixed=count == 5,
                                     reverse=reverse)
                    scene["name"] = name
                    for i, agent in enumerate(scene["actors"]):
                        agent["incremental"]["computeBackend"] = backend
                        if algorithm == 2:
                            # Same full-field allowance as the existing CPU/GPU Studio corpus.
                            agent["incremental"]["maximumExpansions"] = 2_000_000
                            agent["query"]["search"]["maximumExpandedNodes"] = 2_000_000
                        if count == 5:
                            radius = (.22, .28, .34)[i % 3]
                            agent["radius"] = agent["profile"]["radius"] = radius
                            agent["profile"]["height"] = 2 * radius
                            agent["profile"].update(maximumAcceleration=6 + i,
                                                      maximumDeceleration=10 + i,
                                                      maximumJerk=32 + 8 * i)
                    scene["traffic"]["enabled"] = True
                    if obstacles:
                        scene["reservations"]["route_catalog"]["enabled"] = True
                        # A vertical wall blocks the centre lane in both domains.
                        # It is transformed with the terrain, before native rebuild.
                        corners = [[0, -1, 0], [0, 1, 0], [0, 1, 7], [0, -1, 7]]
                        scene["triangles"].extend([[corners[i] for i in indices]
                                                   for indices in ((0, 1, 2), (0, 2, 3))])
                        name += "-wall"
                        scene["name"] = name
                    if reverse:
                        scene = quarter_turn(scene)
                        scene["actors"].reverse()
                    yield name, scene


def verify_consumers(report, scene):
    data = json.loads(report.read_text(encoding="utf-8"))
    traffic = data["traffic"]
    assert traffic["enabled"] and traffic["collections"] > 1, traffic
    assert len(traffic["observations"]) == len(scene["actors"]), traffic
    for actor, config in zip(data["agents"], scene["actors"]):
        incremental = actor["incremental"]
        assert incremental["settings"] == config["incremental"], incremental
        assert incremental["flow"] == config["incrementalFlow"], incremental
        if config["incremental"]["useFineGraph"]:
            assert incremental["nodes"] > 0 and incremental["status"] == 0, incremental
        else:
            # Ordinary queries do not create a retained solver or a field. Inactive
            # metadata must not be mistaken for a failed ordinary navigation query.
            assert incremental["nodes"] == 0 and incremental["portals"] == 0, incremental


def physical_variants():
    """Vary body envelopes, obstacle width and input ordering independently."""
    for base_name, base in variants(False, True):
        if "lpa-field" not in base_name:
            continue
        for mode in ("mixed", "wider", "order"):
            scene = copy.deepcopy(base)
            if mode == "mixed":
                for i, actor in enumerate(scene["actors"]):
                    radius, speed = (.23, .27, .32)[i], (2.2, 2.7, 3.)[i]
                    actor.update(radius=radius, speed=speed)
                    actor["profile"].update(radius=radius, height=radius * 2,
                                              maximumSpeed=speed)
            elif mode == "wider":
                # The final two triangles are the wall. Its tangent rotates with the scene.
                axis = 0 if "True" in base_name else 1
                center = 48 if axis == 0 else 0
                for triangle in scene["triangles"][-2:]:
                    for point in triangle:
                        point[axis] = center + (point[axis] - center) * 1.4
            else:
                scene["actors"] = scene["actors"][1:] + scene["actors"][:1]
            yield base_name + "-" + mode, scene


def large_catalog_variants():
    for reverse in (False, True):
        scene = scenario(12, True, 0, True, reverse=reverse)
        scene["formation"]["settings"]["columns"] = 6
        scene["reservations"]["route_catalog"]["enabled"] = True
        yield f"catalog-12-volume-{reverse}", scene


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--gpu", action="store_true", help="Require the hardware Vulkan backend")
    parser.add_argument("--obstacles", action="store_true", help="Add a wall across the centre lane")
    parser.add_argument("--domain", choices=("all", "ground", "volume"), default="all")
    parser.add_argument("--physical-variants", action="store_true")
    parser.add_argument("--large-catalog", action="store_true")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output))
    results = []
    scenes = physical_variants() if args.physical_variants else variants(args.gpu, args.obstacles, args.domain)
    if args.large_catalog:
        scenes = large_catalog_variants()
    for name, scene in scenes:
        work = output / name
        try:
            result = replay(args.executable.resolve(), work, name, scene)
            if not args.large_catalog:
                verify_consumers(work / "report.json", scene)
            result["passed"] = True
        except (AssertionError, subprocess.TimeoutExpired, OSError, ValueError, KeyError) as error:
            summary = work / "summary.json"
            result = json.loads(summary.read_text(encoding="utf-8")) if summary.exists() else {"name": name}
            result.update(passed=False, error=str(error))
        results.append(result)
        (output / "summary.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
        print(name, result["passed"], result.get("arrived"), flush=True)
    return 0 if all(result["passed"] for result in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
