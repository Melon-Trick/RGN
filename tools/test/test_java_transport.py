"""Reject architectural back edges without interpreting documentation as code."""

import unittest

from check_java_transport import audit, check


class JavaTransportTests(unittest.TestCase):
    def test_repository(self):
        self.assertEqual(audit(), [])

    def test_memory_cannot_import_domain_policy(self):
        self.assertTrue(check({"internal/framework/memory/Bad.java":
                               "import fr.vriege.beyondthestar.navigation.AgentProfile;"}))

    def test_qualified_reference_cannot_bypass_boundary(self):
        self.assertTrue(check({"internal/framework/memory/Bad.java":
                               "var value = fr.vriege.beyondthestar.internal.NativeFunctions.class;"}))

    def test_layout_and_documentation_remain_allowed(self):
        self.assertEqual(check({"internal/framework/memory/Good.java": """
            package fr.vriege.beyondthestar.internal.framework.memory;
            import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
            import static fr.vriege.beyondthestar.internal.framework.abi.NativeAbi.StructureHeader.SIZE;
            // fr.vriege.beyondthestar.navigation.AgentProfile
            String example = "fr.vriege.beyondthestar.internal.NativeFunctions";
        """}), [])

    def test_geometry_cannot_depend_on_navigation(self):
        self.assertTrue(check({"internal/geometry/NativeGeometry.java":
                               "import fr.vriege.beyondthestar.navigation.ground.GroundNavigation;"}))

    def test_aggregate_and_public_internal_packages_are_rejected(self):
        self.assertTrue(check({"internal/NativeMemory.java": "class NativeMemory {}"}))
        self.assertTrue(check({"module-info.java":
                               "exports fr.vriege.beyondthestar.internal.framework.memory;"}))

    def test_flat_and_unknown_packages_are_rejected(self):
        policy = {"framework.abi": []}
        self.assertTrue(check({"internal/NewManager.java": "class NewManager {}"}, policy))
        self.assertTrue(check({"internal/unowned/Thing.java": "class Thing {}"}, policy))

    def test_feature_cannot_acquire_undeclared_dependency(self):
        source = {"internal/first/Adapter.java":
                  "import static fr.vriege.beyondthestar.internal.second.Adapter.KEY;"}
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
                                   "import fr.vriege.beyondthestar.runtime.NativeResource;"}))


if __name__ == "__main__":
    unittest.main()
