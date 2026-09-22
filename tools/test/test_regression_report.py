"""Atomic reports remain readable while transient Windows readers release their handles."""
import ctypes
import json
import os
from pathlib import Path
import tempfile
import threading
import unittest
from unittest.mock import patch

from regression.core import Report


class ReportPublicationTests(unittest.TestCase):
    @unittest.skipUnless(os.name == "nt", "Windows sharing contract")
    def test_live_reader_delays_replacement_without_losing_report(self):
        from ctypes import wintypes

        kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD,
                                     wintypes.LPVOID, wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
        kernel.CreateFileW.restype = wintypes.HANDLE
        kernel.CloseHandle.argtypes = [wintypes.HANDLE]
        kernel.CloseHandle.restype = wintypes.BOOL
        with tempfile.TemporaryDirectory() as directory:
            report = Report(directory, generation=0)
            # Read/write sharing is allowed; FILE_SHARE_DELETE deliberately remains absent.
            handle = kernel.CreateFileW(str(report.path), 0x80000000, 3, None, 3, 128, None)
            self.assertNotEqual(handle, ctypes.c_void_p(-1).value)
            rejected = threading.Event()
            errors = []
            original = Path.replace

            def observe(path, destination):
                try:
                    return original(path, destination)
                except PermissionError:
                    rejected.set()
                    raise

            def save():
                try:
                    report.data["generation"] = 1
                    report.save()
                except OSError as error:
                    errors.append(error)

            with patch.object(Path, "replace", observe):
                worker = threading.Thread(target=save)
                worker.start()
                try:
                    self.assertTrue(rejected.wait(2), "real sharing violation was not exercised")
                    self.assertEqual(json.loads(report.path.read_text(encoding="utf-8"))["generation"], 0)
                finally:
                    kernel.CloseHandle(handle)
                    worker.join(3)
            self.assertFalse(worker.is_alive())
            self.assertEqual(errors, [])
            self.assertEqual(json.loads(report.path.read_text(encoding="utf-8"))["generation"], 1)

    def test_persistent_lock_remains_a_bounded_failure(self):
        with tempfile.TemporaryDirectory() as directory:
            report = Report(directory, generation=0)
            locked = PermissionError("persistent Windows sharing violation")
            locked.winerror = 32
            report.data["generation"] = 1
            with patch.object(Path, "replace", side_effect=locked) as replace, \
                    patch("regression.core.time.sleep") as sleep:
                with self.assertRaises(PermissionError):
                    report.save()
                self.assertGreater(replace.call_count, 1)
                self.assertLessEqual(replace.call_count, 8)
                self.assertLessEqual(sum(call.args[0] for call in sleep.call_args_list), 1.28)
            self.assertEqual(json.loads(report.path.read_text(encoding="utf-8"))["generation"], 0)

    def test_other_filesystem_failures_are_not_retried(self):
        with tempfile.TemporaryDirectory() as directory:
            report = Report(directory)
            with patch.object(Path, "replace", side_effect=FileNotFoundError("missing output")) as replace, \
                    patch("regression.core.time.sleep") as sleep:
                with self.assertRaises(FileNotFoundError):
                    report.save()
                self.assertEqual(replace.call_count, 1)
                sleep.assert_not_called()


if __name__ == "__main__":
    unittest.main()
