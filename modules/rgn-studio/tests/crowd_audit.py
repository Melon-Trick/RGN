"""Shared independent swept-sphere and recorded body/kinematic audit."""
import math


def swept_clearance(agents, configs, steps):
    closest, witness = math.inf, None
    for i, first in enumerate(agents):
        for j in range(i):
            second = agents[j]
            radius = configs[i]["profile"]["radius"] + configs[j]["profile"]["radius"]
            # Studio records foot anchors; body centres include half the individual height.
            first_profile, second_profile = configs[i]["profile"], configs[j]["profile"]
            centre_delta = (first_profile.get("height", 2 * first_profile["radius"])
                            - second_profile.get("height", 2 * second_profile["radius"])) * .5
            for tick in range(max(1, steps)):
                a, b = first["trail"][tick], second["trail"][tick]
                next_tick = min(tick + 1, steps)
                a1, b1 = first["trail"][next_tick], second["trail"][next_tick]
                x, y, z = a[0] - b[0], a[1] - b[1], a[2] - b[2] + centre_delta
                dx, dy, dz = (a1[0] - b1[0] - x, a1[1] - b1[1] - y,
                              a1[2] - b1[2] + centre_delta - z)
                squared = dx * dx + dy * dy + dz * dz
                t = min(1., max(0., -(x * dx + y * dy + z * dz) / squared)) if squared else 0.
                gap = math.sqrt((x + t * dx) ** 2 + (y + t * dy) ** 2 + (z + t * dz) ** 2) - radius
                if gap < closest:
                    closest, witness = gap, {"agents": [j, i], "step": tick, "fraction": t}
    return closest, witness


def audit(data, scene):
    errors = []
    actors, configs, steps = data["agents"], scene["actors"], data["steps"]
    if len(actors) != len(configs) or any(len(a["trail"]) != steps + 1 for a in actors):
        return {"safety_passed": False, "errors": ["missing actor/step observations"]}
    if any(any(len(p) != 3 or not all(math.isfinite(v) for v in p) for p in a["trail"]) for a in actors):
        return {"safety_passed": False, "errors": ["nonfinite observations"]}
    for index, (a, c) in enumerate(zip(actors, configs)):
        p = c["profile"]
        if c.get("body", 0) != 0 or abs(p.get("height", 2 * p["radius"]) - 2 * p["radius"]) > 1e-6:
            errors.append(f"agent {index}: sphere audit requires capsule height equal to diameter")
        for field, limit, tolerance in (
            ("maximum_speed_m_s", p["maximumSpeed"], 1e-5),
            ("maximum_acceleration_m_s2", min(p["maximumAcceleration"], p["maximumDeceleration"]), 1e-4),
            ("maximum_jerk_m_s3", p["maximumJerk"], 1e-3),
        ):
            if not math.isfinite(a[field]) or a[field] > limit + tolerance:
                errors.append(f"agent {index}: {field} exceeds profile")
        if a["body_checks"] != steps + 1:
            errors.append(f"agent {index}: missing body checks")
        if a.get("body") != "checked_samples":
            errors.append(f"agent {index}: body validation failed or unavailable")
        failure = a.get("first_failure")
        if failure and failure.get("penetration_m", 0) > 0:
            errors.append(f"agent {index}: terrain penetration")
    gap, witness = swept_clearance(actors, configs, steps)
    if gap < -1e-6:
        errors.append("swept bodies overlap")
    return {"safety_passed": not errors, "errors": errors,
            "minimum_swept_clearance_m": gap, "closest_pair": witness}


