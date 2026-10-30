"""The Java launcher must reject non-owned output before touching native/source files."""

import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
SHELL = shutil.which("pwsh") or shutil.which("powershell")


@unittest.skipUnless(os.name == "nt" and SHELL, "Windows PowerShell launcher")
class JavaOutputSafety(unittest.TestCase):
    def rejected(self, relative, content):
        with tempfile.TemporaryDirectory(prefix="rgn-java-output-") as directory:
            output = Path(directory)
            sentinel = output / relative
            sentinel.parent.mkdir(parents=True, exist_ok=True)
            sentinel.write_bytes(content)
            result = subprocess.run(
                [SHELL, "-NoProfile", "-NonInteractive", "-File",
                 str(ROOT / "modules/rgn-java/run_tests.ps1"), "-SkipNativeBuild",
                 "-OutputRoot", str(output), "-NativeLibrary", str(output / "absent.dll"),
                 "-AbiLayoutTool", str(output / "absent.exe")],
                capture_output=True, timeout=30, check=False,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(b"Java OutputRoot", result.stdout + result.stderr)
            self.assertEqual(sentinel.read_bytes(), content)

    def test_native_build_is_preserved(self):
        self.rejected("CMakeCache.txt", b"native build sentinel\n")

    def test_non_class_file_in_output_is_preserved(self):
        self.rejected("main/application.java", b"source sentinel\n")


if __name__ == "__main__":
    unittest.main()
