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
    return _entry_values(_body(text, enum))


def _entry_values(body: str) -> dict[str, int]:
    values = {}
    value = 0
    for entry in body.split(","):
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
    engine = root / "modules/rgn-engine"
    native = engine / "include/rgn"
    java = root / "modules/rgn-java/src/main/java/fr/vriege/rgn/navigation"
    header = source(native / "native_api.h")
    families = (
        ("GroundRegionPartitioning", "navigation/ground/ground_navigation_provider.h", "ground/GroundRegionPartitioning.java",
         "navigation/ground/partition/strategies.cpp", "RGN_GROUND_REGION_PARTITIONING_", 0),
        ("StationaryVisibilityPolicy", "motion/control/navigation_stationary_ground.h", "coordination/guidance/StationaryVisibilityPolicy.java",
         "motion/control/guidance/stationary_ground.cpp", "RGN_STATIONARY_VISIBILITY_", 0),
        ("MovementPredictionMode", "motion/control/movement_prediction_mode.h", "movement/MovementPredictionMode.java",
         "motion/control/prediction/algorithms.cpp", "RGN_MOVEMENT_PREDICTION_", 0),
        ("NavigationArrivalPlacementAlgorithm", "planning/coordination/navigation_arrival_placement.h", "coordination/arrival/ArrivalPlacementAlgorithm.java",
         "planning/coordination/arrival/navigation_arrival_placement.cpp", "RGN_ARRIVAL_PLACEMENT_", 0),
        ("NavigationArrivalLayoutAlgorithm", "planning/coordination/navigation_arrival_layout.h", "coordination/arrival/ArrivalLayoutAlgorithm.java",
         "planning/coordination/arrival/navigation_arrival_layout.cpp", "RGN_ARRIVAL_LAYOUT_", 0),
        ("NavigationReservationCbsBudgetMode", "motion/control/navigation_reservation_cbs_budget.h", "coordination/ReservationCbsBudgetMode.java",
         "motion/control/cbs/budget/composition.cpp", "RGN_RESERVATION_CBS_BUDGET_", 0),
        ("NavigationReservationCbsSearchAlgorithm", "motion/control/navigation_reservation_cbs_search.h", "coordination/ReservationCbsSearchAlgorithm.java",
         "internal/rgn/motion/control/cbs/search/algorithms.h", "RGN_RESERVATION_CBS_SEARCH_", 0),
        ("AvoidanceMotionAlgorithm", "motion/avoidance/avoidance_motion_algorithm.h", "avoidance/AvoidanceMotionAlgorithm.java",
         "motion/avoidance/reciprocal/physical_modes.cpp", "RGN_AVOIDANCE_MOTION_", 0),
        ("NavigationReservationRouteAlgorithm", "engine/routing/navigation_reservation_route_catalog.h", "coordination/ReservationRouteAlgorithm.java",
         "engine/session/navigation_reservation_route_candidates.cpp", "RGN_RESERVATION_ROUTE_", 0),
        ("NavigationMovingFormationExecution", "motion/control/navigation_moving_formation.h", "movement/MovingFormationExecution.java",
         "motion/control/formation/moving_execution_modes.cpp", "RGN_MOVING_FORMATION_EXECUTION_", 0),
        ("NavigationReservationAlgorithm", "motion/control/navigation_reservation_cbs_settings.h", "coordination/ReservationAlgorithm.java",
         "motion/control/navigation_reservation_admission.cpp", "RGN_RESERVATION_ALGORITHM_", 0),
        ("NavigationMovingFormationMode", "motion/control/navigation_moving_formation.h", "movement/MovingFormationMode.java",
         "motion/control/formation/moving_modes.cpp", "RGN_MOVING_FORMATION_MODE_", 0),
        ("NavigationFormationShape", "planning/coordination/navigation_formation.h", "coordination/FormationShape.java",
         "planning/coordination/formation/layout_algorithms.cpp", "RGN_FORMATION_", 0),
        ("SteeringMode", "motion/intent/steering_intent.h", "steering/SteeringMode.java",
         "motion/intent/steering_algorithms.cpp", "RGN_STEERING_", 0),
        ("SmoothingCurve", "motion/trajectory/smoothing_mode.h", "trajectory/SmoothingCurve.java",
         "motion/trajectory/smoothing_algorithms.cpp", None, 0),
        ("SmoothingOptimizer", "motion/trajectory/smoothing_mode.h", "trajectory/SmoothingOptimizer.java",
         "motion/trajectory/smoothing_algorithms.cpp", None, 0),
        ("SearchAlgorithm", "planning/core/query_options.h", "SearchAlgorithm.java",
         "planning/search/search_strategy.cpp", "RGN_NAVIGATION_SEARCH_", 1),
    )
    failures = []
    for enum, cpp, binding, implementation, prefix, offset in families:
        expected = _names(source(native / cpp), enum)
        native_values = _values(source(native / cpp), enum)
        if list(native_values.values()) != list(range(len(expected))):
            failures.append(f"{enum}: native enum IDs no longer match the dense dispatch contract")
        java_enum = {"NavigationArrivalPlacementAlgorithm": "ArrivalPlacementAlgorithm", "NavigationArrivalLayoutAlgorithm": "ArrivalLayoutAlgorithm", "NavigationReservationRouteAlgorithm": "ReservationRouteAlgorithm", "NavigationMovingFormationExecution": "MovingFormationExecution", "NavigationReservationAlgorithm": "ReservationAlgorithm", "NavigationFormationShape": "FormationShape",
                     "NavigationMovingFormationMode": "MovingFormationMode", "NavigationReservationCbsSearchAlgorithm": "ReservationCbsSearchAlgorithm",
                     "NavigationReservationCbsBudgetMode": "ReservationCbsBudgetMode"}.get(enum, enum)
        actual = _names(source(java / binding), java_enum)
        if actual != [_upper(name) for name in expected]:
            failures.append(f"{enum}: C++/Java algorithm identities differ")
        registrations = re.findall(r"std::pair\s*\{\s*" + enum + r"::(\w+)\s*,",
            source(engine / ("" if implementation.startswith("internal/") else "src") / implementation))
        registered_modes = [mode for mode in expected if not (enum == "NavigationFormationShape" and mode == "custom")]
        if sorted(registrations) != sorted(registered_modes):
            failures.append(f"{enum}: native algorithm registration missing, duplicate or unknown")
        if prefix:
            c_enum = "Rgn" + java_enum
            if re.search(r"enum\s+" + c_enum + r"\b", header):
                c_values = {name.removeprefix(prefix): str(value)
                            for name, value in _values(header, c_enum).items()}
            else:
                c_values = dict(re.findall(prefix + r"(\w+)\s*=\s*(\d+)", header))
            wanted = {_upper(name): str(i + offset) for i, name in enumerate(expected)}
            if c_values != wanted:
                failures.append(f"{enum}: C ABI algorithm values differ")
        if enum in {"GroundRegionPartitioning", "MovementPredictionMode", "NavigationArrivalPlacementAlgorithm", "NavigationArrivalLayoutAlgorithm", "SteeringMode", "NavigationMovingFormationMode", "NavigationMovingFormationExecution", "NavigationReservationCbsSearchAlgorithm", "NavigationReservationCbsBudgetMode"}:
            values = dict(re.findall(r"\b([A-Z_]+)\((\d+)\)", source(java / binding)))
            if values != {_upper(name): str(i) for i, name in enumerate(expected)}:
                failures.append(f"{enum}: Java native values differ")
    # Query results are protocol data, not selectable algorithms: guard their
    # identities without inventing dispatch registrations for result codes.
    result_families = (
        ("TrajectorySegmentStatus", "world/geometry/trajectory_segment_query.h", "trajectory/TrajectorySegmentStatus.java", "RGN_TRAJECTORY_SEGMENT_"),
        ("MovementPreparationStatus", "motion/control/movement_preparation.h", "movement/MovementPreparationStatus.java", "RGN_MOVEMENT_PREPARATION_"),
    )
    clean_header = re.sub(r"/\*.*?\*/|//[^\n]*", "", header, flags=re.S)
    for result_enum, cpp, binding, prefix in result_families:
        native_results = _values(source(native / cpp), result_enum)
        expected_results = {_upper(name): value for name, value in native_results.items()}
        java_results = {name: int(value) for name, value in re.findall(
            r"^\s*([A-Z_]+)\((\d+)\)[,;]", _body(source(java / binding), result_enum), re.M)}
        first = prefix + _upper(next(iter(native_results)))
        result_blocks = [body for body in re.findall(r"enum\s*\{([^}]+)\}", clean_header) if first in body]
        c_results = ({name.removeprefix(prefix): value
                      for name, value in _entry_values(result_blocks[0]).items()}
                     if len(result_blocks) == 1 else {})
        if java_results != expected_results or c_results != expected_results:
            failures.append(f"{result_enum}: C++/C/Java result identities differ")
    compute_families = (
        ("IncrementalAlgorithm", "planning/incremental/navigation_incremental_routes.h", "world/IncrementalAlgorithm.java", "IncrementalAlgorithm", "RGN_INCREMENTAL_"),
        ("NavigationComputeBackend", "planning/incremental/navigation_compute_backend.h", "world/ComputeBackend.java", "ComputeBackend", "RGN_COMPUTE_"),
    )
    modes = {}
    for enum, cpp, binding, java_enum, prefix in compute_families:
        modes[enum] = _names(source(native / cpp), enum)
        if list(_values(source(native / cpp), enum).values()) != list(range(len(modes[enum]))):
            failures.append(f"{enum}: native compute IDs no longer match dense ABI identities")
        if _names(source(java / binding), java_enum) != [_upper(name) for name in modes[enum]]:
            failures.append(f"{enum}: C++/Java compute identities differ")
        for index, name in enumerate(modes[enum]):
            if not re.search(prefix + _upper(name) + r"\s*=\s*" + str(index) + r"\b", header):
                failures.append(f"{enum}: C ABI compute identity differs: {name}")
    policies = source(root / "modules/rgn-engine/src/planning/incremental/search_policies.cpp")
    registrations = re.findall(r"std::pair\s*\{\s*IncrementalAlgorithm::(\w+)\s*,", policies)
    if sorted(registrations) != sorted(modes["IncrementalAlgorithm"]):
        failures.append("IncrementalAlgorithm: native policy registration missing, duplicate or unknown")
    registry = source(root / "modules/rgn-engine/internal/rgn/planning/incremental/compute_modes.h")
    pairs = re.findall(r"std::pair\s*\{\s*IncrementalAlgorithm::(\w+)\s*,\s*NavigationComputeBackend::(\w+)\s*\}", registry)
    if len(pairs) != len(set(pairs)):
        failures.append("compute modes: duplicate algorithm/backend registration")
    if any(a not in modes["IncrementalAlgorithm"] or b not in modes["NavigationComputeBackend"] for a, b in pairs):
        failures.append("compute modes: unknown registered identity")
    if any((algorithm, "cpu") not in pairs for algorithm in modes["IncrementalAlgorithm"]):
        failures.append("compute modes: CPU reference missing")
    if not any(backend == "vulkan" for _, backend in pairs):
        failures.append("compute modes: hardware backend registration missing")
    return failures
