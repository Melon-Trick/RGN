# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
import hashlib
from contextlib import redirect_stdout
from io import BytesIO, StringIO
from pathlib import Path
import platform
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from client_runtime import Artifact, BlobCache, MOJANG, linux_library, relative_path
from connected import EXPECTED, NATIVE_EXPECTED, SCENARIOS, Output, check_scratch


class Response(BytesIO):
    def geturl(self):
        return MOJANG.url


class ConnectedContract(unittest.TestCase):
    def test_linux_rules_and_library_paths(self):
        self.assertTrue(linux_library({}))
        self.assertTrue(linux_library({"rules": [{"action": "allow", "os": {"name": "linux"}}]}))
        self.assertFalse(linux_library({"rules": [
            {"action": "allow", "os": {"name": "linux", "arch": "arm64"}}]}))
        self.assertFalse(linux_library({"rules": [
            {"action": "allow"}, {"action": "disallow", "os": {"name": "linux"}}]}))
        self.assertEqual(relative_path("group/name/1/a.jar"), Path("group/name/1/a.jar"))
        for invalid in ("/absolute", "../escape", "C:/outside", "a\\b"):
            with self.subTest(invalid=invalid), self.assertRaises(RuntimeError):
                relative_path(invalid)

    def test_cache_reuses_verified_objects_and_is_offline_by_default(self):
        with TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            data = b"probe"
            checksum = hashlib.sha256(data).hexdigest()
            artifact = Artifact(MOJANG.url, len(data), checksum)
            source = root / "local.jar"
            source.write_bytes(data)
            cache = BlobCache(root / "cache", len(data), False)
            with patch("client_runtime.OPENER.open") as request:
                self.assertEqual(cache.obtain(artifact, (source,)), source)
                with self.assertRaisesRegex(RuntimeError, "Missing verified"):
                    cache.obtain(artifact)
                request.assert_not_called()
            self.assertEqual(cache.used, 0)

    def test_download_integrity_and_byte_limit(self):
        with TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            data = b"probe"
            checksum = hashlib.sha1(data).hexdigest()
            artifact = Artifact(MOJANG.url, len(data), checksum)
            cache = BlobCache(root / "cache", len(data), True)
            with patch("client_runtime.OPENER.open", return_value=Response(b"other")):
                with self.assertRaisesRegex(RuntimeError, "Invalid download"):
                    cache.obtain(artifact)
            self.assertEqual(tuple(cache.directory.iterdir()), ())
            with patch("client_runtime.OPENER.open", return_value=Response(data)) as request:
                self.assertEqual(cache.obtain(artifact).read_bytes(), data)
                self.assertEqual(cache.obtain(artifact).read_bytes(), data)
                with self.assertRaisesRegex(RuntimeError, "cache capacity"):
                    cache.obtain(Artifact(MOJANG.url, 1, "0" * 40))
                request.assert_called_once()

    def test_only_ordered_server_observations_qualify(self):
        def evidence(lines):
            with redirect_stdout(StringIO()):
                output = Output(SimpleNamespace(stdout=StringIO("\n".join(lines))), True)
                output.reader.join(1)
            self.assertFalse(output.reader.is_alive())
            return output.ready.is_set(), tuple(output.events)

        def probe(message):
            return "[12:00:00 INFO]: [RGNGroundProbe] RGN_PLAYER_" + message

        ready = [probe("CHANNELS_READY"), '[12:00:00 INFO]: Done (1s)! For help, type "help"']
        kinematics = ("Kinematics[pairs=1, samePaperTick=0, movingWithinTick=0, groundDisagreements=0,"
                      " peakPaperError=1, peakClientError=0.5, peakTickEndShift=0, estimates=1,"
                      " ambiguousEstimates=0, outsideEstimateBound=0, peakEstimateError=0, peakEstimateBound=0.001]")
        passes = [probe(f"PASS {case} samples=2 dx=1 dz=0 {kinematics}") for case in EXPECTED[:-1]]
        self.assertEqual(evidence([*ready, *passes, probe("DONE")]), (True, EXPECTED))
        self.assertFalse(evidence(ready[1:])[0])
        self.assertNotEqual(evidence([*ready, passes[0], probe("UNRESOLVED"), probe("DONE")])[1],
                            EXPECTED)
        self.assertNotEqual(evidence([*ready, *passes, passes[-1], probe("DONE")])[1], EXPECTED)
        native = probe("NATIVE_PHASE work=18 dx=0.1 vx=0.05 brakeDx=0.1 quiet=24")
        self.assertEqual(evidence([*ready, native, probe("DONE")]), (True, NATIVE_EXPECTED))
        self.assertNotEqual(evidence([*ready, probe("DONE")])[1], NATIVE_EXPECTED)
        blocked = probe("NATIVE_BLOCKED clientTicks=24 serverTicks=25")
        lost = probe("NATIVE_LOST sequence=2 dx=0.21 quiet=24")
        self.assertEqual(evidence([*ready, blocked, probe("DONE")]), (True, SCENARIOS["blocked"]))
        self.assertEqual(evidence([*ready, lost, probe("DONE")]), (True, SCENARIOS["lost"]))
        self.assertNotEqual(evidence([*ready, lost, probe("DONE")])[1], SCENARIOS["phase"])
        jump = probe("JUMP lookTicks=6 airTicks=11 rise=1.25 dx=1.6 quiet=24"
                     " predictedTicks=24 positionError=0 velocityError=0")
        self.assertEqual(evidence([*ready, jump, probe("DONE")]), (True, SCENARIOS["jump"]))
        self.assertNotEqual(evidence([*ready, probe("DONE")])[1], SCENARIOS["jump"])
        native_jump = jump.replace("PLAYER_JUMP", "PLAYER_NATIVE_JUMP") + " deferredTicks=3 work=200"
        obstruction = probe("NATIVE_JUMP_BLOCKED clientTicks=24 serverTicks=24")
        self.assertEqual(evidence([*ready, native_jump, probe("DONE")]), (True, SCENARIOS["jump-native"]))
        self.assertEqual(evidence([*ready, obstruction, probe("DONE")]), (True, SCENARIOS["jump-blocked"]))
        self.assertNotEqual(evidence([*ready, jump, probe("DONE")])[1], SCENARIOS["jump-native"])
        gap = native_jump.replace("NATIVE_JUMP", "NATIVE_GAP") + " departure=1 reception=4"
        collision = probe("NATIVE_GAP_BLOCKED reason=collision clientTicks=24 serverTicks=24")
        unreachable = collision.replace("collision", "unreachable")
        self.assertEqual(evidence([*ready, gap, probe("DONE")]), (True, SCENARIOS["gap"]))
        self.assertNotEqual(evidence([*ready, gap.replace("reception=4", "reception=1"), probe("DONE")])[1],
                            SCENARIOS["gap"])
        self.assertEqual(evidence([*ready, collision, probe("DONE")]), (True, SCENARIOS["gap-blocked"]))
        self.assertEqual(evidence([*ready, unreachable, probe("DONE")]), (True, SCENARIOS["gap-unreachable"]))
        higher = gap.replace("NATIVE_GAP", "NATIVE_HEIGHT") + " dy=1.0"
        lower = higher.replace("dy=1.0", "dy=-1.0")
        high_wall = probe("NATIVE_HEIGHT_BLOCKED clientTicks=24 serverTicks=24")
        self.assertEqual(evidence([*ready, higher, probe("DONE")]), (True, SCENARIOS["higher"]))
        self.assertEqual(evidence([*ready, lower, probe("DONE")]), (True, SCENARIOS["lower"]))
        self.assertEqual(evidence([*ready, high_wall, probe("DONE")]), (True, SCENARIOS["higher-blocked"]))
        flight_motion = ("FlightKinematics[paired=8, moving=5, coalesced=1, unmatched=0, peakPositionError=0,"
                         " peakStep=0.3, peakVerticalStep=0.25, peakStepChange=0.15, peakClientSpeed=0.18, peakPaperSpeed=0,"
                         " peakClientVelocityChange=0.1]")
        flight = [probe(f"{case} samples=8 clientTicks=9 serverTicks=10 dx=0 dy=1 dz=0 {flight_motion}"
                        + (" quiet=8" if case.endswith("REVOKE") else ""))
                  for case in SCENARIOS["flight"][:-2]]
        stale = probe("FLIGHT_REFUSED reason=stale clientTicks=8 serverTicks=8")
        wrong_mode = probe("FLIGHT_REFUSED reason=mode clientTicks=8 serverTicks=8")
        self.assertEqual(evidence([*ready, *flight, stale, probe("DONE")]), (True, SCENARIOS["flight"]))
        self.assertEqual(evidence([*ready, wrong_mode, probe("DONE")]), (True, SCENARIOS["flight-mode"]))
        self.assertNotEqual(evidence([*ready, *flight[:-1], flight[-1].removesuffix(" quiet=8"), stale, probe("DONE")])[1],
                            SCENARIOS["flight"])
        self.assertNotEqual(evidence([*ready, *flight, *flight, stale, probe("DONE")])[1], SCENARIOS["flight"])
        native_flight = probe("NATIVE_FLIGHT ticks=96 dx=8.67 dy=5.99 positionError=0 velocityError=0"
                              " deferredTicks=1 work=500 quiet=8")
        lost_flight = probe("NATIVE_FLIGHT_LOST sequence=2 compared=95 quiet=8")
        for case, result in {
            "flight-native": native_flight,
            "flight-blocked": probe("FLIGHT_REFUSED reason=collision clientTicks=8 serverTicks=8"),
            "flight-missing": probe("FLIGHT_REFUSED reason=missing clientTicks=8 serverTicks=8"),
            "flight-lost": lost_flight,
        }.items():
            self.assertEqual(evidence([*ready, result, probe("DONE")]), (True, SCENARIOS[case]))
        self.assertNotEqual(evidence([*ready, lost_flight, probe("DONE")])[1], SCENARIOS["flight-native"])
        direct = native_flight.replace("NATIVE_FLIGHT", "NATIVE_ROUTE phases=1 rise=0")
        detour = native_flight.replace("NATIVE_FLIGHT", "NATIVE_ROUTE phases=3 rise=5.99")
        for case, result in {
            "route-direct": direct,
            "route-detour": detour,
            "route-sealed": probe("FLIGHT_REFUSED reason=sealed clientTicks=8 serverTicks=8"),
            "route-missing": probe("FLIGHT_REFUSED reason=missing clientTicks=8 serverTicks=8"),
            "route-lost": probe("NATIVE_ROUTE_LOST sequence=6 compared=287 quiet=8"),
        }.items():
            self.assertEqual(evidence([*ready, result, probe("DONE")]), (True, SCENARIOS[case]))
        self.assertNotEqual(evidence([*ready, direct, probe("DONE")])[1], SCENARIOS["route-detour"])
        slab_flight = native_flight.replace("NATIVE_FLIGHT", "SLAB_FLIGHT")
        slab_refusal = probe("FLIGHT_REFUSED reason=slab clientTicks=8 serverTicks=8")
        self.assertEqual(evidence([*ready, slab_flight, probe("DONE")]), (True, SCENARIOS["slab-pass"]))
        self.assertEqual(evidence([*ready, slab_refusal, probe("DONE")]), (True, SCENARIOS["slab-hit"]))
        rising_step = probe("NATIVE_STEP surface=SLAB rise=0.5 limit=0.6000000238418579"
                            " compared=24 deferred=1 quiet=24 work=480")
        for case, result in {
            "step-slab": rising_step,
            "step-stair": rising_step.replace("SLAB", "STAIR"),
            "step-ceiling": probe("NATIVE_STEP_BLOCKED status=COLLISION clientTicks=24 serverTicks=25"),
            "step-limited": probe("NATIVE_STEP_BLOCKED status=REFUSED clientTicks=24 serverTicks=25"),
        }.items():
            self.assertEqual(evidence([*ready, result, probe("DONE")]), (True, SCENARIOS[case]))
        over_limit = rising_step.replace("rise=0.5", "rise=0.75")
        self.assertNotEqual(evidence([*ready, over_limit, probe("DONE")])[1], SCENARIOS["step-slab"])
        self.assertNotEqual(evidence([*ready, rising_step, probe("DONE")])[1], SCENARIOS["step-stair"])
        small_profile = probe("STEP_PROFILE_READY width=0.45 height=1.35 clearance=2 rise=0.5"
                              " limit=0.6 compared=24 deferred=1 quiet=24 work=480")
        for case, result in {
            "step-profile-low": small_profile,
            "step-profile-tall": probe("STEP_PROFILE_BLOCKED reason=COLLISION width=0.6 height=1.8 clearance=2"
                                       " clientTicks=24 serverTicks=24"),
            "step-profile-changed": probe("STEP_PROFILE_BLOCKED reason=BODY_CHANGED width=0.525 height=1.575 clearance=2"
                                          " preparedHeight=1.35 clientTicks=24 serverTicks=24"),
        }.items():
            self.assertEqual(evidence([*ready, result, probe("DONE")]), (True, SCENARIOS[case]))
        too_tall = small_profile.replace("height=1.35", "height=1.8")
        self.assertNotEqual(evidence([*ready, too_tall, probe("DONE")])[1], SCENARIOS["step-profile-low"])
        round_trip = probe("MODE_ROUND_TRIP takeoffTicks=4 rise=1.5 cruise=2.0 landingTicks=7 work=600 quiet=24")
        self.assertEqual(evidence([*ready, round_trip, probe("DONE")]), (True, SCENARIOS["mode-round-trip"]))
        no_cruise = round_trip.replace("cruise=2.0", "cruise=0.0")
        self.assertNotEqual(evidence([*ready, no_cruise, probe("DONE")])[1], SCENARIOS["mode-round-trip"])
        for case, result in {
            "mode-ceiling": probe("MODE_BLOCKED reason=COLLISION clientTicks=24 serverTicks=24"),
            "mode-no-capability": probe("MODE_BLOCKED reason=NO_CAPABILITY clientTicks=24 serverTicks=24"),
            "mode-lost": probe("MODE_LOST sequence=6 quiet=24"),
        }.items():
            self.assertEqual(evidence([*ready, result, probe("DONE")]), (True, SCENARIOS[case]))

    @unittest.skipUnless(platform.system() == "Linux", "Linux graphical probe")
    def test_temporary_limit_excludes_borrowed_resources(self):
        with TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            borrow = root / "borrow"
            borrow.write_bytes(b"x" * 128)
            scratch = root / "scratch"
            scratch.mkdir()
            (scratch / "resource").symlink_to(borrow)
            (scratch / "local").write_bytes(b"x" * 8)
            check_scratch(scratch, 8)
            with self.assertRaisesRegex(RuntimeError, "temporary disk limit"):
                check_scratch(scratch, 7)


if __name__ == "__main__":
    unittest.main()
