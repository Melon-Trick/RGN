"""Native ownership guards must resolve includes before applying boundaries."""
import os
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from development import ROOT, resolve_tool


class NativeIncludeArchitectureTests(unittest.TestCase):
    def resolve_script(self, root, body):
        cmake_root = Path(os.environ.get("RGN_ARCHITECTURE_CMAKE", ROOT / "native/cmake"))
        driver = root / "resolve.cmake"
        driver.write_text(
            'cmake_minimum_required(VERSION 3.25)\n'
            f'include("{(cmake_root / "include_resolution.cmake").as_posix()}")\n'
            f'set(root "{root.as_posix()}")\n' + body, encoding="utf-8")
        trace = root / "trace.jsonl"
        result = subprocess.run(
            [resolve_tool("cmake", os.environ.get("CMAKE")), "--trace-format=json-v1",
             f"--trace-source={cmake_root / 'include_resolution.cmake'}",
             f"--trace-redirect={trace}", "-P", str(driver)],
            capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return [json.loads(line) for line in trace.read_text(encoding="utf-8").splitlines()]

    def test_system_include_does_not_canonicalize_unrelated_module_roots(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for directory in ("include/rgn/first", "internal/rgn/second", "src/first"):
                (root / directory).mkdir(parents=True)
            rows = self.resolve_script(root, '''
rgn_native_include_namespace(package access "${root}" "${root}/src/first/code.cpp" "vector")
if(NOT package STREQUAL "" OR NOT access STREQUAL "external")
    message(FATAL_ERROR "System include acquired an owned namespace")
endif()
''')
            canonicalizations = [row for row in rows if row.get("cmd") == "file"
                                 and row.get("args", [None])[0] == "REAL_PATH"]
            self.assertEqual(canonicalizations, [], "Unresolved system headers need no owned-root filesystem queries")

    def test_resolved_header_symlink_is_reobserved_between_calls(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            public = root / "include/rgn/first/api.h"
            private = root / "internal/rgn/second/private.h"
            link = root / "src/first/local.h"
            for path in (public, private, link):
                path.parent.mkdir(parents=True, exist_ok=True)
            public.write_text("// public\n", encoding="utf-8")
            private.write_text("// private\n", encoding="utf-8")
            try:
                link.symlink_to(private)
            except OSError as error:
                self.skipTest(f"Host does not permit symlinks: {error}")
            self.resolve_script(root, '''
rgn_native_include_namespace(package access "${root}" "${root}/src/first/code.cpp" "local.h")
if(NOT package STREQUAL "second" OR NOT access STREQUAL "internal")
    message(FATAL_ERROR "Private symlink target lost ownership")
endif()
file(REMOVE "${root}/src/first/local.h")
file(CREATE_LINK "${root}/include/rgn/first/api.h" "${root}/src/first/local.h" SYMBOLIC)
rgn_native_include_namespace(package access "${root}" "${root}/src/first/code.cpp" "local.h")
if(NOT package STREQUAL "first" OR NOT access STREQUAL "include")
    message(FATAL_ERROR "Retargeted symlink reused stale ownership")
endif()
''')

    def configure(self, spelling, *, public=False, allowed=False, bare_root=False, framework=False):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            cmake_root = Path(os.environ.get("RGN_ARCHITECTURE_CMAKE", ROOT / "native/cmake"))
            for name in ("validate_architecture.cmake", "include_resolution.cmake", "package_ownership.cmake",
                         "source_inventory.cmake"):
                source = cmake_root / name
                if not source.exists():
                    source = ROOT / "native/cmake" / name
                shutil.copyfile(source, root / name)
            consumer = root / ("include/rgn/first/api.h" if public else "src/first/code.cpp")
            private = root / "internal/rgn/second/private.h"
            for path in (consumer, private):
                path.parent.mkdir(parents=True, exist_ok=True)
            private.write_text("#pragma once\n", encoding="utf-8")
            consumer.write_text(f'#include "{spelling}"\n', encoding="utf-8")
            vendor = root / "vendor"
            vendor.mkdir()
            (vendor / "external.h").write_text("#pragma once\n", encoding="utf-8")
            includes = f'"{private.parent.as_posix()}"' if bare_root else ""
            dependency = 'set_property(TARGET first PROPERTY RGN_NATIVE_MODULE_DEPENDS second)' if allowed else ""
            (root / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.25)
project(include_boundary NONE)
add_library(first INTERFACE)
add_library(second INTERFACE)
set_property(GLOBAL PROPERTY RGN_NATIVE_BOUNDARIES first second)
set_property(GLOBAL PROPERTY RGN_NATIVE_BOUNDARY_first first)
set_property(GLOBAL PROPERTY RGN_NATIVE_BOUNDARY_second second)
set_property(GLOBAL PROPERTY RGN_NATIVE_NAMESPACE_first first)
set_property(GLOBAL PROPERTY RGN_NATIVE_NAMESPACE_second second)
set_property(TARGET first PROPERTY RGN_NATIVE_MODULE_OWNS first)
set_property(TARGET second PROPERTY RGN_NATIVE_MODULE_OWNS second)
set_property(TARGET first PROPERTY INCLUDE_DIRECTORIES {includes} "{vendor.as_posix()}")
{dependency}
include("${{CMAKE_CURRENT_SOURCE_DIR}}/validate_architecture.cmake")
''', encoding="utf-8")
            if framework:
                project = root / "CMakeLists.txt"
                text = project.read_text(encoding="utf-8")
                text = text.replace("RGN_NATIVE_BOUNDARIES first second", "RGN_NATIVE_BOUNDARIES framework second")
                text = text.replace("RGN_NATIVE_BOUNDARY_first first", "RGN_NATIVE_BOUNDARY_framework first")
                text = text.replace("RGN_NATIVE_NAMESPACE_first first", "RGN_NATIVE_NAMESPACE_first framework")
                project.write_text(text, encoding="utf-8")
            cmake = resolve_tool("cmake", os.environ.get("CMAKE"))
            ninja = shutil.which("ninja") or str(ROOT / "build/toolchains/editor-build-tools/bin/ninja.exe")
            result = subprocess.run([cmake, "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
                                     "-S", str(root), "-B", str(root / "out")],
                                    capture_output=True, text=True, check=False)
            return result.returncode, result.stdout + result.stderr

    def test_relative_private_dependency_cannot_bypass_owner(self):
        code, output = self.configure("../../internal/rgn/second/private.h")
        self.assertNotEqual(code, 0, output)
        self.assertIn("Architecture violation: first depends on second", output)

    def test_bare_private_dependency_cannot_bypass_owner(self):
        code, output = self.configure("private.h", bare_root=True)
        self.assertNotEqual(code, 0, output)
        self.assertIn("Architecture violation: first depends on second", output)

    def test_declared_relative_dependency_passes(self):
        code, output = self.configure("../../internal/rgn/second/private.h", allowed=True)
        self.assertEqual(code, 0, output)

    def test_public_relative_private_header_is_rejected(self):
        code, output = self.configure("../../../internal/rgn/second/private.h", public=True, allowed=True)
        self.assertNotEqual(code, 0, output)
        self.assertIn("includes private header", output)

    def test_unknown_owned_include_is_rejected(self):
        for spelling in ("rgn/second/missing.h", "private.h", "../missing.h"):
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
        code, output = self.configure("../../internal/rgn/second/private.h",
                                      allowed=True, framework=True)
        self.assertNotEqual(code, 0, output)
        self.assertIn("Technical framework depends on feature details", output)


if __name__ == "__main__":
    unittest.main()
