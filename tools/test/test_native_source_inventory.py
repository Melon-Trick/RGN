"""Configure-local source inventories preserve the native glob and regeneration contract."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

from development import ROOT, resolve_tool


class NativeSourceInventoryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        cmake_root = Path(os.environ.get("RGN_ARCHITECTURE_CMAKE", ROOT / "modules/rgn-engine/cmake"))
        self.helper = cmake_root / "source_inventory.cmake"
        self.cmake = resolve_tool("cmake", os.environ.get("CMAKE"))
        self.ninja = shutil.which("ninja") or str(ROOT / "build/toolchains/editor-build-tools/bin/ninja.exe")

    def write(self, relative, contents="// fixture\n"):
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(contents, encoding="utf-8")
        return path

    def configure(self, body):
        self.write("CMakeLists.txt", f'''cmake_minimum_required(VERSION 3.25)
project(source_inventory NONE)
include("{self.helper.as_posix()}")
set(root "${{CMAKE_CURRENT_SOURCE_DIR}}")
{body}
''')
        return self.run_cmake("-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={self.ninja}",
                              "-S", str(self.root), "-B", str(self.root / "out"))

    def run_cmake(self, *arguments):
        result = subprocess.run([self.cmake, *arguments], capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result.stdout + result.stderr

    def test_nested_external_empty_and_case_roots_match_original_globs(self):
        for name in ("owned/api.h", "owned/code.cpp", "owned/UPPER.H", "owned/UPPER.CPP",
                     "owned/sub/local.h", "owned/sub/deep/code.cpp", "owned/submarine/other.h",
                     "owned/ignored.hpp", "owned/ignored.cc", "owned/.hidden/a.h",
                     "owned/directory.h/child.cpp", "external/other.cpp",
                     "owned/pattern[a]/literal.h", "owned/patterna/matched.cpp"):
            self.write(name)
        self.configure('''
rgn_capture_source_inventory(captured "${root}/owned")
foreach(directory IN ITEMS "${root}/owned" "${root}/owned/sub" "${root}/owned/sub/deep"
        "${root}/owned/submarine" "${root}/owned/missing" "${root}/external"
        "${root}/owned/sub/.." "${root}/owned/" "${root}/OWNED/SUB"
        "${root}/owned/pattern[a]" "${root}/owned/pattern?" "${root}/owned/pattern*")
    file(GLOB_RECURSE expected CONFIGURE_DEPENDS "${directory}/*.h" "${directory}/*.cpp")
    rgn_sources_from_inventory(actual "${directory}" captured)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Glob mismatch at ${directory}: ${actual} != ${expected}")
    endif()
endforeach()
''')

    def test_multiple_inventories_and_scopes_are_independent(self):
        self.write("first/a.h")
        self.write("second/b.cpp")
        self.configure('''
rgn_capture_source_inventory(one "${root}/first")
rgn_capture_source_inventory(two "${root}/second")
function(check_snapshot inventory directory expected)
    rgn_sources_from_inventory(actual "${root}/${directory}" "${inventory}")
    if(NOT actual STREQUAL "${root}/${expected}")
        message(FATAL_ERROR "Snapshot escaped its passed owner: ${actual}")
    endif()
endfunction()
check_snapshot(one first first/a.h)
check_snapshot(two second second/b.cpp)
''')

    def test_build_reobserves_added_removed_and_previously_absent_trees(self):
        self.write("owned/a.h")
        self.configure('''
rgn_capture_source_inventory(captured "${root}/owned" "${root}/absent")
rgn_sources_from_inventory(first "${root}/owned" captured)
rgn_sources_from_inventory(second "${root}/absent" captured)
file(WRITE "${CMAKE_BINARY_DIR}/observed.txt" "${first};${second}")
''')
        new = self.write("owned/sub/added.cpp")
        absent = self.write("absent/new.h")
        self.run_cmake("--build", str(self.root / "out"))
        observed = (self.root / "out/observed.txt").read_text(encoding="utf-8")
        self.assertIn(new.as_posix(), observed)
        self.assertIn(absent.as_posix(), observed)
        new.unlink()
        absent.unlink()
        self.run_cmake("--build", str(self.root / "out"))
        observed = (self.root / "out/observed.txt").read_text(encoding="utf-8")
        self.assertNotIn(new.as_posix(), observed)
        self.assertNotIn(absent.as_posix(), observed)

    def test_mid_configure_mutation_keeps_cmake_consistency_refusal(self):
        self.write("owned/a.h")
        with self.assertRaisesRegex(self.failureException, "changed during the configuration run"):
            self.configure('''
rgn_capture_source_inventory(captured "${root}/owned")
file(WRITE "${root}/owned/new.cpp" "// generated fixture\\n")
rgn_capture_source_inventory(captured "${root}/owned")
''')

    def test_explicit_symlink_roots_preserve_traversal_and_retargeting(self):
        first = self.write("external/a.h").parent
        self.write("other/b.cpp")
        (self.root / "owned").mkdir()
        link = self.root / "owned/linked"
        try:
            link.symlink_to(first, target_is_directory=True)
        except OSError as error:
            self.skipTest(f"Host does not permit symlinks: {error}")
        body = '''
rgn_capture_source_inventory(captured "${root}/owned")
file(GLOB_RECURSE expected CONFIGURE_DEPENDS
    "${root}/owned/linked/*.h" "${root}/owned/linked/*.cpp")
rgn_sources_from_inventory(actual "${root}/owned/linked" captured)
if(NOT actual STREQUAL expected OR NOT actual)
    message(FATAL_ERROR "Explicit symlink traversal changed: ${actual} != ${expected}")
endif()
file(WRITE "${CMAKE_BINARY_DIR}/observed.txt" "${actual}")
'''
        self.configure(body)
        link.unlink()
        link.symlink_to(self.root / "other", target_is_directory=True)
        self.configure(body)
        observed = (self.root / "out/observed.txt").read_text(encoding="utf-8")
        self.assertIn("linked/b.cpp", observed)
        self.assertNotIn("linked/a.h", observed)


if __name__ == "__main__":
    unittest.main()
