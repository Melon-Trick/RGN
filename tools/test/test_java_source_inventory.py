"""The SDK source inventory follows the current Java owner, not generated/retired trees."""

from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "lint"))
import audit_method_duplication as inventory


class JavaSourceInventory(unittest.TestCase):
    def test_only_the_current_owner_enters_the_source_inventory(self):
        names = ["modules/rgn-java/src/main/java/A.java", "modules/rgn-java/src/test/java/B.java",
                 "bindings/java/src/main/java/A.java", "modules/rgn-java/build/A.java",
                 "test/integrations/vendor/A.java", "modules/rgn-java/src/main/java/Missing.java",
                 "modules/rgn-engine/src/a.cpp", "native/src/a.cpp", "modules/rgn-java/src/main/java/A.java"]
        names.extend(["modules/rgn-studio/src/b.cpp", "tools/editor/src/b.cpp"])
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name in names:
                if name.endswith("Missing.java"):
                    continue
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.touch()
            result = SimpleNamespace(stdout="\0".join(names).encode())
            with patch.object(inventory, "ROOT", root), patch.object(inventory.subprocess, "run", return_value=result):
                self.assertEqual(inventory.source_files(),
                                 ["modules/rgn-engine/src/a.cpp", "modules/rgn-java/src/main/java/A.java",
                                  "modules/rgn-java/src/test/java/B.java", "modules/rgn-studio/src/b.cpp"])

    def test_source_roles_survive_the_owner_relocation(self):
        self.assertEqual(inventory.scope("modules/rgn-studio/src/b.cpp"), "support")
        self.assertEqual(inventory.scope("modules/rgn-java/src/main/java/A.java"), "production")
        for source_set in ("test", "nativeIntegrationTest", "testFixtures"):
            self.assertEqual(inventory.scope(f"modules/rgn-java/src/{source_set}/java/A.java"), "verification")

    def test_the_real_inventory_contains_every_current_java_source_once(self):
        module = inventory.ROOT / "modules/rgn-java/src"
        expected = sorted(path.relative_to(inventory.ROOT).as_posix() for path in module.rglob("*.java"))
        self.assertTrue(expected)
        actual = inventory.source_files()
        self.assertEqual([name for name in actual if name.startswith("modules/rgn-java/src/")], expected)
        self.assertFalse(any(name.startswith("bindings/java/") for name in actual))


if __name__ == "__main__":
    unittest.main()
