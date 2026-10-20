"""Reject architectural back edges without interpreting documentation as code."""

import json
import unittest

from check_java_transport import POLICY, audit, check


class JavaTransportTests(unittest.TestCase):
    def test_repository(self):
        self.assertEqual(audit(), [])

    def test_cbs_transport_and_consumers_are_owned(self):
        policy = json.loads(POLICY.read_text(encoding="utf-8"))["packages"]
        sources = {f"internal/{owner}/Consumer.java":
                   "import fr.vriege.rgn.internal.coordination.cbs.NativeCbsQuery;"
                   for owner in ("coordination/catalog", "coordination/formation",
                                 "coordination/playback", "coordination/reservation",
                                 "coordination/traffic", "motion/execution")}
        sources["internal/coordination/cbs/NativeCbsQuery.java"] = """
            import fr.vriege.rgn.internal.calls.NativeFunctions;
            import fr.vriege.rgn.internal.execution.NativeExecutionControl;
            import fr.vriege.rgn.internal.framework.abi.NativeAbi;
            import fr.vriege.rgn.internal.framework.memory.NativeStructures;
        """
        self.assertEqual(check(sources, policy), [])

    def test_cbs_transport_cannot_depend_on_its_consumers(self):
        policy = json.loads(POLICY.read_text(encoding="utf-8"))["packages"]
        for owner in ("catalog", "formation", "playback", "reservation", "traffic"):
            self.assertTrue(check({"internal/coordination/cbs/Bad.java":
                                   f"import fr.vriege.rgn.internal.coordination.{owner}.Bad;"}, policy))
        self.assertTrue(check({"internal/coordination/cbs/Bad.java":
                               "import fr.vriege.rgn.internal.motion.execution.Bad;"}, policy))

    def test_movement_preparation_uses_lower_level_control_and_constraint_ports(self):
        policy = json.loads(POLICY.read_text(encoding="utf-8"))["packages"]
        self.assertEqual(check({"internal/motion/schedule/NativeMovementPreparation.java": """
            import fr.vriege.rgn.internal.execution.NativeExecutionControl;
            import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
        """}, policy), [])
        # Neither shared lower-level owner may acquire its schedule consumer.
        for owner in ("execution", "motion/constraints"):
            self.assertTrue(check({f"internal/{owner}/Bad.java":
                                   "import fr.vriege.rgn.internal.motion.schedule.NativeMovementPreparation;"},
                                  policy))

    def test_memory_cannot_import_domain_policy(self):
        self.assertTrue(check({"internal/framework/memory/Bad.java":
                               "import fr.vriege.rgn.navigation.AgentProfile;"}))

    def test_qualified_reference_cannot_bypass_boundary(self):
        self.assertTrue(check({"internal/framework/memory/Bad.java":
                               "var value = fr.vriege.rgn.internal.NativeFunctions.class;"}))

    def test_layout_and_documentation_remain_allowed(self):
        self.assertEqual(check({"internal/framework/memory/Good.java": """
            package fr.vriege.rgn.internal.framework.memory;
            import fr.vriege.rgn.internal.framework.abi.NativeAbi;
            import static fr.vriege.rgn.internal.framework.abi.NativeAbi.StructureHeader.SIZE;
            // fr.vriege.rgn.navigation.AgentProfile
            String example = "fr.vriege.rgn.internal.NativeFunctions";
        """}), [])

    def test_geometry_cannot_depend_on_navigation(self):
        self.assertTrue(check({"internal/geometry/NativeGeometry.java":
                               "import fr.vriege.rgn.navigation.ground.GroundNavigation;"}))

    def test_aggregate_and_public_internal_packages_are_rejected(self):
        self.assertTrue(check({"internal/NativeMemory.java": "class NativeMemory {}"}))
        self.assertTrue(check({"module-info.java":
                               "exports fr.vriege.rgn.internal.framework.memory;"}))

    def test_flat_and_unknown_packages_are_rejected(self):
        policy = {"framework.abi": []}
        self.assertTrue(check({"internal/NewManager.java": "class NewManager {}"}, policy))
        self.assertTrue(check({"internal/unowned/Thing.java": "class Thing {}"}, policy))

    def test_feature_cannot_acquire_undeclared_dependency(self):
        source = {"internal/first/Adapter.java":
                  "import static fr.vriege.rgn.internal.second.Adapter.KEY;"}
        self.assertTrue(check(source, {"first": [], "second": []}))
        self.assertEqual(check(source, {"first": ["second"], "second": []}), [])

    def test_policy_cannot_admit_a_cycle(self):
        self.assertTrue(check({}, {"first": ["second"], "second": ["first"]}))

    def test_composition_root_cannot_reacquire_downcalls(self):
        for source in ("private MethodHandle newAlgorithm;", "NativeAbi.Api.NEW_FEATURE",
                       "NativeDowncalls.intCall(handle)"):
            self.assertTrue(check({"internal/calls/NativeFunctions.java": source}))

    def test_ownership_and_loading_do_not_depend_on_native_resources(self):
        for owner in ("ownership", "loading", "abi", "invocation"):
            self.assertTrue(check({f"internal/framework/{owner}/Helper.java":
                                   "import fr.vriege.rgn.runtime.NativeResource;"}))


if __name__ == "__main__":
    unittest.main()
