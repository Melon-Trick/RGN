"""Visual-tool regression: run with the visualization Python dependencies installed."""

from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import matplotlib.pyplot as plt

from render_flow_field import render


class FlowFieldIdentityTest(unittest.TestCase):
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
