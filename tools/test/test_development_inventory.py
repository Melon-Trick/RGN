"""The explicit feedback read-set must not silently become a global scan."""
from contextlib import redirect_stderr, redirect_stdout
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import development
from development_inventory import changed_files, declared_paths, diff_command, path_arguments


class InventoryContracts(unittest.TestCase):
    def test_subset_requires_explicit_scopes_and_paths(self):
        for scopes in (None, [], ["auto"], ["auto", "docs"]):
            with self.subTest(scopes=scopes), self.assertRaises(ValueError):
                declared_paths(["README.md"], scopes)
        for paths in ([], [""], ["."], [".."], ["a/../b"], ["/tmp/a"],
                      ["C:\\a"], ["\\\\host\\share"], [":(glob)*"], ["a\0b"]):
            with self.subTest(paths=paths), self.assertRaises(ValueError):
                declared_paths(paths, ["docs"])
        self.assertIsNone(declared_paths(None, None))
        with self.assertRaises(ValueError):
            path_arguments([])

    def test_normalized_paths_are_literal_and_deduplicated(self):
        paths = declared_paths(["src\\[x].h", "new file.py", "src/[x].h"], ["docs"])
        self.assertEqual(paths, ["new file.py", "src/[x].h"])
        self.assertEqual(path_arguments(paths),
                         ["--", ":(top,literal)new file.py", ":(top,literal)src/[x].h"])
        self.assertEqual(diff_command("HEAD", paths=paths)[-3:], path_arguments(paths))

    def test_real_git_preserves_scoped_rename_deletion_and_untracked(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)

            def git(*args):
                subprocess.run(["git", "-C", str(root), *args], check=True, capture_output=True)

            git("init")
            for name in ("old.h", "deleted.h", "unrelated.h", "[x].h", "x.h"):
                (root / name).write_text("original\n", encoding="utf-8")
            (root / "binary.bin").write_bytes(b"\0original\n")
            git("add", ".")
            git("-c", "user.name=Regression", "-c", "user.email=regression@example.invalid",
                "-c", "commit.gpgsign=false", "commit", "-m", "fixture")
            git("mv", "old.h", "new.h")
            (root / "deleted.h").unlink()
            for name in ("[x].h", "x.h", "unrelated.h", "new file.py", "other.py"):
                (root / name).write_text("changed\n", encoding="utf-8")
            (root / "binary.bin").write_bytes(b"\0changed\n")
            paths = declared_paths(["old.h", "new.h", "deleted.h", "[x].h", "new file.py",
                                    "binary.bin"], ["docs"])
            self.assertEqual(changed_files("HEAD", root, paths, 30),
                             ["[x].h", "binary.bin", "deleted.h", "new file.py", "new.h", "old.h"])
            self.assertEqual(changed_files("HEAD", root, ["[x].h"], 30), ["[x].h"])
            self.assertIn("unrelated.h", changed_files("HEAD", root, timeout=30))
            git("config", "core.whitespace", "trailing-space")
            (root / "new.h").write_text("bad \n", encoding="utf-8")
            for paths, expected in ((["[x].h"], 0), (["new.h"], 2)):
                result = subprocess.run(diff_command("HEAD", root, paths), capture_output=True)
                self.assertEqual(result.returncode, expected, result.stdout)

    def test_numstat_paths_preserve_tabs_and_newlines(self):
        # Legal Git path payloads, independent of local filesystem restrictions.
        with patch("development_inventory.subprocess.check_output",
                   side_effect=[b"1\t2\ttab\tname.h\0-\t-\tline\nname.bin\0", b""]):
            self.assertEqual(changed_files("HEAD", paths=["src"], timeout=7),
                             ["line\nname.bin", "tab\tname.h"])

    def test_discovery_timeout_propagates_without_retry(self):
        with patch("development_inventory.subprocess.check_output",
                   side_effect=subprocess.TimeoutExpired("git", 7)) as run:
            with self.assertRaises(subprocess.TimeoutExpired):
                changed_files("HEAD", paths=["a.h"], timeout=7)
        run.assert_called_once()
        self.assertEqual(run.call_args.kwargs["timeout"], 7)

    def test_read_only_diff_keeps_index_even_when_unrelated_stats_are_stale(self):
        for paths in (["owned.h"], None):
            with self.subTest(paths=paths), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)

                def git(*args):
                    return subprocess.run(["git", "-C", str(root), *args],
                                          check=True, capture_output=True)

                git("init")
                for name in ("owned.h", "unrelated.h"):
                    (root / name).write_text("original\n", encoding="utf-8")
                git("add", ".")
                git("-c", "user.name=Regression", "-c", "user.email=regression@example.invalid",
                    "-c", "commit.gpgsign=false", "commit", "-m", "fixture")
                for name in ("owned.h", "unrelated.h"):
                    entry = root / name
                    stamp = entry.stat()
                    os.utime(entry, ns=(stamp.st_atime_ns, stamp.st_mtime_ns + 2_000_000_000))
                index = root / ".git/index"
                before = index.read_bytes()
                self.assertEqual(changed_files("HEAD", root, paths, 30), [])
                self.assertEqual(index.read_bytes(), before,
                                 "read-only discovery must not refresh unrelated index entries")
                (root / "owned.h").write_text("changed \n", encoding="utf-8")
                self.assertEqual(changed_files("HEAD", root, paths, 30), ["owned.h"])
                self.assertEqual(index.read_bytes(), before)
                git("config", "core.whitespace", "trailing-space")
                diff = subprocess.run(diff_command("HEAD", root, paths), capture_output=True)
                self.assertEqual(diff.returncode, 2, diff.stdout)
                self.assertEqual(index.read_bytes(), before,
                                 "whitespace checking must preserve the caller's index too")

    def test_cli_records_subset_and_checks_the_same_diff_without_native_work(self):
        with tempfile.TemporaryDirectory() as directory:
            argv = ["development.py", "--scope", "docs", "--path", "tools/test/[x].py",
                    "--output", directory]
            with patch.object(sys, "argv", argv), redirect_stdout(io.StringIO()), \
                    patch.object(development, "changed_files", return_value=["tools/test/[x].py"]) as scan, \
                    patch.object(development.Report, "run", return_value="head") as run, \
                    patch.object(development, "native_steps") as native, \
                    patch.object(development, "java_steps") as java:
                self.assertEqual(development.main(), 0)
            native.assert_not_called()
            java.assert_not_called()
            scan.assert_called_once_with("HEAD", paths=["tools/test/[x].py"], timeout=1800)
            self.assertEqual(run.call_args_list[0].args[1][-2:],
                             ["--", ":(top,literal)tools/test/[x].py"])
            record = json.loads(next(Path(directory).rglob("regression.json")).read_text())
            self.assertEqual(record["change_inventory"], "declared-paths")
            self.assertEqual(record["declared_paths"], ["tools/test/[x].py"])
            self.assertTrue(record["passed"])

    def test_bad_subset_and_timeout_refuse_before_build(self):
        for argv, exception in ((["development.py", "--path", "README.md"], None),
                                (["development.py", "--scope", "docs"], subprocess.TimeoutExpired("git", 7))):
            with patch.object(sys, "argv", argv), redirect_stderr(io.StringIO()), \
                    patch.object(development, "changed_files", side_effect=exception) as scan, \
                    patch.object(development, "native_steps") as native:
                with self.assertRaises(SystemExit) as error:
                    development.main()
                self.assertEqual(error.exception.code, 2)
            native.assert_not_called()
            if exception is None:
                scan.assert_not_called()


if __name__ == "__main__":
    unittest.main()
