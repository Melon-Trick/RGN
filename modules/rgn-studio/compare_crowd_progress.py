"""Compare observed progress at a shared horizon; safety/native verdicts stay separate."""
import argparse
import json
from pathlib import Path

from campaign.progress import compare_cohort_progress, compare_reports

__all__ = ["compare_cohort_progress", "compare_reports"]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        reports = [json.loads(path.read_text(encoding="utf-8"))
                   for path in (args.reference, args.candidate)]
        result = compare_reports(*reports)
    except (KeyError, TypeError, ValueError, OSError) as error:
        parser.error(str(error))
    text = json.dumps(result, indent=2, allow_nan=False) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text, encoding="utf-8")
    print(text, end="")
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
