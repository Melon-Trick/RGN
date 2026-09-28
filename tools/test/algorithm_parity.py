"""Cross-check built-in algorithm declarations, native dispatch and SDK identities.

This is a declaration guard, not a substitute for native/FFM behavioral tests.
Tables use explicit enum keys; an appended enum must gain a real registration.
"""
from __future__ import annotations

import re
from pathlib import Path
from typing import Callable


def _body(text: str, enum: str) -> str:
    clean = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
    match = re.search(r"enum(?:\s+class)?\s+" + enum + r"\b[^\{]*\{([^}]+)\}", clean)
    if not match:
        raise ValueError(f"Missing algorithm enum: {enum}")
    return match[1]


def _names(text: str, enum: str) -> list[str]:
    return re.findall(r"(?:^|,)\s*(\w+)", _body(text, enum))


def _values(text: str, enum: str) -> dict[str, int]:
    values = {}
    value = 0
    for entry in _body(text, enum).split(","):
        if not entry.strip():
            continue
        name, assigned, literal = entry.strip().partition("=")
        if assigned:
            value = int(literal.strip(), 0)
        values[name.strip()] = value
        value += 1
    return values


def _upper(name: str) -> str:
    name = re.sub(r"([A-Z]+)([A-Z][a-z])", r"\1_\2", name)
    return re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", name).upper()


def audit(root: Path, source: Callable[[Path], str]) -> list[str]:
    native = root / "native/include/beyond_the_stars"
    java = root / "bindings/java/src/main/java/fr/vriege/beyondthestar/navigation"
    header = source(native / "native_api.h")
    families = (
        ("NavigationReservationAlgorithm", "motion/control/navigation_reservation_cbs_settings.h", "coordination/ReservationAlgorithm.java",
         "motion/control/navigation_reservation_admission.cpp", "BTS_RESERVATION_ALGORITHM_", 0),
        ("NavigationMovingFormationMode", "motion/control/navigation_moving_formation.h", "movement/MovingFormationMode.java",
         "motion/control/formation/moving_modes.cpp", "BTS_MOVING_FORMATION_MODE_", 0),
        ("NavigationFormationShape", "planning/coordination/navigation_formation.h", "coordination/FormationShape.java",
         "planning/coordination/formation/layout_algorithms.cpp", "BTS_FORMATION_", 0),
        ("SteeringMode", "motion/intent/steering_intent.h", "steering/SteeringMode.java",
         "motion/intent/steering_algorithms.cpp", "BTS_STEERING_", 0),
        ("SmoothingCurve", "motion/trajectory/smoothing_mode.h", "trajectory/SmoothingCurve.java",
         "motion/trajectory/smoothing_algorithms.cpp", None, 0),
        ("SmoothingOptimizer", "motion/trajectory/smoothing_mode.h", "trajectory/SmoothingOptimizer.java",
         "motion/trajectory/smoothing_algorithms.cpp", None, 0),
        ("SearchAlgorithm", "planning/core/query_options.h", "SearchAlgorithm.java",
         "planning/search/search_strategy.cpp", "BTS_NAVIGATION_SEARCH_", 1),
    )
    failures = []
    for enum, cpp, binding, implementation, prefix, offset in families:
        expected = _names(source(native / cpp), enum)
        native_values = _values(source(native / cpp), enum)
        if list(native_values.values()) != list(range(len(expected))):
            failures.append(f"{enum}: native enum IDs no longer match the dense dispatch contract")
        java_enum = {"NavigationReservationAlgorithm": "ReservationAlgorithm", "NavigationFormationShape": "FormationShape",
                     "NavigationMovingFormationMode": "MovingFormationMode"}.get(enum, enum)
        actual = _names(source(java / binding), java_enum)
        if actual != [_upper(name) for name in expected]:
            failures.append(f"{enum}: C++/Java algorithm identities differ")
        registrations = re.findall(r"std::pair\s*\{\s*" + enum + r"::(\w+)\s*,",
                                   source(root / "native/src" / implementation))
        registered_modes = [mode for mode in expected if not (enum == "NavigationFormationShape" and mode == "custom")]
        if sorted(registrations) != sorted(registered_modes):
            failures.append(f"{enum}: native algorithm registration missing, duplicate or unknown")
        if prefix:
            c_values = dict(re.findall(prefix + r"(\w+)\s*=\s*(\d+)", header))
            wanted = {_upper(name): str(i + offset) for i, name in enumerate(expected)}
            if c_values != wanted:
                failures.append(f"{enum}: C ABI algorithm values differ")
        if enum in {"SteeringMode", "NavigationMovingFormationMode"}:
            values = dict(re.findall(r"\b([A-Z_]+)\((\d+)\)", source(java / binding)))
            if values != {_upper(name): str(i) for i, name in enumerate(expected)}:
                failures.append(f"{enum}: Java native values differ")
    return failures
