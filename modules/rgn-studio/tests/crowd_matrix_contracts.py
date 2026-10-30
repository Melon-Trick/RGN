"""Negative controls for the crowd oracle; no mocked navigation success."""
import copy
import hashlib
import json
import math
import unittest

from crowd_audit import audit, swept_clearance
from crowd_scenarios import SCENARIOS, configure, generate, separate_targets
from crowd_transform import quarter_turn
from crowd_arrival_region import fixture
from crowd_matrix import summarize_outcomes
from campaign.outcomes import assess_outcome_progress
from compare_crowd_progress import compare_cohort_progress, compare_reports


class CrowdMatrixContracts(unittest.TestCase):
    def test_cross_policy_observations_do_not_bypass_identical_scene_facade(self):
        source = self.participant_report()
        candidate = copy.deepcopy(source)
        candidate["scene"]["policy"] = "explicit-alternative"
        before = copy.deepcopy(source)
        after = copy.deepcopy(candidate)
        with self.assertRaisesRegex(ValueError, "identical scene"):
            compare_reports(source, candidate)
        self.assertTrue(compare_cohort_progress(source, candidate)["passed"])
        self.assertEqual(source, before)
        self.assertEqual(candidate, after)

    def test_cross_policy_clock_membership_and_participant_losses_stay_strict(self):
        source = self.participant_report()
        for field in ("steps", "simulation_s"):
            candidate = copy.deepcopy(source)
            candidate[field] += 1
            with self.assertRaises(ValueError):
                compare_cohort_progress(source, candidate)
        for enabled in (True, 1):
            candidate = copy.deepcopy(source)
            candidate["scene"]["actors"][1]["enabled"] = enabled
            with self.assertRaises(ValueError):
                compare_cohort_progress(source, candidate)
        candidate = copy.deepcopy(source)
        candidate["scene"]["policy"] = "explicit-alternative"
        candidate["agents"][0]["arrival_s"] = None
        candidate["agents"][1]["arrival_s"] = 1.
        result = compare_cohort_progress(source, candidate)
        self.assertFalse(result["passed"])
        self.assertEqual(result["lost_arrivals"], [0])
    @staticmethod
    def observed_report():
        return {"scene": {"actors": [{"enabled": True}, {"enabled": False}]},
                "steps": 60, "simulation_s": 1., "navigation": "failed",
                "agents": [{"index": 0, "arrival_s": None, "terminal_observed": False}]}

    def test_report_comparison_preserves_native_failure_verdicts(self):
        source = self.observed_report()
        result = compare_reports(source, copy.deepcopy(source))
        self.assertTrue(result["passed"])
        self.assertEqual(result["native_navigation"], ["failed", "failed"])
        self.assertEqual(result["scope"], "observed progress only")

    @staticmethod
    def participant_report():
        return {"scene": {"actors": [{"enabled": True}, {"enabled": False},
                                       {"enabled": True}, {"enabled": True}]},
                "steps": 60, "simulation_s": 1., "navigation": "failed",
                "agents": [{"index": 0, "arrival_s": 1., "terminal_observed": True},
                           {"index": 2, "arrival_s": None, "terminal_observed": False},
                           {"index": 3, "arrival_s": None, "terminal_observed": False}]}

    def test_equal_totals_cannot_hide_another_participants_lost_arrival(self):
        source = self.participant_report()
        candidate = copy.deepcopy(source)
        candidate["agents"][0]["arrival_s"] = None
        candidate["agents"][1]["arrival_s"] = 1.
        result = compare_reports(source, candidate)
        for field in ("arrived", "observed_terminals"):
            self.assertEqual(result["reference"][field], result["candidate"][field])
        self.assertFalse(result["passed"])
        self.assertEqual(result["regressions"], ["arrived"])
        self.assertEqual(result["lost_arrivals"], [0])
        self.assertEqual(result["lost_terminals"], [])

    def test_more_terminals_cannot_hide_a_participants_lost_terminal(self):
        source = self.participant_report()
        candidate = copy.deepcopy(source)
        for actor in candidate["agents"]:
            actor["terminal_observed"] = not actor["terminal_observed"]
        result = compare_reports(source, candidate)
        self.assertGreater(result["candidate"]["observed_terminals"],
                           result["reference"]["observed_terminals"])
        self.assertFalse(result["passed"])
        self.assertEqual(result["regressions"], ["observed_terminals"])
        self.assertEqual(result["lost_arrivals"], [])
        self.assertEqual(result["lost_terminals"], [0])

    def test_participant_comparison_accepts_reordering_and_monotone_gains(self):
        source = self.participant_report()
        before = copy.deepcopy(source)
        candidate = copy.deepcopy(source)
        candidate["agents"][1].update(arrival_s=1., terminal_observed=True)
        candidate["agents"].reverse()
        snapshot = copy.deepcopy(candidate)
        result = compare_reports(source, candidate)
        self.assertTrue(result["passed"])
        self.assertEqual(result["lost_arrivals"], [])
        self.assertEqual(result["lost_terminals"], [])
        self.assertEqual(source, before)
        self.assertEqual(candidate, snapshot)

    def test_participant_losses_are_sorted_by_configured_identity(self):
        source = self.participant_report()
        for actor in source["agents"]:
            actor.update(arrival_s=1., terminal_observed=True)
        source["agents"].reverse()
        candidate = copy.deepcopy(source)
        for actor in candidate["agents"]:
            actor.update(arrival_s=None, terminal_observed=False)
        result = compare_reports(source, candidate)
        self.assertFalse(result["passed"])
        self.assertEqual(result["regressions"], ["arrived", "observed_terminals"])
        self.assertEqual(result["lost_arrivals"], [0, 2, 3])
        self.assertEqual(result["lost_terminals"], [0, 2, 3])

    def test_report_comparison_refuses_changed_configuration_or_clock(self):
        source = self.observed_report()
        for key, value in (("scene", {"actors": [{"enabled": True}]}),
                           ("steps", 61), ("steps", True), ("steps", 60.),
                           ("simulation_s", 2.), ("simulation_s", True),
                           ("simulation_s", math.inf), ("simulation_s", math.nan)):
            other = copy.deepcopy(source)
            other[key] = value
            with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                compare_reports(source, other)

    def test_report_comparison_refuses_incomplete_duplicate_or_wrong_cohorts(self):
        source = self.observed_report()
        actor = source["agents"][0]
        for actors in ([], [actor, actor], [{**actor, "index": 1}],
                       [{**actor, "index": False}]):
            other = copy.deepcopy(source)
            other["agents"] = actors
            with self.subTest(actors=actors), self.assertRaises(ValueError):
                compare_reports(source, other)

    def test_progress_comparison_preserves_rows_and_accepts_monotone_gains(self):
        reference = [{"arrival_s": 1., "terminal_observed": True},
                     {"arrival_s": None, "terminal_observed": False,
                      "first_failure": {"code": "stalled"}}]
        snapshot = copy.deepcopy(reference)
        self.assertTrue(assess_outcome_progress(reference, list(reversed(reference)))["passed"])
        candidate = copy.deepcopy(reference)
        candidate[1]["terminal_observed"] = True
        result = assess_outcome_progress(reference, candidate)
        self.assertTrue(result["passed"])
        self.assertEqual(result["candidate"]["arrived"], 1)
        self.assertEqual(candidate[1]["first_failure"], {"code": "stalled"})
        self.assertEqual(reference, snapshot)

    def test_terminal_gains_cannot_hide_lost_arrival_events(self):
        reference = [{"arrival_s": 1., "terminal_observed": False}]
        candidate = [{"arrival_s": None, "terminal_observed": True}]
        result = assess_outcome_progress(reference, candidate)
        self.assertFalse(result["passed"])
        self.assertEqual(result["regressions"], ["arrived"])

    def test_arrival_gains_cannot_hide_lost_terminal_observations(self):
        reference = [{"arrival_s": None, "terminal_observed": True}]
        candidate = [{"arrival_s": 1., "terminal_observed": False}]
        result = assess_outcome_progress(reference, candidate)
        self.assertFalse(result["passed"])
        self.assertEqual(result["regressions"], ["observed_terminals"])

    def test_progress_cannot_qualify_unknown_or_mismatched_cohorts(self):
        observed = [{"arrival_s": None, "terminal_observed": False}]
        legacy = [{"arrival_s": None}]
        for reference, candidate in (([], []), (observed, []),
                                     (observed, observed * 2), (legacy, observed),
                                     (observed, legacy)):
            with self.subTest(reference=reference, candidate=candidate), self.assertRaises(ValueError):
                assess_outcome_progress(reference, candidate)

    def test_arrival_events_and_terminal_states_stay_independent(self):
        rows = [{"arrival_s": 2., "terminal_observed": True, "first_failure": None},
                {"arrival_s": None, "terminal_observed": True,
                 "first_failure": {"code": "stalled", "step": 1}},
                {"arrival_s": None, "terminal_observed": False,
                 "first_failure": {"code": "stalled", "step": 3}}]
        before = copy.deepcopy(rows)
        self.assertEqual(summarize_outcomes(rows), {
            "arrived": 1, "observed_terminals": 2, "terminal_without_arrival": 1,
            "nonterminal": 1})
        self.assertEqual(rows, before)
        # A previous event can also outlive a terminal pose (e.g. a repeated program).
        self.assertEqual(summarize_outcomes([{"arrival_s": 2., "terminal_observed": False}]), {
            "arrived": 1, "observed_terminals": 0, "terminal_without_arrival": 0,
            "nonterminal": 1})

    def test_missing_legacy_terminal_evidence_stays_unknown(self):
        for rows in ([{"arrival_s": None}],
                     [{"arrival_s": 2., "terminal_observed": True}, {"arrival_s": None}]):
            result = summarize_outcomes(rows)
            self.assertEqual(result["arrived"], sum(a["arrival_s"] is not None for a in rows))
            self.assertIsNone(result["observed_terminals"])
            self.assertIsNone(result["terminal_without_arrival"])
            self.assertIsNone(result["nonterminal"])
        self.assertEqual(summarize_outcomes([]), {
            "arrived": 0, "observed_terminals": 0, "terminal_without_arrival": 0,
            "nonterminal": 0})

    def test_invalid_terminal_observations_cannot_be_truthy_successes(self):
        for value in (0, 1, "true", "false", None, [], {}):
            with self.subTest(value=value), self.assertRaises(ValueError):
                summarize_outcomes([{"arrival_s": None, "terminal_observed": value}])
        with self.assertRaises(KeyError):
            summarize_outcomes([{"terminal_observed": True}])

    def test_arrival_topologies_preserve_budgets_and_regions(self):
        for topology in ("island64", "doorway64", "counterflow64"):
            for count in (4, 8, 16):
                original = configure(generate(topology), count)
                selected = fixture(False, count, topology=topology)
                selected["name"] = original["name"]
                self.assertEqual(selected, original)
                slower = fixture(True, count, topology=topology)
                slower["name"] = original["name"]
                for actor, reference in zip(slower["actors"], original["actors"]):
                    for field in ("maximumSpeed", "maximumAcceleration", "maximumDeceleration", "maximumJerk"):
                        self.assertLess(actor["profile"][field], reference["profile"][field])
                        actor["profile"][field] = reference["profile"][field]
                self.assertEqual(slower, original)

    def test_explicit_targets_preserve_regions_and_authored_consumers(self):
        for name in ("doorway64", "island64", "counterflow64"):
            original = configure(generate(name), 4)
            snapshot = copy.deepcopy(original)
            targets = separate_targets(original)
            reversed_scene = copy.deepcopy(original)
            reversed_scene["actors"].reverse()
            reversed_targets = separate_targets(reversed_scene)
            self.assertEqual({a["name"]: a["goal"] for a in targets["actors"]},
                             {a["name"]: a["goal"] for a in reversed_targets["actors"]})
            for transform in (lambda value: value, quarter_turn):
                for actual, source in zip(transform(targets)["actors"], transform(original)["actors"]):
                    self.assertLessEqual(math.dist(actual["goal"], source["goal"])
                                         + actual["controller"]["arrivalTolerance"],
                                         source["controller"]["arrivalTolerance"])
                    self.assertEqual(actual["controller"]["arrivalTolerance"],
                                     source["controller"]["waypointTolerance"])
                    self.assertEqual(actual["profile"], source["profile"])
                    self.assertEqual(actual["start"], source["start"])
            self.assertEqual(original, snapshot)
            invalid = copy.deepcopy(original)
            for actor in invalid["actors"]:
                actor["controller"]["arrivalTolerance"] = 0
            with self.assertRaises(ValueError):
                separate_targets(invalid)

    def test_exact_arrival_fixture_keeps_point_precision_and_user_controls(self):
        for slower in (False, True):
            original = fixture(slower, 4, topology="counterflow64")
            exact = fixture(slower, 4, topology="counterflow64", exact_targets=True)
            self.assertEqual(len({tuple(a["goal"]) for a in exact["actors"]}), 4)
            restored = copy.deepcopy(exact)
            restored["name"] = original["name"]
            for actual, source in zip(exact["actors"], original["actors"]):
                self.assertLessEqual(math.dist(actual["goal"], source["goal"])
                                     + actual["controller"]["arrivalTolerance"],
                                     source["controller"]["arrivalTolerance"])
                self.assertEqual(actual["controller"]["arrivalTolerance"],
                                 source["controller"]["waypointTolerance"])
                self.assertEqual(actual["profile"], source["profile"])
                self.assertEqual(actual["controller"]["progress"], source["controller"]["progress"])
            for actual, source in zip(restored["actors"], original["actors"]):
                actual["goal"] = source["goal"]
                actual["controller"]["arrivalTolerance"] = source["controller"]["arrivalTolerance"]
            self.assertEqual(restored, original)

    def test_population_and_traffic_preserve_authored_contracts(self):
        for name in ("doorway64", "island64", "counterflow64"):
            original = generate(name)
            snapshot = copy.deepcopy(original)
            for count in (1, 4, 8, 16):
                with self.subTest(scene=name, population=count):
                    selected = configure(original, count, True)
                    self.assertEqual(len(selected["actors"]), count)
                    self.assertTrue(selected["traffic"]["enabled"])
                    self.assertEqual(selected["reservations"], original["reservations"])
                    self.assertEqual(selected["triangles"], original["triangles"])
                    for actor in selected["actors"]:
                        expected = next(a for a in original["actors"] if a["name"] == actor["name"])
                        routing = actor.pop("traffic_routing")
                        self.assertTrue(routing.pop("enabled"))
                        self.assertEqual(routing, {k: v for k, v in original["traffic"]["group_routing"].items()
                                                   if k != "enabled"})
                        self.assertEqual(actor, {k: v for k, v in expected.items() if k != "traffic_routing"})
            self.assertEqual(original, snapshot)
            self.assertEqual(configure(original), original)
            for count in (0, -1, len(original["actors"]) + 1):
                with self.assertRaises(ValueError):
                    configure(original, count)

    def test_formation_frames_rotate_but_local_slots_do_not(self):
        original = generate("ring64")
        original["formation"].update(enabled=True, origin=[2, 3, 4],
                                      guide=[{"origin": [4, 5, 6], "forward": [1, 0, 0],
                                              "up": [0, 0, 1]}],
                                      slots=[{"id": 7, "position": [1, 2, 0], "clearance": .4}])
        rotated = quarter_turn(original)
        self.assertEqual(rotated["formation"]["guide"][0]["origin"], [43, -20, 6])
        self.assertEqual(rotated["formation"]["guide"][0]["forward"], [0, 1, 0])
        self.assertEqual(rotated["formation"]["slots"], original["formation"]["slots"])
        restored = quarter_turn(quarter_turn(quarter_turn(rotated)))
        self.assertEqual(restored["formation"], original["formation"])

    def test_rigid_variation_preserves_geometry_bodies_and_budgets(self):
        for name in SCENARIOS:
            with self.subTest(scene=name):
                original = generate(name)
                snapshot = copy.deepcopy(original)
                rotated = quarter_turn(original)
                self.assertEqual(original, snapshot)
                # Four quarter turns, including their translated origins, compose to identity.
                restored = quarter_turn(quarter_turn(quarter_turn(rotated)))
                restored["name"] = original["name"]
                # Floating actor coordinates accumulate roundoff; terrain and budgets do not.
                actors = restored.pop("actors")
                expected = snapshot.pop("actors")
                self.assertEqual(restored, snapshot)
                for actual, reference in zip(actors, expected):
                    for field in ("start", "goal"):
                        for a, b in zip(actual.pop(field), reference.pop(field)):
                            self.assertAlmostEqual(a, b, places=12)
                    self.assertEqual(actual, reference)
                before = swept_clearance([{"trail": [a["start"]]} for a in original["actors"]],
                                         original["actors"], 0)[0]
                after = swept_clearance([{"trail": [a["start"]]} for a in rotated["actors"]],
                                        rotated["actors"], 0)[0]
                self.assertAlmostEqual(before, after, places=12)

    def test_between_frames_collision_with_unequal_radii(self):
        actors = [{"trail": [[-1, 0, -.2], [1, 0, -.2]]},
                  {"trail": [[1, 0, -.4], [-1, 0, -.4]]}]
        configs = [{"profile": {"radius": .2}}, {"profile": {"radius": .4}}]
        gap, witness = swept_clearance(actors, configs, 1)
        self.assertAlmostEqual(gap, -.6)
        self.assertAlmostEqual(witness["fraction"], .5)

    def test_mixed_heights_use_body_centres(self):
        configs = [{"profile": {"radius": .2, "height": .4}},
                   {"profile": {"radius": .4, "height": .8}}]
        # Anchors are close but the two sphere centres are safely separated.
        actors = [{"trail": [[0, 0, 0]]}, {"trail": [[.59, 0, 0]]}]
        gap, _ = swept_clearance(actors, configs, 0)
        self.assertAlmostEqual(gap, (.59 ** 2 + .2 ** 2) ** .5 - .6)
        self.assertGreater(gap, 0)
        # Conversely, offset anchors can hide an actual overlap of the centres.
        actors[1]["trail"][0][2] = -.2
        gap, _ = swept_clearance(actors, configs, 0)
        self.assertAlmostEqual(gap, -.01)
        self.assertLess(gap, 0)

    def test_stationary_initial_overlap(self):
        actors = [{"trail": [[0, 0, 0]]}, {"trail": [[0, 0, .5]]}]
        configs = [{"profile": {"radius": .3}}] * 2
        gap, _ = swept_clearance(actors, configs, 0)
        self.assertAlmostEqual(gap, -.1)

    def test_observations_fail_closed(self):
        scene = {"actors": [{"profile": {"radius": .3, "maximumSpeed": 3,
                                         "maximumAcceleration": 8, "maximumDeceleration": 12,
                                         "maximumJerk": 64}}]}
        reference = {"steps": 1, "agents": [{"trail": [[0, 0, 0], [0, 0, 0]],
                      "maximum_speed_m_s": 0, "maximum_acceleration_m_s2": 0,
                      "maximum_jerk_m_s3": 0, "body_checks": 2, "body": "checked_samples"}]}
        for field, value in (("trail", [[0, 0, 0]]), ("body_checks", 1),
                             ("body", "failed"), ("maximum_speed_m_s", 4),
                             ("maximum_acceleration_m_s2", 9), ("maximum_jerk_m_s3", 65),
                             ("trail", [[0, 0, 0], [0, 0]]),
                             ("trail", [[0, 0, 0], [float("nan"), 0, 0]]),
                             ("first_failure", {"penetration_m": .1})):
            with self.subTest(field=field):
                data = copy.deepcopy(reference)
                data["agents"][0][field] = value
                self.assertFalse(audit(data, scene)["safety_passed"])

    def test_scenes_are_distinct_valid_inputs_with_fixed_budgets(self):
        fingerprints = set()
        for name in SCENARIOS:
            scene = generate(name)
            configs = scene["actors"]
            trails = [{"trail": [a["start"]]} for a in configs]
            gap, _ = swept_clearance(trails, configs, 0)
            self.assertGreater(gap, 0, name)
            self.assertEqual(scene["avoidance_intents"]["maximumPairChecks"], 100000)
            self.assertTrue(all(a["controller"]["progress"]["stallTimeoutSeconds"] == 1.25 for a in configs))
            fingerprints.add(hashlib.sha256(json.dumps({"actors": configs, "triangles": scene["triangles"]}).encode()).hexdigest())
            self.assertEqual(scene, generate(name))
        self.assertEqual(len(fingerprints), len(SCENARIOS))


if __name__ == "__main__":
    unittest.main()
