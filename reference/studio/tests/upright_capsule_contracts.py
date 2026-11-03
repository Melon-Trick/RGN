"""Negative controls for the restricted capsule oracle; no native success mocks."""
import copy
import unittest

from upright_capsule_audit import upright_capsule_audit


def captures():
    actor = {"body": 0, "navigation_domain": "ground",
             "profile": {"radius": .25, "height": 1., "maximumSpeed": 2.,
                         "maximumAcceleration": 4., "maximumDeceleration": 6., "maximumJerk": 32.},
             "dynamics": {"kind": 0, "up": [0, 0, 1],
                          "environment": {"grounded": True, "surfaceNormal": [0, 0, 1]}}}
    scene = {"actors": [actor, copy.deepcopy(actor)],
             "triangles": [[[0, 0, 0], [2, 0, 0], [0, 2, 0]]]}
    sample = {"maximum_speed_m_s": 1., "maximum_acceleration_m_s2": 2.,
              "maximum_jerk_m_s3": 3., "body_checks": 2, "body": "checked_samples",
              "first_failure": None}
    data = {"steps": 1, "agents": [dict(sample, trail=[[-1, 0, 0], [-1, 1, .1]]),
                                   dict(sample, trail=[[1, 0, .2], [1, 1, .3]])]}
    return data, scene


class UprightCapsuleContracts(unittest.TestCase):
    def test_exact_projection_preserves_inputs_and_clearance(self):
        data, scene = captures()
        snapshot = copy.deepcopy((data, scene))
        result = upright_capsule_audit(data, scene)
        self.assertTrue(result["safety_passed"])
        self.assertTrue(result["audit_supported"])
        self.assertAlmostEqual(result["minimum_swept_clearance_m"], 1.5)
        self.assertEqual((data, scene), snapshot)

    def test_between_frames_collision_is_rejected(self):
        data, scene = captures()
        data["agents"][0]["trail"] = [[-1, 0, 0], [1, 0, 0]]
        data["agents"][1]["trail"] = [[1, 0, 0], [-1, 0, 0]]
        result = upright_capsule_audit(data, scene)
        self.assertTrue(result["audit_supported"])
        self.assertFalse(result["safety_passed"])
        self.assertAlmostEqual(result["minimum_swept_clearance_m"], -.5)

    def test_unsupported_shapes_frames_and_axes_are_refused(self):
        for case in ("box", "radius", "height", "tilt", "normal", "volume", "ungrounded", "action", "custom", "uneven", "axes"):
            with self.subTest(case=case):
                data, scene = captures()
                actor = scene["actors"][1]
                if case == "box":
                    actor["body"] = 1
                elif case in ("radius", "height"):
                    actor["profile"][case] *= 2
                elif case == "tilt":
                    actor["dynamics"]["up"] = [1, 0, 0]
                elif case == "normal":
                    actor["dynamics"]["environment"]["surfaceNormal"] = [1, 0, 0]
                elif case == "volume":
                    actor["navigation_domain"] = "volume"
                elif case == "ungrounded":
                    actor["dynamics"]["environment"]["grounded"] = False
                elif case == "action":
                    actor["dynamics"]["actionMotion"] = True
                elif case == "custom":
                    actor["dynamics"]["modelName"] = "host-model"
                elif case == "uneven":
                    scene["triangles"][0][0][2] = 1
                else:
                    data["agents"][1]["trail"][1][2] = 2
                result = upright_capsule_audit(data, scene)
                self.assertFalse(result["audit_supported"])
                self.assertFalse(result["safety_passed"])

    def test_missing_nonfinite_and_invalid_dimensions_are_refused(self):
        for case in ("missing", "nan", "radius", "height", "infinite"):
            with self.subTest(case=case):
                data, scene = captures()
                if case == "missing":
                    data["agents"][0]["trail"].pop()
                elif case == "nan":
                    data["agents"][0]["trail"][0][0] = float("nan")
                elif case == "infinite":
                    scene["actors"][0]["profile"]["height"] = float("inf")
                elif case == "radius":
                    scene["actors"][0]["profile"]["radius"] = -1
                else:
                    scene["actors"][0]["profile"]["height"] = .25
                self.assertFalse(upright_capsule_audit(data, scene)["safety_passed"])

    def test_kinematic_and_native_body_failures_still_fail(self):
        for field, value in (("maximum_speed_m_s", 3.), ("maximum_acceleration_m_s2", 5.),
                             ("maximum_jerk_m_s3", 40.), ("body_checks", 1), ("body", "unavailable")):
            with self.subTest(field=field):
                data, scene = captures()
                data["agents"][0][field] = value
                result = upright_capsule_audit(data, scene)
                self.assertTrue(result["audit_supported"])
                self.assertFalse(result["safety_passed"])


if __name__ == "__main__":
    unittest.main()
