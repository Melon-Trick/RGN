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
            import fr.vriege.beyondthestar.internal.NativeAbi;
            import static fr.vriege.beyondthestar.internal.NativeAbi.StructureHeader.SIZE;
            // fr.vriege.beyondthestar.navigation.AgentProfile
            String example = "fr.vriege.beyondthestar.internal.NativeFunctions";
        """}), [])

    def test_geometry_cannot_depend_on_navigation(self):
        self.assertTrue(check({"internal/NativeGeometry.java":
                               "import fr.vriege.beyondthestar.navigation.ground.GroundNavigation;"}))

    def test_aggregate_and_public_internal_packages_are_rejected(self):
        self.assertTrue(check({"internal/NativeMemory.java": "class NativeMemory {}"}))
        self.assertTrue(check({"module-info.java":
                               "exports fr.vriege.beyondthestar.internal.framework.memory;"}))


if __name__ == "__main__":
    unittest.main()
