"""Bounded evidence lifetime for the headless contract guard, not user campaigns."""

from contextlib import AbstractContextManager
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
from typing import Callable


class RetainedAttempt(AbstractContextManager[Path]):
    """Own one current attempt and one verified archive in a dedicated container.

    The archive port runs synchronously after writers stop, preserves every source
    byte, verifies its exclusive destination and never removes sources (the
    campaign.evidence.archive_reports contract). Only then may this owner replace
    latest.zip and retire its own scratch. A new explicit invocation supersedes
    the preceding archive, including failures; archive it elsewhere first if needed.

    A mkdir claim excludes concurrent invocations. An interrupted/uncertain writer
    or archive/cleanup failure pins that claim and scratch for explicit inspection;
    it never starts another attempt on retry. This is a cooperative local-filesystem
    protocol, not a process liveness test or automatic crash recovery. Callers must
    exclude outside mutation of owned files. No legacy contracts-* are adopted.
    """

    IDENTITY = "RGN headless guard evidence/v1\n"
    ENTRIES = {"owner.txt", "latest.zip", "next.zip", "next.zip.partial", "active"}

    def __init__(self, output: Path, archive: Callable[[Path, Path], object]):
        self.root = Path(output).absolute() / "retained-contracts"
        self.archive = archive
        self.work = None
        self.opened = False

    @staticmethod
    def _unalias(path):
        for probe in (path, *path.parents):
            if probe.is_symlink() or getattr(probe, "is_junction", lambda: False)():
                raise ValueError(f"Aliased guard output: {probe}")

    def _inspect(self):
        self._unalias(self.root)
        for path in self.root.iterdir():
            self._unalias(path)
            if path.name not in self.ENTRIES:
                raise ValueError(f"Foreign guard output: {path}")
            if path.name != "active" and not path.is_file():
                raise ValueError(f"Expected a regular guard file: {path}")
        marker = self.root / "owner.txt"
        if not marker.is_file() or marker.read_text(encoding="utf-8") != self.IDENTITY:
            raise ValueError(f"Unowned guard output: {self.root}")

    def __enter__(self):
        if self.opened:
            raise RuntimeError("Guard attempt already opened")
        self._unalias(self.root)
        self.root.mkdir(parents=True, exist_ok=True)
        if not any(self.root.iterdir()):
            with (self.root / "owner.txt").open("x", encoding="utf-8") as marker:
                marker.write(self.IDENTITY)
        self._inspect()
        try:
            (self.root / "active").mkdir()
        except FileExistsError as error:
            raise FileExistsError(
                f"Guard output claimed or interrupted; inspect before explicit recovery: {self.root}"
            ) from error
        self.opened = True
        # Allocation happens only after the claim. WSL reports stay on Linux /tmp;
        # archival crosses into the caller's output only after writers stop.
        self.work = Path(tempfile.mkdtemp(prefix="rgn-headless-contracts-")).absolute()
        (self.root / "active/work.txt").write_text(str(self.work), encoding="utf-8")
        return self.work

    def __exit__(self, kind, error, traceback):
        if not self.opened or self.work is None:
            raise RuntimeError("No opened guard attempt")
        record = {"passed": kind is None,
                  "error_type": kind.__name__ if kind else None,
                  "error": str(error) if error else None}
        (self.work / "attempt.json").write_text(json.dumps(record, indent=2), encoding="utf-8")
        if kind and (not issubclass(kind, Exception) or issubclass(kind, subprocess.TimeoutExpired)):
            print(f"Writer state uncertain; claim and evidence retained: {self.work}", flush=True)
            return False
        # For K completed invocations of F files/B payload bytes each, retain
        # O(1) generations and O(B+F) bytes/entries instead of O(K*(B+F)). During
        # replacement, previous ZIP + current scratch/candidate coexist. Failure
        # pins the claim, so retries cannot allocate further attempts here. Owner
        # metadata is O(1) entries; scratch retirement visits O(F) entries. Archive
        # hashing/compression/I/O, path-string sizes, allocation and OS deletion
        # costs belong to their ports and are excluded; no CPU gain is claimed.
        # Measured retention: reports/headless-retention-20261030 (Windows/Linux).
        try:
            self._inspect()
            candidate = self.root / "next.zip"
            self.archive(self.work, candidate)
            self._inspect()
            candidate.replace(self.root / "latest.zip")
            # This exact directory was created by this invocation, outside the
            # output tree. Never retire an arbitrary path read from a claim file.
            self._unalias(self.work)
            shutil.rmtree(self.work)
            (self.root / "active/work.txt").unlink()
            (self.root / "active").rmdir()
            self.opened = False
        except BaseException:
            print(f"Guard archival/retirement failed; inspect claim and evidence: {self.root}; {self.work}",
                  flush=True)
            raise
        print(f"Headless guard evidence: {self.root / 'latest.zip'}", flush=True)
        return False
