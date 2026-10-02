"""Rigid coordinate variation of the triangle-only crowd fixtures, not a scene editor."""
import copy
from itertools import product


def quarter_turn(scene):
    """Turn the complete fixture 90 degrees about Z, then translate by (48, -24, 0)."""
    if scene.get("objects") or scene["formation"]["enabled"]:
        raise ValueError("crowd transform requires triangle terrain and no formation")
    result = copy.deepcopy(scene)

    def vector(value):
        x, y, z = value
        return [-y, x, z]

    def point(value):
        x, y, z = vector(value)
        return [x + 48, y - 24, z]

    result["triangles"] = [[point(p) for p in triangle] for triangle in scene["triangles"]]
    corners = [point(p) for p in product(*zip(*scene["bounds"]))]
    result["bounds"] = [[reducer(p[axis] for p in corners) for axis in range(3)]
                        for reducer in (min, max)]
    for actor in result["actors"]:
        for key in ("start", "goal"):
            actor[key] = point(actor[key])
        behavior = actor["behavior"]
        behavior["center"] = point(behavior["center"])
        behavior["points"] = [point(p) for p in behavior["points"]]
        dynamics = actor["dynamics"]
        for key in ("forward", "up"):
            dynamics[key] = vector(dynamics[key])
        for key in ("gravity", "surfaceNormal"):
            dynamics["environment"][key] = vector(dynamics["environment"][key])
        constraints = actor["query"]["kinematic"]
        for key in ("initialDirection", "goalDirection"):
            constraints[key] = vector(constraints[key])
    result["formation"]["origin"] = point(result["formation"]["origin"])
    for key in ("forward", "up"):
        result["formation"][key] = vector(result["formation"][key])
    result["name"] += " · rotation 90°, translation (48, −24)"
    return result
