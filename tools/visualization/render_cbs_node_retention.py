"""Render measured native CBS key retention with the original scene quotas."""
import argparse
import json
from pathlib import Path

from render_cbs_cache_keys import render


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8")), args.output,
           reference_key="reference", candidate_label="Clés conservées",
           title="CBS · mêmes résultats · clés complètes après développement",
           legend_label="clés conservées")


if __name__ == "__main__":
    main()
