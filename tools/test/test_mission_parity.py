"""Negative controls for the Robot parity fixtures."""

import unittest

from mission_parity import first_divergence, validate_reference, validate_wheels


class FirstDivergenceTest(unittest.TestCase):
    examples = (
        ("rgn-differential 2 2 -1 114537 147262 -32725 65438 -1071 130830 -4283 0",
         "right_e6", 5, 2),
        ("rgn-discrete 1 21 3 0 0 0 1 0 2 2000000 2000000 0 500000 0 4000000 2000000 1 0",
         "launch", 7, 2),
        ("rgn-mixed 1 60 1 7000000 12000000 250000 4000000 0 0 0 2 3 0",
         "support", 11, 2),
        ("rgn-stream 4 INTERRUPT 11 53 0 0 12 2.166667 12.583333 0.000000 2 1",
         "velocity_x", 10, 3),
        ("rgn-shared 1 1 0 0 500000 1000000 1000000 0 0 0 0", "z_e6", 7, 2),
        ("rgn-drone 1 1 0 0 500000 1000000 1000000 0 0 0 0", "y_e6", 6, 2),
        ("rgn-calibration 0 0 3 3 0 750000 62500 62500 5", "mae_e6", 7, 2),
        ("rgn-mission ADVANCE 2 125000 125000 0", "position_x_e6", 3, 2),
        ("rgn-planar 20 0 1 1000000000 1000000000 0 0", "lateral_e9", 5, 3),
        ("rgn-regional 2 ADVANCE 9 53 1 2 10 2.000000 12.500000 1.000000 2 0",
         "permit", 6, 3),
    )

    def test_first_value_before_later_truncation(self):
        for row, name, column, _ in self.examples:
            with self.subTest(field=name):
                fields = row.split()
                old, fields[column] = fields[column], "42"
                result = first_divergence([row, row, row], [row, " ".join(fields)])
                self.assertEqual(result, f"row 2, {name}: expected '{old}', got '42'")

    def test_reordered_records_keep_the_original_position(self):
        for row, _, _, key in self.examples:
            with self.subTest(record=row):
                fields = row.split()
                fields[key] = str(int(fields[key]) + 1)
                other = " ".join(fields)
                self.assertIsNone(first_divergence([row, other], [row, other]))
                self.assertIn("row 1,", first_divergence([row, other], [other, row]))

    def test_short_and_long_traces(self):
        for row, *_ in self.examples:
            with self.subTest(record=row):
                self.assertIn("row 2: missing", first_divergence([row, row], [row]))
                self.assertIn("row 2: unexpected", first_divergence([row], [row, row]))

    def test_both_sides_incomplete(self):
        for row in ("rgn-drone 1 1 0 0 500000 1000000 1000000 0 0 0 0",
                    "rgn-calibration 0 0 3 3 0 750000 62500 62500 5",
                    "rgn-mission BEGIN 1 0 0 0", "rgn-planar 20 0 0 1000000000 0 0 0",
                    "rgn-regional 1 BEGIN 1 53 1 0 2 0.000000 10.500000 1.000000 1 0"):
            with self.subTest(record=row), self.assertRaisesRegex(ValueError, "row 2"):
                validate_reference([row], row.split()[0])

    def test_wheel_feedback(self):
        start = "2 1 -1 0 0 0 0 0 0 0 0".split()
        moved = "2 2 -1 114537 147262 -32725 65438 -1071 130830 -4283 0".split()
        validate_wheels(start, None)
        validate_wheels(moved, start)
        for column, value, reason in ((3, 601000, "speed"), (4, 160000, "acceleration"),
                                      (5, -32000, "turn"), (6, 65538, "position"),
                                      (9, -1283, "velocity")):
            faulty = moved.copy()
            faulty[column] = str(value)
            with self.assertRaisesRegex(ValueError, reason):
                validate_wheels(faulty, start)
        # Internally consistent turn, but too tight for the body.
        with self.assertRaisesRegex(ValueError, "radius"):
            validate_wheels("2 2 -1 100000 150000 -50000 0 0 0 0 0".split(), start)
        last = "2 32 -1 114537 147262 32725 6862765 -1071 130830 4283 0".split()
        stop = "2 33 -1 0 0 0 6928203 0 0 0 1".split()
        validate_wheels(stop, last)
        with self.assertRaisesRegex(ValueError, "stop"):
            validate_wheels([*stop[:-1], "0"], last)

    def test_discrete_inputs_arc_and_braking(self):
        rows = []
        for variant in range(1, 5):
            n = ticks = 0
            for phase, duration in enumerate((4, 4, 4, 4, 8, 4)):
                for step in range(duration + 1):
                    n += 1
                    ticks += step > 0
                    kind = 1 if step else 3 if phase else 0
                    view = (variant - 1) * 2 if not ticks else 2
                    height = 1000000 if ticks == 20 else 0
                    support = 1 if ticks <= 16 else 0 if ticks < 24 else 2
                    launch = int(phase == 4 and not step)
                    landing = int(phase == 4 and step == duration)
                    rows.append(f"rgn-discrete {variant} {n} {kind} 0 0 0 {launch} {landing} "
                                f"{view} {ticks*125000} 2000000 {height} 3000000 0 0 0 "
                                f"{support} {int(ticks == 28)}")
        validate_reference(rows, "rgn-discrete")
        for index, field in ((0, 9), (3, 4), (20, 7), (24, 12), (28, 8), (33, 16)):
            changed = rows.copy()
            parts = changed[index].split()
            parts[field] = "42"
            changed[index] = " ".join(parts)
            with self.assertRaisesRegex(ValueError, f"row {index+1}"):
                validate_reference(changed, "rgn-discrete")

    def test_mixed_contact_requires_observed_landing(self):
        rows = []
        for variant, phases in ((1, [(1, 8), (3, 16), (2, 16), (3, 16), (1, 8)]),
                                (2, [(2, 16), (3, 16), (1, 8)])):
            n = 0
            for phase, (model, steps) in enumerate(phases):
                for i in range(steps + 1):
                    n += 1
                    kind = 1 if i else 3 if phase else 0
                    support = (2 if phase == len(phases) - 1 or
                               (phase == len(phases) - 2 and i == steps) else
                               1 if variant == 1 and (phase == 0 or phase == 1 and i == 0) else 0)
                    end = int(phase == len(phases) - 1 and i == steps)
                    rows.append(f"rgn-mixed {variant} {n} {kind} 0 0 0 0 0 0 0 {support} {model} {end}")
        validate_reference(rows, "rgn-mixed")
        for index in (58, 59, 101, 102):
            altered = rows.copy()
            values = altered[index].split()
            values[11] = "2" if values[11] == "0" else "0"
            altered[index] = " ".join(values)
            with self.assertRaisesRegex(ValueError, f"row {index+1}"):
                validate_reference(altered, "rgn-mixed")

    def test_interrupted_stream_cannot_report_normal_completion(self):
        rows = []
        for windows, length in ((3, 27), (8, 72), (24, 216), (4, 11)):
            for n in range(1, length + 1):
                kind = "BEGIN" if n == 1 else "TRANSITION" if n % 9 == 1 else "ADVANCE"
                rows.append(f"rgn-stream {windows} {kind} {n} 53 0 0 0 0 0 0 0 {int(n == length)}")
        with self.assertRaisesRegex(ValueError, "row 326"):
            validate_reference(rows, "rgn-stream")
        rows[-1] = rows[-1].replace("ADVANCE", "INTERRUPT")
        validate_reference(rows, "rgn-stream")

    def test_shared_body_isolation(self):
        rows = [f"rgn-shared {variant} {n} 0 0 0 0 0 0 0 0 {int(n == length)}"
                for variant, length in enumerate((119, 231, 119, 0, 119, 0, 119, 231), 1)
                for n in range(1, length + 1)]
        validate_reference(rows, "rgn-shared")
        for index in (469, 588, 707):
            changed = list(rows)
            fields = changed[index].split()
            fields[5] = "1"
            changed[index] = " ".join(fields)
            with self.assertRaisesRegex(ValueError, "changed flight"):
                validate_reference(changed, "rgn-shared")

    def test_completion_and_release_are_independent(self):
        commands = ["rgn-mission BEGIN 1 0 0 0"] + [
            f"rgn-mission ADVANCE {n} 0 0 {int(n == 18)}" for n in range(2, 19)]
        complete = [*commands, "rgn-mission DONE"]
        validate_reference(complete, "rgn-mission")
        for rows in (commands, complete + complete, [*complete[:17], "rgn-mission ADVANCE 18 0 0 0",
                                                    complete[-1]]):
            with self.subTest(rows=len(rows)), self.assertRaises(ValueError):
                validate_reference(rows, "rgn-mission")


if __name__ == "__main__":
    unittest.main()
