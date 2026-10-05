"""Render native Studio resource measurements for independent cache metadata."""
import argparse
import json
from pathlib import Path

from render_cbs_cache_keys import render as render_resources


def render(rows, output):
    render_resources(rows, output, reference_key="reference", candidate_label="Métadonnées",
                     title="CBS · métadonnées indépendantes · ressources inchangées",
                     legend_label="métadonnées")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    render(json.loads(args.source.read_text(encoding="utf-8")), args.output)


if __name__ == "__main__":
    main()
