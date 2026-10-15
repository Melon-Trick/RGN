"""Deterministic, editable Studio scenes for independent crowd arrangements."""
import copy
import gzip
import json
import math
from pathlib import Path


def configure(scene, count=None, traffic=False):
    """Vary population and explicit traffic consumers without changing their budgets."""
    result = copy.deepcopy(scene)
    if count is not None:
        actors = result["actors"]
        if count < 1 or count > len(actors):
            raise ValueError("population must fit the authored scene")
        indices = ([0] if count == 1 else
                   [round(i * (len(actors) - 1) / (count - 1)) for i in range(count)])
        result["actors"] = [actors[i] for i in indices]
        result["name"] += f" · {count} participants"
    if traffic:
        result["traffic"]["enabled"] = True
        for value in result["actors"]:
            value["traffic_routing"] = copy.deepcopy(result["traffic"]["group_routing"])
            value["traffic_routing"]["enabled"] = True
        result["name"] += " · congestion active"
    return result


def separate_targets(scene):
    """Author distinct grid goals inside the original regions, with explicit point precision.

    This changes the fixture's requests; it is not a native parking allocator.
    Geometry orders the assignments before any test permutation or rigid transform.
    """
    result = copy.deepcopy(scene)
    groups = {}
    for index, value in enumerate(result["actors"]):
        groups.setdefault(tuple(value["goal"]), []).append(index)
    for goal, indices in groups.items():
        pitch = 2 * max(result["actors"][i]["profile"]["radius"]
                        + result["reservations"]["tracking_margin"] for i in indices)
        columns = math.ceil(math.sqrt(len(indices)))
        rows = math.ceil(len(indices) / columns)
        slots = [[goal[0] + (i % columns - (columns - 1) / 2) * pitch,
                  goal[1] + (i // columns - (rows - 1) / 2) * pitch, goal[2]]
                 for i in range(len(indices))]
        ordered = sorted(indices, key=lambda i: (result["actors"][i]["start"][1],
                                                result["actors"][i]["start"][0]))
        slots.sort(key=lambda point: (point[1], point[0]))
        for index, slot in zip(ordered, slots):
            value = result["actors"][index]
            precision = value["controller"]["waypointTolerance"]
            if math.dist(slot, goal) + precision > value["controller"]["arrivalTolerance"]:
                raise ValueError("authored target grid does not fit the arrival region")
            value["goal"] = slot
            value["controller"]["arrivalTolerance"] = precision
    result["name"] += " · cibles distinctes"
    return result


def base():
    fixture = Path(__file__).with_name("fixtures") / "crowd128-stopping.json.gz"
    scene = json.loads(gzip.decompress(fixture.read_bytes()))
    scene["actors"] = [scene["actors"][0]]
    return scene


def actor(template, index, start, goal, arrival):
    value = copy.deepcopy(template)
    value.update(name=f"Agent {index + 1}", start=list(start), goal=list(goal))
    value["controller"]["arrivalTolerance"] = arrival
    return value


def radial(scene, count, axes, arrival, center=(0, 0), mixed=False, flight=False):
    template = scene["actors"][0]
    actors = []
    for index in range(count):
        angle = 2 * math.pi * index / count
        z = 5 + (2 * math.sin(3 * angle) if flight else 0) if flight else 0
        value = actor(template, index,
                      (center[0] + axes[0] * math.cos(angle), center[1] + axes[1] * math.sin(angle), z),
                      (*center, 5 if flight else 0), arrival)
        if mixed:
            radius = (.22, .28, .34)[index % 3]
            speed = (1.5, 2.25, 3.)[index % 3]
            value.update(radius=radius, speed=speed)
            value["profile"].update(radius=radius, height=2 * radius, maximumSpeed=speed)
        if flight:
            value["navigation_domain"] = "volume"
            value["profile"]["domains"] = [7321773233912512452]
        actors.append(value)
    scene["actors"] = actors
    if flight:
        scene["voxel_size"] = 2.


def lanes(scene, count, counterflow=False):
    template = scene["actors"][0]
    actors = []
    for index in range(count):
        group = index % 2 if counterflow else 0
        slot = index // 2 if counterflow else index
        sign = -1 if group else 1
        start = (sign * (-22 + (slot // 8) * 1.4), (slot % 8 - 3.5) * 1.25, 0)
        actors.append(actor(template, index, start, (sign * 17, 0, 0), 5.))
    scene["actors"] = actors


def terrain_cut(scene, rectangle):
    x0, y0, x1, y1 = rectangle
    scene["triangles"] = [triangle for triangle in scene["triangles"]
                          if not (x0 < sum(p[0] for p in triangle) / 3 < x1
                                  and y0 < sum(p[1] for p in triangle) / 3 < y1)]


def ring64(scene):
    radial(scene, 64, (16, 16), 6)


def ellipse128(scene):
    radial(scene, 128, (25, 15), 10)


def mixed128(scene):
    radial(scene, 128, (20, 20), 10, mixed=True)


def translated96(scene):
    radial(scene, 96, (16, 16), 8, center=(8, -7))


def two_goals128(scene):
    template = scene["actors"][0]
    groups = []
    for center in (-14, 14):
        local = {"actors": [template]}
        radial(local, 64, (11, 11), 5, center=(center, 0))
        groups.extend(local["actors"])
    for index, value in enumerate(groups):
        value["name"] = f"Agent {index + 1}"
    scene["actors"] = groups


def doorway64(scene):
    lanes(scene, 64)
    terrain_cut(scene, (-3, -33, 3, -3))
    terrain_cut(scene, (-3, 3, 3, 33))


def island64(scene):
    lanes(scene, 64)
    terrain_cut(scene, (-4, -3, 4, 3))


def counterflow64(scene):
    lanes(scene, 64, counterflow=True)


def flight64(scene):
    radial(scene, 64, (18, 18), 6, flight=True)


SCENARIOS = {
    "ring64": ("Cercle · 64 agents", ring64),
    "ellipse128": ("Ellipse · 128 agents", ellipse128),
    "mixed128": ("Corps et vitesses mixtes · 128", mixed128),
    "translated96": ("Destination décentrée · 96", translated96),
    "two-goals128": ("Deux destinations · 128", two_goals128),
    "doorway64": ("Passage de 6 m · 64", doorway64),
    "island64": ("Contournement du vide · 64", island64),
    "counterflow64": ("Flux opposés · 64", counterflow64),
    "flight64": ("Vol, altitudes variées · 64", flight64),
}


def generate(name):
    title, build = SCENARIOS[name]
    scene = base()
    build(scene)
    scene["name"] = title
    # Keep the original 128-agent budgets, timestep and stall timeout in every case.
    return scene


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case", choices=SCENARIOS, action="append")
    arguments = parser.parse_args()
    arguments.output.mkdir(parents=True, exist_ok=True)
    for name in arguments.case or SCENARIOS:
        path = arguments.output / (name + ".json")
        with path.open("x", encoding="utf-8") as stream:
            json.dump(generate(name), stream, separators=(",", ":"))
        print(path)
