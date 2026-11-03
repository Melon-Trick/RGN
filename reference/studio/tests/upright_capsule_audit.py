"""Exact pair audit for equal upright walking capsules on a flat Ground fixture.

All vertical axis segments must overlap throughout the recorded linear steps.
Their distance is then exactly XY distance, so the existing independent swept
sphere audit applies after projection. Reject unsupported bodies/frames before
projection; this is not an oracle for tilted, mixed or vertically disjoint bodies.
Native body samples and measured kinematics remain checked by the shared audit.
"""
import copy
import math

from crowd_audit import audit


def refused(reason):
    return {"safety_passed": False, "audit_supported": False, "errors": [reason]}


def upright_capsule_audit(data, scene):
    configs, agents, steps = scene["actors"], data["agents"], data["steps"]
    if not configs or len(agents) != len(configs) or steps < 0:
        return refused("missing capsule observations")
    radius = configs[0]["profile"]["radius"]
    height = configs[0]["profile"]["height"]
    if not all(math.isfinite(value) for value in (radius, height)) or radius <= 0 or height < 2 * radius:
        return refused("capsule dimensions must be finite and admit an upright axis")
    for config in configs:
        profile, dynamics = config["profile"], config["dynamics"]
        environment = dynamics["environment"]
        if (config.get("body", 0) != 0 or config["navigation_domain"] != "ground"
                or profile["radius"] != radius or profile["height"] != height
                or dynamics["kind"] != 0 or dynamics["up"] != [0, 0, 1]
                or dynamics.get("actionMotion", False) or dynamics.get("modelName", "")
                or not environment["grounded"] or environment["surfaceNormal"] != [0, 0, 1]):
            return refused("audit requires equal upright built-in walking Ground capsules")
    terrain = [point for triangle in scene["triangles"] for point in triangle]
    if not terrain or any(point[2] != terrain[0][2] for point in terrain):
        return refused("audit requires a flat Ground fixture")
    if any(len(agent["trail"]) != steps + 1 for agent in agents):
        return refused("missing capsule step observations")
    points = [point for agent in agents for point in agent["trail"]]
    if any(len(point) != 3 or not all(math.isfinite(v) for v in point) for point in points):
        return refused("nonfinite capsule observations")
    height_range = max(point[2] for point in points) - min(point[2] for point in points)
    axis_length = height - 2 * radius
    if height_range > axis_length:
        return refused("vertical capsule axes are not proven to overlap")
    projected = copy.deepcopy(scene)
    for actor in projected["actors"]:
        actor["profile"]["height"] = 2 * actor["profile"]["radius"]
    projected_data = copy.deepcopy(data)
    for agent in projected_data["agents"]:
        for point in agent["trail"]:
            point[2] = 0
    result = audit(projected_data, projected)
    return {**result, "audit_supported": True, "vertical_axis_length_m": axis_length,
            "foot_height_range_m": height_range,
            "audit_contract": "equal upright flat-Ground capsules; globally overlapping axes"}
