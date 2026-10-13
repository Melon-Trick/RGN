"""Check map-fixture composition independently of a native executable."""
import copy
import json
import math
from pathlib import Path
import unittest

from coordination_maps import GENERALIZATION_MAPS, MAPS, map_scenario
from crowd_scenarios import base

ALL_MAPS = MAPS + GENERALIZATION_MAPS


class CoordinationMapContracts(unittest.TestCase):
    def authored(self, name):
        source = Path(__file__).resolve().parents[1] / "examples/campaign" / (name + ".json")
        return json.loads(source.read_text(encoding="utf-8"))

    def test_terrain_and_author_are_unchanged(self):
        for name in ALL_MAPS:
            with self.subTest(name=name):
                original = self.authored(name)
                before = copy.deepcopy(original)
                result = map_scenario(original, 0, False)
                self.assertEqual(original, before)
                for key in ("bounds", "triangles", "objects", "voxel_size", "ground"):
                    self.assertEqual(result[key], original[key])

    def test_return_swaps_the_trip_and_input_order(self):
        for name in ALL_MAPS:
            original = self.authored(name)
            outbound = map_scenario(original, 1, False)
            result = map_scenario(original, 1, True)
            self.assertEqual(result["formation"]["origin"], original["actors"][0]["start"])
            self.assertEqual([a["name"] for a in result["actors"]],
                             [a["name"] for a in reversed(outbound["actors"])])
            self.assertEqual(result["formation"]["forward"],
                             [-value for value in outbound["formation"]["forward"]])

    def test_bodies_start_separated_and_frames_are_orthonormal(self):
        for name in ALL_MAPS:
            for reverse in (False, True):
                result = map_scenario(self.authored(name), 0, reverse)
                frame = result["formation"]
                self.assertAlmostEqual(math.dist(frame["forward"], [0, 0, 0]), 1)
                self.assertAlmostEqual(sum(a * b for a, b in zip(frame["forward"], frame["up"])), 0)
                for first, second in zip(result["actors"], result["actors"][1:]):
                    # Volume reserves a conservative sphere about the feet anchor.
                    radius = first["profile"]["radius"] * (1 if result["ground_mode"] else 2)
                    self.assertGreater(math.dist(first["start"], second["start"]), radius * 2)

    def test_ordinary_volume_is_explicit_and_does_not_raise_quotas(self):
        for name in ALL_MAPS:
            original = self.authored(name)
            fine = map_scenario(original, 0, False)
            ordinary = map_scenario(original, 0, False, True)
            self.assertEqual(fine["reservations"], ordinary["reservations"])
            self.assertEqual(fine["voxel_size"], ordinary["voxel_size"])
            for left, right in zip(fine["actors"], ordinary["actors"]):
                for key in ("maximumNodes", "maximumPortals", "maximumExpansions"):
                    self.assertEqual(left["incremental"][key], right["incremental"][key])
                self.assertEqual(right["incremental"]["useFineGraph"], original["ground_mode"])
                self.assertEqual(right["incrementalFlow"], original["ground_mode"])

    def test_identical_anchors_are_rejected(self):
        original = self.authored(MAPS[0])
        original["actors"][0]["goal"] = list(original["actors"][0]["start"])
        with self.assertRaises(ValueError):
            map_scenario(original, 0, False)

    def test_cbs_fixture_authors_the_complete_fixed_budget(self):
        legacy = base()["reservations"]["cbs"]
        fields = set(legacy) | {"budget_mode", "maximum_seconds"}
        for name in ALL_MAPS:
            for reverse in (False, True):
                request = map_scenario(self.authored(name), 0, reverse)["reservations"]["cbs"]
                self.assertEqual(set(request), fields)
                self.assertEqual(request["budget_mode"], "fixed")
                self.assertEqual(request["maximum_seconds"], 1.)
                for key, value in legacy.items():
                    self.assertEqual(request[key], value)


if __name__ == "__main__":
    unittest.main()
