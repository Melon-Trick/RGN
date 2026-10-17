"""Detect missing fields/setters in the motion configuration parity gate itself."""
import unittest
from unittest.mock import patch

import check_java_api_parity as parity


class ConfigurationParityTest(unittest.TestCase):
    def test_current_contracts(self):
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
