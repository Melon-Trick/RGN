#!/usr/bin/env python3
"""Fail on unmapped C dispatch entries and avoidance, motion and inspection configuration fields.

This declaration guard complements native ABI-layout and FFM behavior tests. It does
not infer that every C++ subsystem already has a C ABI, or prove algorithm correctness.
"""
from __future__ import annotations

import argparse
import json
import re
from functools import cache
from pathlib import Path

import algorithm_parity

ROOT = Path(__file__).resolve().parents[2]
JAVA = ROOT / "modules/rgn-java/src/main/java/fr/vriege/rgn"
NATIVE = ROOT / "modules/rgn-engine/include/rgn"
SETTINGS = {
    "AvoidanceSettings": ("OrcaConfig", "OrcaSetup", "OrcaSettings"),
    "AvoidanceAgentSettings": ("OrcaAgentConfig", "OrcaAgentSetup", "OrcaAgentSettings"),
    "ContextSteeringSettings": ("ContextConfig", "ContextSetup", "ContextSteeringSettings"),
    "ContextSteeringAgentSettings": ("ContextAgentConfig", "ContextAgentSetup", "ContextAgentSettings"),
    "ContextPairParameters": ("PairParameters", "PairSetup", "ContextPairParameters"),
}


def source(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def block(text: str, opening: str, closing: str) -> str:
    start = text.index(opening) + len(opening)
    return text[start:text.index(closing, start)]


def executable_java(text: str) -> str:
    # Preserve offsets; don't count imports, documentation or reflection strings as callers.
    return re.sub(
        r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\b(?:package|import)\s+[^;]+;',
        lambda match: " " * len(match[0]), text,
    )


def audit() -> dict:
    # One fresh source snapshot per audit, including mutation-test overlays. Never retain
    # paths across audits: a changed source must be observed on the very next invocation.
    return _audit(cache(source))


def _audit(source) -> dict:
    failures: list[str] = algorithm_parity.audit(ROOT, source)
    header = source(NATIVE / "native_api.h")
    call_sources = sorted((JAVA / "internal/calls").rglob("*.java"))
    functions = "\n".join(source(path) for path in call_sources)
    dispatch = block(header, "typedef struct RgnNativeApi {", "} RgnNativeApi;")
    entries = set(re.findall(r"RGN_NATIVE_CALL\s*\*\s*(\w+)\)", dispatch))
    bindings = set(re.findall(r"NativeAbi\.Api\.([A-Z_]+)", functions))
    failures.extend(f"C dispatch has no Java binding: {name}" for name in sorted(entries)
                    if name.upper() not in bindings)
    java_sources = {path: executable_java(source(path)) for path in JAVA.rglob("*.java")}
    # Each adapter must have a caller outside its own implementation. Calls from
    # the composition root to the shared context are production uses too.
    calls_by_file = {path: {name for pair in re.findall(r"\.(\w+)\s*\(|::(\w+)\b", text)
                           for name in pair if name} for path, text in java_sources.items()}
    for path in call_sources:
        methods = set(re.findall(r"public\s+(?:static\s+)?[\w<>]+\s+(\w+)\s*\(", source(path)))
        calls = set().union(*(names for owner, names in calls_by_file.items() if owner != path))
        failures.extend(f"{path.stem} helper has no production caller: {name}"
                        for name in sorted(methods) if name not in calls)
    qualified = re.compile(r"(?<![\w.])(?:java|fr\.vriege\.rgn)(?:\.[a-z]\w*)*\.[A-Z]\w*")
    for path, text in java_sources.items():
        matches = sorted(set(qualified.findall(text)))
        failures.extend(f"Use an import in {path.relative_to(JAVA)}: {name}" for name in matches)

    observation_fields = {"noLocomotion", "replanOnDeviation", "maximumDeviation", "replanIntervalSeconds"}
    observation = block(source(NATIVE / "engine/agents/navigation_observation_settings.h"),
                        "struct NavigationObservationSettings {", "[[nodiscard]]")
    native_observation = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", observation, re.MULTILINE))
    java_observation = block(source(JAVA / "navigation/engine/NavigationObservationConfig.java"),
                             "public record NavigationObservationConfig(", ")")
    java_observation_fields = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", java_observation))
    if native_observation != observation_fields or java_observation_fields != observation_fields:
        failures.append("Observation policy fields differ across C++/Java")
    c_observation = block(header, "typedef struct RgnNavigationObservationSettings {", "} RgnNavigationObservationSettings;")
    for field in observation_fields:
        snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
        if not re.search(r"\b" + snake + r"\s*;", c_observation):
            failures.append(f"Observation policy missing C field: {field}")
    for setup in (source(NATIVE / "engine/configuration/navigation_agent_setup.h"),
                  executable_java(source(JAVA / "navigation/engine/NavigationAgentSetup.java"))):
        for method in ("noLocomotion", "replanOnDeviation", "observation"):
            if not re.search(r"\b" + method + r"\s*\(", setup):
                failures.append(f"Agent setup missing observation setter: {method}")

    families = (
        ("motion/avoidance/physical_avoidance_intents.h", "avoidance", {
            "AvoidanceIntentSettings": ("AvoidanceIntentConfig", "AvoidanceIntentSetup", "AvoidanceIntentSettings"),
        }, {}),
        ("motion/avoidance/avoidance_motion.h", "avoidance", {
            "AvoidanceMotionSettings": ("AvoidanceMotionConfig", "AvoidanceMotionSetup", "AvoidanceMotionSettings"),
        }, {}),
        ("motion/control/navigation_moving_formation.h", "movement", {
            "NavigationMovingFormationSettings": ("MovingFormationConfig", "MovingFormationSetup", "MovingFormationSettings"),
        }, {}),
        ("planning/coordination/navigation_formation.h", "coordination", {
            "NavigationFormationSettings": ("FormationConfig", "FormationSetup", "FormationSettings"),
            "NavigationFormationAgent": ("FormationAgent", "FormationAgentSetup", "FormationAgent"),
            "NavigationFormationSlot": ("FormationSlot", "FormationSlotSetup", "FormationSlot"),
        }, {}),
        ("planning/coordination/navigation_mapf.h", "coordination", {
            "NavigationMapfSettings": ("MapfConfig", "MapfSetup", "MapfSettings"),
            "NavigationMapfAgent": ("MapfAgent", "MapfAgentSetup", "MapfAgent"),
        }, {}),
        ("planning/incremental/navigation_incremental_routes.h", "world", {
            "NavigationIncrementalSettings": ("IncrementalConfig", "IncrementalSetup", "IncrementalSettings"),
        }, {"useFineGraph": "fineGraph"}),
        ("planning/coordination/navigation_congestion.h", "coordination", {
            "NavigationCongestionSettings": ("CongestionConfig", "CongestionSetup", "CongestionSettings"),
        }, {}),
        ("planning/coordination/navigation_reservations.h", "coordination", {
            "NavigationReservationSettings": ("ReservationConfig", "ReservationSetup", "ReservationSettings"),
        }, {}),
        ("motion/control/navigation_traffic_arbitration.h", "engine", {
            "NavigationTrafficSettings": ("TrafficConfig", "TrafficSetup", "TrafficSettings"),
        }, {}),
        ("motion/control/navigation_motion_schedule.h", "coordination", {
            "NavigationMotionScheduleSettings": ("MotionScheduleConfig", "MotionScheduleSetup", "MotionScheduleSettings"),
        }, {}),
        ("engine/routing/navigation_reservation_route_catalog.h", "coordination", {
            "NavigationReservationRouteCatalogSettings": ("ReservationRouteCatalogConfig", "ReservationRouteCatalogSetup", "ReservationRouteCatalogSettings"),
        }, {}),
        ("motion/control/navigation_reservation_cbs_settings.h", "coordination", {
            "NavigationReservationCbsSettings": ("ReservationCbsConfig", "ReservationCbsSetup", "ReservationCbsSettings"),
        }, {}),
        ("motion/control/navigation_reservation_recovery.h", "coordination", {
            "NavigationReservationRecoverySettings": ("ReservationRecoveryConfig", "ReservationRecoverySetup", "ReservationRecoverySettings"),
        }, {}),
        ("engine/streaming/navigation_residency.h", "world", {
            "NavigationResidencySettings": ("ResidencyConfig", "ResidencySetup", "NavigationResidencySettings"),
            "NavigationResidencyHint": ("ResidencyHint", "ResidencyHintSetup", "NavigationResidencyHint"),
        }, {}),
        ("planning/queries/navigation_path_batch.h", "query", {
            "NavigationPathBatchSettings": ("PathBatchConfig", "PathBatchSetup", "PathBatchSettings"),
        }, {}),
        ("engine/agents/navigation_navigator.h", "navigator", {
            "NavigationMoveSettings": ("NavigationMoveConfig", "NavigationMoveSetup", "NavigationMoveSettings"),
        }, {"maximumQueryRuntime": "maximumQueryRuntimeMs"}),
        ("motion/trajectory/navigation_trajectory_tracker.h", "trajectory", {
            "NavigationTrajectoryTrackingSettings": ("TrajectoryTrackingConfig", "TrajectoryTrackingSetup", "TrajectoryTrackingSettings"),
        }, {}),
        ("planning/tactical/navigation_tactical_data_converter.h", "tactical", {
            "TacticalBuildSettings": ("TacticalConfig", "TacticalSetup", "TacticalSettings"),
        }, {}),
        ("planning/tactical/navigation_tactical_reasoning.h", "tactical", {
            "TacticalQuery": ("TacticalQuery", "TacticalQuerySetup", "TacticalQuery"),
        }, {}),
        ("world/raycasting/navigation_raycaster.h", "world", {
            "RaycastQuery": ("RaycastQuery", "RaycastSetup", "RaycastQuery"),
        }, {}),
        ("world/query/navigation_spatial_query.h", "world", {
            "NavigationSpatialQuerySettings": ("SpatialQueryConfig", "SpatialQuerySetup", "SpatialQuerySettings"),
        }, {"scratch": "scratchBudget"}),
        ("planning/semantic/navigation_semantic.h", "world", {
            "NavigationSemanticPolicySettings": ("SemanticPolicyConfig", "SemanticPolicySetup", "SemanticPolicySettings"),
        }, {}),
        ("planning/dynamic/navigation_dynamic_replanner.h", "query", {
            "NavigationReplanSettings": ("ReplanConfig", "ReplanSetup", "ReplanSettings"),
        }, {}),
        ("motion/avoidance/avoidance_settings.h", "avoidance", SETTINGS, {"radius": "shape"}),
        ("motion/control/navigation_driven_motion.h", "models", {
            "NavigationDrivenSettings": ("DrivenConfig", "DrivenSetup", "DrivenSettings"),
        }, {}),
        ("motion/models/navigation_motion_driver.h", "models", {
            "NavigationMotionDriverSettings": ("MotionDriverConfig", "MotionDriverSetup", "MotionDriverSettings"),
        }, {}),
        ("motion/models/navigation_motion_model.h", "models", {
            "GroundVehicleMotionSettings": ("GroundVehicleMotionConfig", "GroundVehicleMotionSetup", "GroundVehicleMotionSettings"),
            "SixDofMotionSettings": ("SixDofMotionConfig", "SixDofMotionSetup", "SixDofMotionSettings"),
        }, {}),
        ("world/streaming/navigation_chunk_builder.h", "world", {
            "NavigationChunkBuildSettings": ("ChunkBuildConfig", "ChunkBuildSetup", "NavigationChunkBuildSettings"),
        }, {}),
        ("engine/streaming/navigation_streaming_system.h", "world", {
            "NavigationStreamingSettings": ("StreamingConfig", "StreamingSetup", "NavigationStreamingSettings"),
        }, {}),
        ("engine/streaming/surface_navigation_runtime.h", "world", {
            "SurfaceNavigationRuntimeSettings": ("SurfaceStreamingConfig", "SurfaceStreamingSetup", "SurfaceStreamingSettings"),
        }, {}),
        ("engine/streaming/navigation_resolution_system.h", "world", {
            "NavigationResolutionBuildSettings": ("ResolutionConfig", "ResolutionSetup", "ResolutionSettings"),
        }, {}),
        ("planning/multi_domain/navigation_transition_generator.h", "world", {
            "NavigationTransitionGenerationSettings": ("TransitionGenerationConfig", "TransitionGenerationSetup", "NavigationTransitionGenerationSettings"),
        }, {}),
    )
    configurations = {"NavigationObservationSettings": {"java": "NavigationObservationConfig", "fields": sorted(observation_fields)}}
    execution = block(source(NATIVE / "motion/control/navigation_reservation_execution.h"),
                      "struct NavigationReservationExecution {", "NavigationReservationExecution& source")
    execution_fields = set(re.findall(r"\b(\w+)\s*(?:\{[^}]*\})?\s*[,;]", execution))
    java_execution = block(source(JAVA / "navigation/coordination/ReservationExecution.java"),
                           "public record ReservationExecution(", ")")
    java_execution_fields = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", java_execution))
    if execution_fields != java_execution_fields:
        failures.append("Reservation execution fields differ across C++/Java")
    c_execution = block(header, "rgn_navigation_engine_set_reservation_execution(", ");")
    for field in execution_fields - {"table"}:
        snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
        if not re.search(r"\b" + snake + r"\b", c_execution):
            failures.append(f"Reservation execution missing C parameter: {field}")
    for setup in (source(NATIVE / "engine/configuration/navigation_agent_setup.h"),
                  executable_java(source(JAVA / "navigation/engine/NavigationAgentSetup.java"))):
        if not re.search(r"\breservations\s*\(", setup):
            failures.append("Agent setup missing reservation execution setter")
    configurations["NavigationReservationExecution"] = {"java": "ReservationExecution", "fields": sorted(execution_fields)}
    controller = block(source(NATIVE / "motion/control/movement_controller.h"),
                       "struct MovementControllerSettings {", "MovementControllerSettings&")
    controller_fields = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", controller, re.MULTILINE))
    controller_fields.discard("progress")
    controller_fields |= {"minimumProgressDistance", "stallTimeoutSeconds", "maximumProgressSampleSeconds"}
    java_controller = source(JAVA / "navigation/movement/MovementControllerConfig.java")
    components = block(java_controller, "public record MovementControllerConfig(", ")")
    if controller_fields != set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", components)):
        failures.append("Controller configuration differs across C++/Java")
    c_controller = block(header, "typedef struct RgnMovementControllerSettings {", "} RgnMovementControllerSettings;")
    for field in controller_fields:
        snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
        if not re.search(r"\b" + snake + r"\s*;", c_controller):
            failures.append(f"Controller configuration missing C field: {field}")
    for setup in (source(NATIVE / "motion/control/movement_controller.h"), executable_java(java_controller)):
        if not re.search(r"\bpredictionSteps\s*\(", setup):
            failures.append("Controller configuration missing prediction setter")
    configurations["MovementControllerSettings"] = {"java": "MovementControllerConfig", "fields": sorted(controller_fields)}
    semantic_header = source(NATIVE / "planning/semantic/navigation_semantic.h")
    native_semantics = re.findall(r"^\s+(\w+),?$", block(semantic_header, "enum class NavSemantic : std::uint8_t {", "};"), re.MULTILINE)
    java_semantics = re.findall(r"^\s+([A-Z_]+)[,;]", source(JAVA / "navigation/world/SemanticKind.java"), re.MULTILINE)
    c_semantics = re.findall(r"RGN_SEMANTIC_(\w+)\s*=\s*(\d+)", block(header, "typedef enum RgnSemanticKind {", "} RgnSemanticKind;"))
    if java_semantics != [x.upper() for x in native_semantics] or c_semantics != [(x.upper(),str(i)) for i,x in enumerate(native_semantics)]:
        failures.append("Semantic identities differ across C++/C/Java")

    area_fields = {"id", "bounds"} | set(re.findall(r"^\s*[\w:]+(?:<[^;{}()\n]+>)?(?:\s*\*)?\s+(\w+)\s*(?:\{|;)",
        block(semantic_header, "struct NavAreaMetadata {", "[[nodiscard]]"), re.MULTILINE))
    area_java = source(JAVA / "navigation/world/SemanticArea.java")
    components = block(area_java, "public record SemanticArea(", ")")
    java_fields = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", components))
    java_setup = source(JAVA / "navigation/world/SemanticAreaSetup.java")
    java_setters = set(re.findall(r"public\s+SemanticAreaSetup\s+(\w+)\s*\(", java_setup))
    native_setup = source(NATIVE / "planning/semantic/semantic_setup.h")
    native_setters = set(re.findall(r"\bSemanticAreaSetup\s*&\s*(\w+)\s*\(", native_setup))
    if area_fields != java_fields or area_fields != java_setters or area_fields != native_setters:
        failures.append("Semantic area metadata/builders differ across C++/Java")
    c_area = block(header, "typedef struct RgnSemanticArea {", "} RgnSemanticArea;")
    for field in area_fields:
        snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
        if not re.search(r"\b" + snake + r"\s*[,;]", c_area):
            failures.append(f"SemanticArea.{field}: missing C field")
    configurations["NavAreaMetadata"] = {"java": "SemanticArea", "fields": sorted(area_fields)}
    for native_file, native_enum, java_enum, c_prefix, package in (
        ("motion/avoidance/physical_avoidance_intents.h", "AvoidanceForecastAlgorithm", "AvoidanceForecastAlgorithm", "RGN_AVOIDANCE_FORECAST_", "avoidance"),
        ("motion/avoidance/physical_avoidance_intents.h", "AvoidanceIntentStatus", "AvoidanceIntentStatus", "RGN_AVOIDANCE_INTENT_", "avoidance"),
        ("motion/avoidance/physical_avoidance_intents.h", "AvoidanceAdmission", "AvoidanceAdmission", "RGN_AVOIDANCE_ADMISSION_", "avoidance"),
        ("motion/control/navigation_traffic_arbitration.h", "NavigationTrafficDecision", "TrafficDecision", "RGN_TRAFFIC_", "engine"),
        ("engine/agents/navigation_navigator.h", "NavigationMoveState", "NavigationMoveState", "RGN_MOVE_", "navigator"),
        ("engine/agents/navigation_navigator.h", "NavigationMoveEventType", "NavigationMoveEventType", "RGN_MOVE_EVENT_", "navigator"),
        ("motion/trajectory/navigation_trajectory_tracker.h", "NavigationTrajectoryTrackingStatus", "TrajectoryTrackingStatus", "RGN_TRACKING_", "trajectory"),
        ("planning/core/navigation_pathing_types.h", "PathStatus", "PathResultStatus", "RGN_PATH_", "query"),
        ("planning/dynamic/navigation_dynamic_replanner.h", "NavigationReplanLevel", "ReplanLevel", "RGN_REPLAN_", "query"),
        ("planning/tactical/navigation_tactical_data_converter.h", "TacticalBuildStatus", "TacticalBuildStatus", "RGN_TACTICAL_", "tactical"),
        ("planning/tactical/navigation_tactical_reasoning.h", "VisibilityPreference", "VisibilityPreference", "RGN_VISIBILITY_", "tactical"),
    ):
        declaration = re.search(r"enum class " + native_enum + r"\s*(?::[^{}]+)?\{([^}]+)\}",
                                source(NATIVE / native_file))
        if not declaration:
            failures.append(f"Missing native enum: {native_enum}")
            continue
        native_statuses = re.findall(r"^\s+(\w+)\s*,?\s*$", declaration[1], re.MULTILINE)
        expected_statuses = [re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper() for name in native_statuses]
        java_entries = re.findall(r"^\s+([A-Z_]+)(?:\((\d+)\))?\s*[,;]?\s*$",
            source(JAVA / f"navigation/{package}/{java_enum}.java"), re.MULTILINE)
        java_statuses = [name for name, _ in java_entries]
        java_values_match = all(not value or int(value) == index
                                for index, (_, value) in enumerate(java_entries))
        c_statuses = re.findall(c_prefix + r"(\w+)\s*=\s*(\d+)", block(
            header, f"typedef enum Rgn{java_enum} {{", f"}} Rgn{java_enum};"))
        if not java_values_match or java_statuses != expected_statuses or c_statuses != [(name, str(i)) for i, name in enumerate(expected_statuses)]:
            failures.append(f"{native_enum} identities differ across C++/C/Java")
    for native, filename, abi in (("NavigationShape", "navigation_shape.h", "AvoidanceShape"),
                                  ("NavigationTransform", "navigation_transform.h", "PluginTransform")):
        declarations = block(source(NATIVE / "navigation/foundation" / filename), f"struct {native} {{", "[[nodiscard]]")
        fields = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", declarations, re.MULTILINE))
        java = source(JAVA / f"geometry/{native}.java")
        components = block(java, f"public record {native}(", ")")
        java_fields = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", components))
        if fields != java_fields:
            failures.append(f"{native}: geometry fields differ across C++/Java")
        c_fields = block(header, f"typedef struct Rgn{abi} {{", f"}} Rgn{abi};")
        for field in fields:
            snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
            if not re.search(r"\b" + snake + r"\s*[,;]", c_fields):
                failures.append(f"{native}.{field}: missing C field")
        if native == "NavigationShape":
            for factory in ("sphere", "capsule", "orientedBox"):
                if not re.search(r"public\s+static\s+NavigationShape\s+" + factory + r"\s*\(", executable_java(java)):
                    failures.append(f"NavigationShape: missing factory {factory}")
        else:
            setters = set(re.findall(r"public\s+NavigationTransform\s+(\w+)\s*\(", executable_java(java)))
            if setters != fields:
                failures.append("NavigationTransform: incomplete fluent placement")
        configurations[native] = {"java": native, "fields": sorted(fields)}
    modifier_header = source(NATIVE / "engine/world/navigation_modifier_system.h")
    modifier_builder = source(NATIVE / "engine/configuration/modifier_setup.h")
    for native, record, setup in (("NavigationModifierVolume", "ModifierVolume", "ModifierSetup"),
                                  ("NavigationUsagePolicy", "UsagePolicy", "UsageSetup")):
        declarations = block(modifier_header, f"struct {native} {{", "[[nodiscard]]")
        fields = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", declarations, re.MULTILINE))
        java = source(JAVA / f"navigation/world/{record}.java")
        components = block(java, f"public record {record}(", ")")
        java_fields = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", components))
        setters = set(re.findall(r"public\s+" + record + r"\s+(\w+)\s*\(", executable_java(java)))
        cpp_setters = set(re.findall(r"\b" + setup + r"\s*&\s*(\w+)\s*\(", modifier_builder))
        if fields != java_fields or fields != setters or fields != cpp_setters:
            failures.append(f"{native}: modifier fields/builders differ across C++/Java")
        c_fields = block(header, f"typedef struct Rgn{record} {{", f"}} Rgn{record};")
        for field in fields:
            snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
            if not re.search(r"\b" + snake + r"\s*[,;]", c_fields):
                failures.append(f"{native}.{field}: missing C field")
        configurations[native] = {"java": record, "fields": sorted(fields)}

    cone_fields = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", block(
        source(NATIVE / "world/raycasting/navigation_multi_chunk_cone_caster.h"), "struct Cone {", "\n};"), re.MULTILINE)) | (set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", block(
        source(NATIVE / "world/raycasting/navigation_multi_chunk_cone_caster.h"), "struct ConeCastQuery {", "\n};"), re.MULTILINE)) - {"cone"})
    cone_java = block(source(JAVA / "navigation/world/ConeCastQuery.java"), "public record ConeCastQuery(", ")")
    cone_components = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", cone_java))
    cone_setup = source(JAVA / "navigation/world/ConeCastSetup.java")
    cone_setters = set(re.findall(r"public\s+ConeCastSetup\s+(\w+)\s*\(", cone_setup))
    cone_native_setters = set(re.findall(r"\bConeCastSetup\s*&\s*(\w+)\s*\(", source(NATIVE / "world/raycasting/raycast_setup.h")))
    if cone_components != cone_fields or cone_setters != cone_fields or cone_native_setters != cone_fields:
        failures.append("Cone query geometry and output-quota builders differ across C++/Java")
    cone_c = block(header, "typedef struct RgnConeCastQuery {", "} RgnConeCastQuery;")
    for field in cone_fields:
        snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
        if not re.search(r"\b" + snake + r"\s*[,;]", cone_c):
            failures.append(f"ConeCastQuery.{field}: missing C field")
    configurations["ConeCastQuery"] = {"java": "ConeCastQuery", "fields": sorted(cone_fields)}
    for settings_header, package, definitions, aliases in families:
        settings = source(NATIVE / settings_header)
        for native, (record, setup, abi) in definitions.items():
            # Policy fields precede the validation methods; initializer wrapping is immaterial.
            declarations = block(settings, f"struct {native} {{", "\n};").split("[[nodiscard]]", 1)[0]
            fields = set(re.findall(r"^\s*[\w:]+(?:<[^;{}()\n]+>)?(?:\s*\*)?\s+(\w+)\s*(?:\{|;)", declarations, re.MULTILINE))
            record_source = source(JAVA / f"navigation/{package}/{record}.java")
            components = block(record_source, f"public record {record}(", ")")
            java_fields = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", components))
            # C++'s optional sphere shorthand is represented by the explicit shared shape value.
            expected = {aliases.get(field, field) for field in fields}
            if expected != java_fields:
                failures.append(f"{native}/{record} fields differ: {sorted(expected ^ java_fields)}")
            setup_source = executable_java(source(JAVA / f"navigation/{package}/{setup}.java"))
            setters = set(re.findall(r"public\s+" + setup + r"\s+(\w+)\s*\(", setup_source))
            if setup == "AvoidanceIntentSetup":
                native_setters = set(re.findall(native + r"\s*&\s*(\w+)\s*\(", settings))
                if native_setters != setters:
                    failures.append(f"{setup} C++/Java setters differ")
                covered = {"agents": "maximumAgents", "steps": "maximumForecastSteps",
                           "checks": "maximumPairChecks", "memory": "maximumBytes", "control": "execution", "retry": "retrySteps", "forecast": "forecastAlgorithm"}
                setters = {covered.get(name, name) for name in setters}
            if setup == "AvoidanceMotionSetup":
                native_setters = set(re.findall(native + r"\s*&\s*(\w+)\s*\(", settings))
                if native_setters != setters:
                    failures.append(f"{setup} C++/Java setters differ")
                covered = {"strategy": {"algorithm"}, "iterations": {"maximumIterations"},
                           "support": {"terrain", "clearanceRadius"}, "offset": {"centerOffset"}}
                setters = set().union(*(covered.get(name, {name}) for name in setters))
            if setup == "MovingFormationSetup":
                native_setters = set(re.findall(native + r"\s*&\s*(\w+)\s*\(", settings))
                if native_setters != setters:
                    failures.append(f"{setup} C++/Java setters differ")
                covered = {"behavior": {"mode"}, "layout": {"formation"}, "timing": {"schedule"},
                           "probe": {"maximumProbeDistance", "probeResolution"},
                           "anticipation": {"lookAheadDistance"}, "frames": {"maximumFrames"},
                           "checks": {"maximumChecks"}, "execution": {"executionMode"},
                           "curve": {"fitting", "smoothing"},
                           "retiming": {"maximumRetimingPasses", "retimingScale"}, "control": {"execution"}}
                setters = set().union(*(covered.get(name, {name}) for name in setters))
            if setup in {"MotionScheduleSetup", "ReservationRecoverySetup", "ReservationCbsSetup", "ReservationRouteCatalogSetup"}:
                short_names = {"routes": "maximumRoutes", "radius": "exclusionRadius", "start": "startSeconds", "step": "timeStep", "steps": "maximumSteps",
                               "hold": "goalHoldSeconds", "offset": "centerOffset", "margin": "trackingMargin",
                               "agents": "maximumAgents", "points": "maximumPoints", "brake": "braking", "delay": "delayDeparture",
                               "orders": "maximumPriorityOrders", "strategy": "algorithm", "priority": "algorithm", "cbs": "cbsSettings",
                               "nodes": "maximumNodes", "expansions": "maximumExpansions", "bytes": "maximumBytes", "memory": "memoryBudget", "control": "execution",
                               "search": "searchAlgorithm", "factor": "maximumObjectiveFactor",
                               "budget": "budgetMode", "seconds": "maximumSeconds"}
                native_setters = set(re.findall(native + r"\s*&\s*(\w+)\s*\(", settings))
                if native_setters != setters:
                    failures.append(f"{setup} C++/Java setters differ")
                setters = {short_names.get(name, name) for name in setters}
            if setup in {"StreamingSetup", "SurfaceStreamingSetup", "TransitionGenerationSetup", "ResolutionSetup"}:
                # Full-policy replacement and the retained event sink are creation orchestration.
                setters -= {"config", "events"}
            if setup == "SemanticPolicySetup":
                setters -= {"allowedSemantics"}  # Enum convenience writes the same raw mask.
            if setup == "DrivenSetup":
                setters.discard("parking")  # No-argument alias for parkingEnabled(true).
                setters = {"actionPrediction" if name == "actions" else name for name in setters}
            if java_fields != setters:
                failures.append(f"{setup} setters differ from {record}: {sorted(java_fields ^ setters)}")
            if package == "models":
                native_setup = source(NATIVE / ("motion/control/driven_motion_setup.h" if setup == "DrivenSetup" else "motion/models/motion_model_setup.h"))
                native_setters = set(re.findall(r"\b" + setup + r"\s*&\s*(\w+)\s*\(", native_setup))
                if setup == "DrivenSetup":
                    native_setters.discard("parking")
                    native_setters = {"actionPrediction" if name == "actions" else name
                                      for name in native_setters}
                if native_setters != java_fields:
                    failures.append(f"{setup} C++/Java setters differ: {sorted(native_setters ^ java_fields)}")
            if native == "NavigationReplanSettings":
                native_setup = source(NATIVE / "planning/dynamic/replan_setup.h")
                native_setters = set(re.findall(r"\bReplanSetup\s*&\s*(\w+)\s*\(", native_setup))
                if native_setters != java_fields:
                    failures.append("ReplanSetup C++/Java setters differ")
            if native == "NavigationChunkBuildSettings":
                native_setup = source(NATIVE / "world/streaming/chunk_setup.h")
                native_setters = set(re.findall(r"\bChunkBuildSetup\s*&\s*(\w+)\s*\(", native_setup))
                if native_setters != java_fields:
                    failures.append("ChunkBuildSetup C++/Java setters differ")
            native_builders = {
                "NavigationMoveSetup": "engine/configuration/navigation_move_setup.h",
                "TrajectoryTrackingSetup": "motion/trajectory/trajectory_tracking_setup.h",
                "TacticalSetup": "planning/tactical/tactical_setup.h",
                "TacticalQuerySetup": "planning/tactical/tactical_setup.h",
                "RaycastSetup": "world/raycasting/raycast_setup.h",
                "SpatialQuerySetup": "world/query/spatial_query_setup.h",
                "SemanticPolicySetup": "planning/semantic/semantic_setup.h",
                "SurfaceStreamingSetup": "engine/configuration/surface_streaming_setup.h",
                "ResolutionSetup": "engine/configuration/resolution_setup.h",
                "TransitionGenerationSetup": "planning/multi_domain/navigation_transition_setup.h",
            }
            if setup in native_builders:
                native_setup = source(NATIVE / native_builders[setup])
                native_setters = set(re.findall(r"\b" + setup + r"\s*&\s*(\w+)\s*\(", native_setup))
                if {aliases.get(field, field) for field in native_setters} != java_fields:
                    failures.append(f"{setup} C++/Java setters differ")
            c_fields = block(header, f"typedef struct Rgn{abi} {{", f"}} Rgn{abi};")
            for field in java_fields:
                snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
                if not re.search(r"\b" + snake + r"\s*[,;]", c_fields):
                    failures.append(f"{record}.{field} has no Rgn{abi} field")
            configurations[native] = {"java": record, "fields": sorted(fields), "sphere_alias": "radius -> shape.radius" if "radius" in fields else None}
    resolution_statuses = re.findall(r"RGN_RESOLUTION_([A-Z_]+)\s*=\s*(\d+)", header)
    java_resolution = executable_java(source(JAVA / "navigation/world/ResolutionBuildStatus.java"))
    java_resolution = block(java_resolution, "enum ResolutionBuildStatus {", ";")
    status_names = re.findall(r"\b([A-Z][A-Z_]+)\b", java_resolution)
    if resolution_statuses != [(name, str(index)) for index, name in enumerate(status_names)]:
        failures.append("Resolution build status identities differ across C/Java")
    volume = block(source(NATIVE / "world/volume/volume_build_settings.h"), "struct VolumeBuildSettings {", "\n};")
    volume_fields = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", volume, re.MULTILINE))
    volume_aliases = {"maximumVoxelCount": "maximumVoxels",
                      "maximumPropagatedDistanceFieldVoxelCount": "maximumDistanceFieldVoxels"}
    expected_volume = {volume_aliases.get(field, field) for field in volume_fields} | {"bounds"}
    components = block(source(JAVA / "navigation/world/VolumeConfig.java"), "public record VolumeConfig(", ")")
    volume_java = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", components))
    setup = executable_java(source(JAVA / "navigation/engine/NavigationVolumeSetup.java"))
    setters = set(re.findall(r"public\s+NavigationVolumeSetup\s+(\w+)\s*\(", setup)) - {"settings"}
    native_setup = source(NATIVE / "engine/configuration/navigation_volume_setup.h")
    native_setters = set(re.findall(r"\bNavigationVolumeSetup\s*&\s*(\w+)\s*\(", native_setup)) - {"settings"}
    if expected_volume != volume_java or setters != volume_java or native_setters != volume_java - {"bounds"}:
        failures.append("Volume build fields/builders differ across C++/Java")
    c_volume = block(header, "typedef struct RgnNavigationVolumeCreateInfo {", "} RgnNavigationVolumeCreateInfo;")
    for field in expected_volume:
        snake = re.sub(r"(?<!^)(?=[A-Z])", "_", field).lower()
        if not re.search(r"\b" + snake + r"\s*;", c_volume):
            failures.append(f"VolumeConfig.{field} missing in C ABI")
    configurations["VolumeBuildSettings"] = {"java": "VolumeConfig", "fields": sorted(volume_fields)}
    inspection = source(NATIVE / "navigation/foundation/navigation_inspection.h")
    layer_block = block(inspection, "enum class InspectionLayer", "};")
    native_layers = {re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper(): 1 << int(bit)
                     for name, bit in re.findall(r"(\w+)\s*=\s*1U\s*<<\s*(\d+)U", layer_block)}
    java_layers = {name: int(value) for name, value in re.findall(
        r"\b([A-Z_]+)\((\d+)\)", source(JAVA / "navigation/inspection/InspectionLayer.java"))}
    if native_layers != java_layers:
        failures.append("Inspection semantic layers differ between C++ and Java")
    for name, value in native_layers.items():
        bit = value.bit_length() - 1
        if not re.search(r"RGN_INSPECTION_" + name + r"\s*=\s*1U\s*<<\s*" + str(bit) + r"U", header):
            failures.append(f"Inspection C layer mismatch: {name}")
    declarations = block(inspection, "struct InspectionSettings {", "[[nodiscard]]")
    inspection_fields = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*\{", declarations, re.MULTILINE))
    components = block(source(JAVA / "navigation/inspection/InspectionConfig.java"),
                       "public record InspectionConfig(", ")")
    java_fields = set(re.findall(r"\b[\w<>]+\s+(\w+)\s*(?:,|$)", components))
    setters = set(re.findall(r"public\s+InspectionSetup\s+(\w+)\s*\(",
                            executable_java(source(JAVA / "navigation/inspection/InspectionSetup.java"))))
    if inspection_fields != java_fields or setters != java_fields:
        failures.append("Inspection request, immutable config and builder fields differ")
    query_features = re.findall(r"^\s+(\w+) = 1ULL << (\d+)U,",
                               source(NATIVE / "planning/core/query_capabilities.h"), re.MULTILINE)
    expected_features = {re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper(): int(bit)
                         for name, bit in query_features}
    c_features = {name: int(bit) for name, bit in re.findall(
        r"RGN_QUERY_FEATURE_(\w+) = 1U << (\d+)U", source(NATIVE / "native_api.h"))}
    java_features = {name: bit for bit, name in enumerate(re.findall(
        r"^\s+([A-Z][A-Z_]+)\s*[,;]?\s*$", source(JAVA / "navigation/query/QueryFeature.java"), re.MULTILINE))}
    if not expected_features or expected_features != c_features or expected_features != java_features:
        failures.append("Query feature bit identities differ across C++/C/Java")
    operations = ["FILTER", "TRAVERSAL_COST", "HEURISTIC"]
    java_ops = re.findall(r"^\s+(FILTER|TRAVERSAL_COST|HEURISTIC)[,;]?\s*$",
                         source(JAVA / "navigation/query/QueryPolicyOperation.java"), re.MULTILINE)
    c_ops = {name: int(value) for name, value in re.findall(
        r"RGN_QUERY_POLICY_(FILTER|TRAVERSAL_COST|HEURISTIC) = (\d+)", source(NATIVE / "native_api.h"))}
    if java_ops != operations or c_ops != dict(zip(operations, range(3))):
        failures.append("Query policy operation identities differ across C/Java")
    # Persistence is a consumer of the same value policy, not a second partial configuration.
    editor_codec = source(ROOT / "modules/rgn-studio/src/serialization/settings_json.h")
    editor_policies = {}
    for policy in ("SearchPolicy", "TraversalPolicy", "PostProcessPolicy", "TrajectoryPolicy", "HierarchyPolicy", "KinematicLimits", "QueryPathPolicy"):
        declarations = block(source(NATIVE / "planning/core/query_options.h"), f"struct {policy} {{", "\n};").split("[[nodiscard]]", 1)[0]
        fields = set(re.findall(r"^\s*[\w:<>]+\s+(\w+)\s*(?:\{|;)", declarations, re.MULTILINE))
        match = re.search(r"NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT\(\s*" + policy + r"\s*,([^)]*)\)", editor_codec)
        serialized = set(re.findall(r"\b\w+\b", match.group(1))) if match else set()
        if not fields or fields != serialized:
            failures.append(f"Editor {policy} persistence differs: {sorted(fields ^ serialized)}")
        editor_policies[policy] = sorted(serialized)
    return {"schema_version": 1, "passed": not failures, "c_dispatch_entries": len(entries),
            "editor_policies": editor_policies, "query_features": expected_features,
            "inspection": {"layers": native_layers, "fields": sorted(inspection_fields)},
            "java_helpers": len(methods), "configurations": configurations, "failures": failures,
            "scope": "C dispatch, query feature identities, avoidance/motion model configurations and inspection requests/layers; runtime semantics require the FFM suite; audited C++ service scope and explicit limitations are documented in docs/extensibility_audit.md."}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    result = audit()
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    for failure in result["failures"]:
        print(failure)
    print(f"Java parity: {result['c_dispatch_entries']} C entries, {len(result['configurations'])} configurations; "
          + ("passed" if result["passed"] else "FAILED"))
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
