"""Visual-tool regression: run with the visualization Python dependencies installed."""

from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import json

import matplotlib.pyplot as plt

from render_flow_field import render, load_field


class FlowFieldIdentityTest(unittest.TestCase):
    def test_studio_capture_preserves_ids_origins_and_refuses_truncation(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "report.json"
            report = {"flow_fields": [{"truncated": False, "cells": [
                {"node": 9007199254740993, "next": 0, "position": [1, 2, 3],
                 "direction": [0, 0, 0], "cost": None, "reachable": False}]}]}
            source.write_text(json.dumps(report), encoding="utf-8")
            row = load_field(source)[0]
            self.assertEqual(int(row["node"]), 9007199254740993)
            self.assertEqual(tuple(row[axis] for axis in ("x", "y", "z")), (1, 2, 3))
            self.assertEqual(row["cost"], float("inf"))
            report["flow_fields"][0]["truncated"] = True
            source.write_text(json.dumps(report), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "truncated"):
                load_field(source)

    def test_neighboring_uint64_ids_keep_both_route_nodes(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "field.csv"
            source.write_text(
                "node,next,x,y,z,cost,dx,dy,dz,reachable\n"
                "9007199254740992,9007199254740993,0,0,0,1,1,0,0,1\n"
                "9007199254740993,0,1,0,0,0,0,0,0,1\n",
                encoding="utf-8",
            )
            try:
                with patch("render_flow_field.plt.close"):
                    render(source, Path(directory) / "field.png")
                self.assertEqual(list(plt.gcf().axes[0].lines[0].get_xdata()), [0, 1])
            finally:
                plt.close("all")


if __name__ == "__main__":
    unittest.main()
