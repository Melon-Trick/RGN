"""Detect missing fields/setters in the motion configuration parity gate itself."""
import unittest
from pathlib import Path
import tempfile
from unittest.mock import patch

import check_java_api_parity as parity


class ConfigurationParityTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # A mutation audits use F discovered input files containing S characters.
        # Read the real checkout once and preserve its complete preflight result.
        # In-memory overlays then reuse those immutable fixture contents: repeated
        # fixture I/O falls from O(A*S) to O(S), with O(S+F) retained memory. The
        # isolated on-disk snapshot is still O(S+F); discovery and parsing remain
        # O(A*F) and O(A*S). This changes constants/I/O only, not audit complexity.
        # Allocation, copying, regex execution and temporary cleanup remain costs.
        # Production audit() still takes fresh per-call inputs. The two real file
        # mutation/discovery tests below explicitly use the original disk reader,
        # so this fixture cannot hide stale cross-audit caches or missing inputs.
        # Measurements: test/benchmarks/reports/java-parity-mutation-inputs-20261025/.
        inputs = {}
        read = parity.source

        def capture(path):
            text = read(path)
            inputs[path] = text
            return text

        with patch.object(parity, "source", capture):
            cls.real_contract = parity.audit()
        temporary = tempfile.TemporaryDirectory(prefix="rgn-parity-mutations-")
        cls.addClassCleanup(temporary.cleanup)
        root = Path(temporary.name)
        snapshot = {}
        for path, text in inputs.items():
            target = root / path.relative_to(parity.ROOT)
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(text, encoding="utf-8")
            snapshot[target] = text
        locations = patch.multiple(
            parity, ROOT=root,
            JAVA=root / parity.JAVA.relative_to(parity.ROOT),
            NATIVE=root / parity.NATIVE.relative_to(parity.ROOT),
        )
        locations.start()
        cls.addClassCleanup(locations.stop)
        cls.disk_source = staticmethod(read)
        contents = patch.object(parity, "source", snapshot.__getitem__)
        contents.start()
        cls.addClassCleanup(contents.stop)

    def test_current_contracts(self):
        self.assertTrue(self.real_contract["passed"], self.real_contract["failures"])
        self.assertTrue(parity.audit()["passed"])

    def test_source_changes_are_visible_between_audits(self):
        with patch.object(parity, "source", self.disk_source):
            path = parity.JAVA / "navigation/steering/SteeringMode.java"
            original = path.read_text(encoding="utf-8")
            self.assertIn("EVADE(5)", original)
            self.assertTrue(parity.audit()["passed"])
            try:
                path.write_text(original.replace("EVADE(5)", "EVADE(9)"), encoding="utf-8")
                self.assertFalse(parity.audit()["passed"])
            finally:
                path.write_text(original, encoding="utf-8")
            self.assertTrue(parity.audit()["passed"])

    def test_new_call_files_are_discovered_between_audits(self):
        with patch.object(parity, "source", self.disk_source):
            path = parity.JAVA / "internal/calls/ParityMutationProbe.java"
            self.assertFalse(path.exists())
            try:
                path.write_text("final class ParityMutationProbe { public static void unmappedProbe() {} }",
                                encoding="utf-8")
                report = parity.audit()
                self.assertFalse(report["passed"])
                self.assertTrue(any("helper has no production caller: unmappedProbe" in failure
                                    for failure in report["failures"]))
            finally:
                path.unlink(missing_ok=True)
            self.assertTrue(parity.audit()["passed"])

    def test_arrival_mode_requires_native_registration(self):
        read = parity.source

        def changed(path):
            text = read(path)
            if path.name == "navigation_arrival_layout.cpp":
                return text.replace("NavigationArrivalLayoutAlgorithm::tangentGrid", "NavigationArrivalLayoutAlgorithm::removed")
            return text

        with patch.object(parity, "source", changed):
            report = parity.audit()
            self.assertFalse(report["passed"])
            self.assertTrue(any("NavigationArrivalLayoutAlgorithm" in failure for failure in report["failures"]))

    def test_prediction_mode_requires_registration_and_transport_identities(self):
        read = parity.source
        changes = (
            ("algorithms.cpp", "MovementPredictionMode::brakingPrefix", "MovementPredictionMode::removed"),
            ("MovementPredictionMode.java", "BRAKING_PREFIX(1)", "BRAKING_PREFIX(9)"),
            ("native_api.h", "RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX = 1", "RGN_MOVEMENT_PREDICTION_BRAKING_PREFIX = 9"),
        )
        for filename, old, new in changes:
            with self.subTest(filename=filename):
                def changed(path):
                    text = read(path)
                    if path.name == filename and old in text:
                        return text.replace(old, new)
                    return text
                with patch.object(parity, "source", changed):
                    report = parity.audit()
                    self.assertFalse(report["passed"])
                    self.assertTrue(any("MovementPredictionMode" in failure for failure in report["failures"]))

    def test_ground_partitions_require_registration_and_transport_identities(self):
        read = parity.source
        changes = (
            ("strategies.cpp", "GroundRegionPartitioning::layers,", "GroundRegionPartitioning::monotone,"),
            ("GroundRegionPartitioning.java", "LAYERS(2)", "LAYERS(7)"),
            ("native_api.h", "RGN_GROUND_REGION_PARTITIONING_LAYERS = 2", "RGN_GROUND_REGION_PARTITIONING_LAYERS = 7"),
            ("ground_navigation_provider.h", "    layers,\n", "    layers,\n    unregistered,\n"),
        )
        for filename, old, new in changes:
            with self.subTest(filename=filename):
                mutated = []

                def changed(path):
                    text = read(path)
                    if path.name == filename and old in text:
                        mutated.append(path)
                        return text.replace(old, new)
                    return text

                with patch.object(parity, "source", changed):
                    report = parity.audit()
                    self.assertTrue(mutated, "the intended declaration was actually changed")
                    self.assertFalse(report["passed"])
                    self.assertTrue(any("GroundRegionPartitioning" in failure
                                        for failure in report["failures"]))

    def test_visibility_policy_requires_registration_and_transport_identities(self):
        read = parity.source
        changes = (
            ("stationary_ground.cpp", "StationaryVisibilityPolicy::deferred,", "StationaryVisibilityPolicy::materialized,"),
            ("StationaryVisibilityPolicy.java", "    DEFERRED", "    UNKNOWN"),
            ("native_api.h", "RGN_STATIONARY_VISIBILITY_DEFERRED = 1", "RGN_STATIONARY_VISIBILITY_DEFERRED = 7"),
            ("navigation_stationary_ground.h", "    deferred\n", "    deferred,\n    unregistered\n"),
        )
        for filename, old, new in changes:
            with self.subTest(filename=filename):
                mutated = []

                def changed(path):
                    text = read(path)
                    if path.name == filename and old in text:
                        mutated.append(path)
                        return text.replace(old, new)
                    return text

                with patch.object(parity, "source", changed):
                    report = parity.audit()
                    self.assertTrue(mutated, "the intended declaration was actually changed")
                    self.assertFalse(report["passed"])
                    self.assertTrue(any("StationaryVisibilityPolicy" in failure for failure in report["failures"]))

    def test_trajectory_results_preserve_protocol_identities(self):
        read = parity.source
        changes = (
            ("trajectory_segment_query.h", "    rejected,", "    rejected = 42,"),
            ("TrajectorySegmentStatus.java", "REJECTED(1)", "REJECTED(42)"),
            ("native_api.h", "    RGN_TRAJECTORY_SEGMENT_REJECTED,", "    RGN_TRAJECTORY_SEGMENT_REJECTED = 42,"),
        )
        for filename, old, new in changes:
            with self.subTest(filename=filename):
                def changed(path):
                    text = read(path)
                    if path.name == filename:
                        self.assertIn(old, text)
                        return text.replace(old, new)
                    return text
                with patch.object(parity, "source", changed):
                    report = parity.audit()
                    self.assertFalse(report["passed"])
                    self.assertTrue(any("TrajectorySegmentStatus" in item for item in report["failures"]))

    def test_movement_preparation_results_preserve_protocol_identities(self):
        read = parity.source
        for filename, old, new in (
            ("movement_preparation.h", "    noPath,", "    noPath = 42,"),
            ("MovementPreparationStatus.java", "NO_PATH(1)", "NO_PATH(42)"),
            ("native_api.h", "    RGN_MOVEMENT_PREPARATION_NO_PATH,", "    RGN_MOVEMENT_PREPARATION_NO_PATH = 42,"),
        ):
            with self.subTest(filename=filename):
                def changed(path):
                    text = read(path)
                    if path.name == filename:
                        self.assertIn(old, text)
                        return text.replace(old, new)
                    return text
                with patch.object(parity, "source", changed):
                    report = parity.audit()
                    self.assertFalse(report["passed"])
                    self.assertTrue(any("MovementPreparationStatus" in item for item in report["failures"]))

    def test_arrival_placement_modes_require_registration_and_transport_identities(self):
        read = parity.source
        changes = (
            ("navigation_arrival_placement.cpp", "NavigationArrivalPlacementAlgorithm::minimumCostPerimeter,", "NavigationArrivalPlacementAlgorithm::tangentGrid,"),
            ("ArrivalPlacementAlgorithm.java", "MINIMUM_COST_PERIMETER(1)", "MINIMUM_COST_PERIMETER(9)"),
            ("native_api.h", "RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER", "RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER = 9"),
        )
        for name, needle, replacement in changes:
            with self.subTest(source=name):
                def changed(path):
                    text = read(path)
                    if path.name == name:
                        self.assertIn(needle, text)
                        return text.replace(needle, replacement)
                    return text
                with patch.object(parity, "source", changed):
                    report = parity.audit()
                    self.assertFalse(report["passed"])
                    self.assertTrue(any("NavigationArrivalPlacementAlgorithm" in failure for failure in report["failures"]))

    def test_editor_policy_codec_remains_covered_after_package_moves(self):
        read = parity.source

        def changed(path):
            text = read(path)
            if path.name == "settings_json.h":
                self.assertIn("fixedTraversalCost", text)
                return text.replace("fixedTraversalCost", "removedTraversalCost")
            return text

        with patch.object(parity, "source", changed):
            report = parity.audit()
            self.assertFalse(report["passed"])
            self.assertTrue(any("Editor TraversalPolicy persistence differs" in failure
                                for failure in report["failures"]))

    def test_shared_context_remains_part_of_dispatch_coverage(self):
        read = parity.source

        def changed(path):
            text = read(path)
            if path.name == "NativeCallContext.java":
                self.assertIn("NativeAbi.Api.GET_VERSION", text)
                return text.replace("NativeAbi.Api.GET_VERSION", "NativeAbi.Api.REMOVED_ENTRY")
            return text

        with patch.object(parity, "source", changed):
            self.assertFalse(parity.audit()["passed"])

    def test_removed_configuration_fields_and_setters(self):
        read = parity.source
        mutations = (
            ("composition.cpp", "NavigationReservationCbsBudgetMode::timeAndMemory,",
             "NavigationReservationCbsBudgetMode::fixed,"),
            ("ReservationCbsBudgetMode.java", "TIME_AND_MEMORY(1)", "TIME_AND_MEMORY(9)"),
            ("native_api.h", "RGN_RESERVATION_CBS_BUDGET_TIME_AND_MEMORY\n",
             "RGN_RESERVATION_CBS_BUDGET_TIME_AND_MEMORY = 9"),
            ("algorithms.h", "NavigationReservationCbsSearchAlgorithm::boundedArrival,",
             "NavigationReservationCbsSearchAlgorithm::exact,"),
            ("ReservationCbsSearchAlgorithm.java", "BOUNDED_ARRIVAL(1)", "BOUNDED_ARRIVAL(9)"),
            ("native_api.h", "RGN_RESERVATION_CBS_SEARCH_BOUNDED_ARRIVAL = 1",
             "RGN_RESERVATION_CBS_SEARCH_BOUNDED_ARRIVAL = 9"),
            ("SixDofMotionConfig.java", "float gravityScale", "float unknownScale"),
            ("SixDofMotionSetup.java", " gravityScale(", " unknownScale("),
            ("motion_model_setup.h", "& gravityScale(", "& unknownScale("),
            ("native_api.h", "float gravity_scale;", "float unknown_scale;"),
            ("ReservationExecution.java", "Vec3 centerOffset", "Vec3 unknownOffset"),
            ("navigation_reservation_execution.h", "Vec3 centerOffset", "Vec3 unknownOffset"),
            ("NavigationAgentSetup.java", " reservations(", " unknownReservations("),
            ("navigation_agent_setup.h", " reservations(", " unknownReservations("),
            ("native_api.h", "const RgnVec3* center_offset);", "const RgnVec3* unknown_offset);"),
            ("MotionScheduleConfig.java", "float timeStep", "float missingTimeStep"),
            ("MotionScheduleSetup.java", " step(", " missingStep("),
            ("ReservationRecoveryConfig.java", "float trackingMargin", "float missingMargin"),
            ("ReservationRecoverySetup.java", " agents(", " missingAgents("),
            ("navigation_reservation_recovery.h", "& points(", "& missingPoints("),
            ("MovementControllerConfig.java", "long maximumPredictionSteps", "long missingPredictionSteps"),
            ("movement_controller.h", "& predictionSteps(", "& missingPredictionSteps("),
            ("native_api.h", "uint64_t maximum_prediction_steps;", "uint64_t missing_prediction_steps;"),
        )
        for filename, before, after in mutations:
            with self.subTest(filename=filename):
                def changed(path):
                    text = read(path)
                    if path.name == filename:
                        self.assertIn(before, text)
                        return text.replace(before, after)
                    return text
                with patch.object(parity, "source", changed):
                    self.assertFalse(parity.audit()["passed"])

    def test_algorithm_registration_and_binding_drift(self):
        read = parity.source
        mutations = (
            ("layout_algorithms.cpp", "NavigationFormationShape::circle,", "NavigationFormationShape::line,"),
            ("search_policies.cpp", "IncrementalAlgorithm::dStarLite,", "IncrementalAlgorithm::reverseLpa,"),
            ("search_policies.cpp", "IncrementalAlgorithm::batchBellmanFord,", "IncrementalAlgorithm::unregistered,"),
            ("steering_algorithms.cpp", "SteeringMode::evade,", "SteeringMode::flee,"),
            ("smoothing_algorithms.cpp", "SmoothingCurve::naturalCubicSpline,", "SmoothingCurve::polyline,"),
            ("smoothing_algorithms.cpp", "SmoothingOptimizer::gradientDescent,", "SmoothingOptimizer::none,"),
            ("search_strategy.cpp", "SearchAlgorithm::dijkstra,", "SearchAlgorithm::aStar,"),
            ("SteeringMode.java", "EVADE(5)", "EVADE(9)"),
            ("AvoidanceIntentStatus.java", "CONFLICT(6)", "CONFLICT(9)"),
            ("AvoidanceAdmission.java", "FORECAST(2)", "FORECAST(7)"),
            ("native_api.h", "RGN_STEERING_EVADE = 5", "RGN_STEERING_EVADE = 9"),
            ("SearchAlgorithm.java", "DIJKSTRA", "UNREGISTERED"),
            ("steering_intent.h", "    matchVelocity\n", "    matchVelocity,\n    unregistered\n"),
            ("steering_intent.h", "    stop,", "    stop = 8,"),
        )
        for filename, before, after in mutations:
            with self.subTest(filename=filename):
                def changed(path):
                    text = read(path)
                    if path.name == filename:
                        self.assertIn(before, text)
                        return text.replace(before, after)
                    return text
                with patch.object(parity, "source", changed):
                    self.assertFalse(parity.audit()["passed"])


if __name__ == "__main__":
    unittest.main()
