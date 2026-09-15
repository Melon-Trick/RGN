"""Run every catalog map in CTest and retain each completed campaign separately."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]


def main():
    executable, output = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    output.mkdir(parents=True, exist_ok=True)
    # Live Linux reports stay in /tmp, avoiding atomic replacement on a mounted
    # Windows checkout. Copy evidence only once the native campaign has stopped.
    with tempfile.TemporaryDirectory(prefix="bts-campaign-") as temporary:
        work = Path(temporary)
        reports = work / "reports"
        try:
            result = subprocess.run(
                [
                    sys.executable,
                    str(ROOT / "tools/editor/headless.py"),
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
            if reports.exists():
                shutil.copytree(reports, output / work.name)
        return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
