"""Check measured editor reports; never simulate motion or rewrite observations."""

import math


def evaluate(report, case_id, policy):
    if policy["schema"] != 1:
        raise ValueError("Unsupported campaign quality policy")
    failures = []

    def bound(label, value, maximum):
        if not all(math.isfinite(v) and v >= 0 for v in (value, maximum)):
            raise ValueError(f"Invalid quality metric/limit: {label}")
        if value > maximum:
            failures.append(f"{label}: {value:.6g} > {maximum:.6g}")

    maximum = policy.get("maximum_simulation_s", {}).get(case_id)
    if maximum is not None:
        bound("simulation_s", report["simulation_s"], maximum)
    continuous = policy["continuous"]
    for actor in report["agents"]:
        # Rail/arc speeds include vertical action motion and held landings. Their
        # total duration is checked above; this cruise policy covers ordinary motion.
        if actor["completed_actions"]:
            continue
        index = actor["index"]
        bound(
            f"agent[{index}].longest_slow_s",
            actor["longest_slow_s"],
            continuous["maximum_slow_episode_s"],
        )
        bound(
            f"agent[{index}].slow_s",
            actor["slow_s"],
            continuous["maximum_slow_s_per_leg"] * actor["completed_legs"],
        )
        profile = report["scene"]["actors"][index]["profile"]
        bound(
            f"agent[{index}].maximum_speed_m_s",
            actor["maximum_speed_m_s"],
            profile["maximumSpeed"] + continuous["speed_rounding_m_s"],
        )
    return failures
