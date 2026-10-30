"""Run every catalog map in CTest and retain each completed campaign separately."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "modules/rgn-studio"))

from campaign.evidence import archive_reports


def main():
    executable, output = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    output.mkdir(parents=True, exist_ok=True)
    # Live Linux reports stay in /tmp, avoiding atomic replacement on a mounted
    # Windows checkout. Archive only once the native campaign has stopped.
    temporary_root = Path(tempfile.gettempdir()).resolve()
    work = Path(tempfile.mkdtemp(prefix="rgn-campaign-", dir=temporary_root)).resolve()
    reports = work / "reports"
    try:
        result = subprocess.run(
            [
                sys.executable,
                str(ROOT / "modules/rgn-studio/headless.py"),
                "--all",
                "--executable",
                str(executable),
                "--output",
                str(reports),
            ],
            check=False,
            timeout=280,
        )
    finally:
        try:
            if reports.exists():
                destination = output / (work.name + ".zip")
                archive_reports(reports, destination)
                print(f"Campaign evidence: {destination}")
        except Exception:
            print(f"Unarchived evidence retained: {work}", file=sys.stderr)
            raise
        if work.parent != temporary_root or not work.name.startswith("rgn-campaign-"):
            raise ValueError(f"Unexpected temporary directory: {work}")
        shutil.rmtree(work)
    return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
