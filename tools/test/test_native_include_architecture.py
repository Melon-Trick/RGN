"""Native ownership guards must resolve includes before applying boundaries."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from development import ROOT, resolve_tool


class NativeIncludeArchitectureTests(unittest.TestCase):
    def configure(self, spelling, *, public=False, allowed=False, bare_root=False, framework=False):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            cmake_root = Path(os.environ.get("BTS_ARCHITECTURE_CMAKE", ROOT / "native/cmake"))
            for name in ("validate_architecture.cmake", "include_resolution.cmake", "package_ownership.cmake"):
                source = cmake_root / name
                if not source.exists():
                    source = ROOT / "native/cmake" / name
                shutil.copyfile(source, root / name)
            consumer = root / ("include/beyond_the_stars/first/api.h" if public else "src/first/code.cpp")
            private = root / "internal/beyond_the_stars/second/private.h"
            for path in (consumer, private):
                path.parent.mkdir(parents=True, exist_ok=True)
            private.write_text("#pragma once\n", encoding="utf-8")
            consumer.write_text(f'#include "{spelling}"\n', encoding="utf-8")
            vendor = root / "vendor"
            vendor.mkdir()
            (vendor / "external.h").write_text("#pragma once\n", encoding="utf-8")
            includes = f'"{private.parent.as_posix()}"' if bare_root else ""
            dependency = 'set_property(TARGET first PROPERTY BTS_NATIVE_MODULE_DEPENDS second)' if allowed else ""
            (root / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.25)
project(include_boundary NONE)
add_library(first INTERFACE)
add_library(second INTERFACE)
set_property(GLOBAL PROPERTY BTS_NATIVE_BOUNDARIES first second)
set_property(GLOBAL PROPERTY BTS_NATIVE_BOUNDARY_first first)
set_property(GLOBAL PROPERTY BTS_NATIVE_BOUNDARY_second second)
set_property(GLOBAL PROPERTY BTS_NATIVE_NAMESPACE_first first)
set_property(GLOBAL PROPERTY BTS_NATIVE_NAMESPACE_second second)
set_property(TARGET first PROPERTY BTS_NATIVE_MODULE_OWNS first)
set_property(TARGET second PROPERTY BTS_NATIVE_MODULE_OWNS second)
set_property(TARGET first PROPERTY INCLUDE_DIRECTORIES {includes} "{vendor.as_posix()}")
{dependency}
include("${{CMAKE_CURRENT_SOURCE_DIR}}/validate_architecture.cmake")
''', encoding="utf-8")
            if framework:
                project = root / "CMakeLists.txt"
                text = project.read_text(encoding="utf-8")
                text = text.replace("BTS_NATIVE_BOUNDARIES first second", "BTS_NATIVE_BOUNDARIES framework second")
                text = text.replace("BTS_NATIVE_BOUNDARY_first first", "BTS_NATIVE_BOUNDARY_framework first")
                text = text.replace("BTS_NATIVE_NAMESPACE_first first", "BTS_NATIVE_NAMESPACE_first framework")
                project.write_text(text, encoding="utf-8")
            cmake = resolve_tool("cmake", os.environ.get("CMAKE"))
            ninja = shutil.which("ninja") or str(ROOT / "build/toolchains/editor-build-tools/bin/ninja.exe")
            result = subprocess.run([cmake, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
                                     "-S", str(root), "-B", str(root / "out")],
                                    capture_output=True, text=True, check=False)
            return result.returncode, result.stdout + result.stderr

    def test_relative_private_dependency_cannot_bypass_owner(self):
        code, output = self.configure("../../internal/beyond_the_stars/second/private.h")
        self.assertNotEqual(code, 0, output)
        self.assertIn("Architecture violation: first depends on second", output)

    def test_bare_private_dependency_cannot_bypass_owner(self):
        code, output = self.configure("private.h", bare_root=True)
        self.assertNotEqual(code, 0, output)
        self.assertIn("Architecture violation: first depends on second", output)

    def test_declared_relative_dependency_passes(self):
        code, output = self.configure("../../internal/beyond_the_stars/second/private.h", allowed=True)
        self.assertEqual(code, 0, output)

    def test_public_relative_private_header_is_rejected(self):
        code, output = self.configure("../../../internal/beyond_the_stars/second/private.h", public=True, allowed=True)
        self.assertNotEqual(code, 0, output)
        self.assertIn("includes private header", output)

    def test_unknown_owned_include_is_rejected(self):
        for spelling in ("beyond_the_stars/second/missing.h", "private.h", "../missing.h"):
            with self.subTest(spelling=spelling):
                code, output = self.configure(spelling)
                self.assertNotEqual(code, 0, output)
                self.assertIn("Unresolved owned", output)

    def test_system_and_resolved_vendor_are_not_modules(self):
        for spelling in ("vector", "external.h", "../../vendor/external.h"):
            with self.subTest(spelling=spelling):
                code, output = self.configure(spelling)
                self.assertEqual(code, 0, output)

    def test_framework_cannot_acquire_even_a_declared_feature_dependency(self):
        code, output = self.configure("../../internal/beyond_the_stars/second/private.h",
                                      allowed=True, framework=True)
        self.assertNotEqual(code, 0, output)
        self.assertIn("Technical framework depends on feature details", output)


if __name__ == "__main__":
    unittest.main()
