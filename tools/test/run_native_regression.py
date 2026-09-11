"""Run a versioned CMake regression policy and retain success or failure evidence."""

import argparse
from pathlib import Path
import platform
import subprocess
import sys
import xml.etree.ElementTree as ET

from regression.core import Report
from regression.engine import run_campaign
from regression.policy import load_policy, policy_digest

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_POLICY = Path(__file__).resolve().parent / "regression/profiles/native-all.json"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference-build", type=Path, required=True)
    parser.add_argument("--candidate-build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--policy", type=Path, default=DEFAULT_POLICY)
    parser.add_argument("--source", type=Path, default=ROOT)
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--cmake", default="cmake")
    parser.add_argument("--ctest", default="ctest")
    args = parser.parse_args()
    args.tools = Path(__file__).resolve().parent
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    report = Report(args.output, environment=platform.platform())
    try:
        policy = load_policy(args.policy)
        report.data["policy"] = {"path": str(args.policy.resolve()), "sha256": policy_digest(policy),
                                 "effective": policy}
        report.save()
        run_campaign(args, policy, report)
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, KeyError, TypeError, ET.ParseError) as error:
        report.data["error"] = str(error)
    finally:
        report.save()
    print(f"Regression gate {'passed' if report.data['passed'] else 'FAILED'}: {report.path}")
    return 0 if report.data["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
