"""Check a dense-crowd contradiction using exact rational arithmetic, without SciPy.

The captured native rows represent normal . velocity >= minimum. A nonnegative
weighted sum cannot have a minimum larger than its maximum over [-speed,speed]^3.
This box contains every physically allowed velocity, so a contradiction on it
also excludes the speed ball. No floating-point tolerance is used by this check.
"""

from fractions import Fraction
import json
from pathlib import Path


def verify(root: Path) -> dict:
    rows = (root / "native-planes.txt").read_text(encoding="utf-8").splitlines()
    witness = json.loads((root / "native-witness.json").read_text(encoding="utf-8"))
    normal = [Fraction(0) for _ in range(3)]
    minimum = Fraction(0)
    for entry in witness["weights"]:
        weight = Fraction(entry["weight"])
        assert weight >= 0, "The weighted inequality must preserve its direction"
        # setprecision(17) preserves the native binary64 values on round-trip.
        values = [Fraction(float(value)) for value in rows[entry["line"] - 1].split()[1:]]
        assert len(values) == 4
        normal = [total + weight * value for total, value in zip(normal, values[:3])]
        minimum += weight * values[3]
    upper = Fraction(witness["maximum_speed"]) * sum(abs(value) for value in normal)
    assert minimum > upper, "No contradiction has been established"
    return {
        "verified": True,
        "weighted_minimum": float(minimum),
        "maximum_weighted_dot_in_speed_box": float(upper),
        "strict_gap": float(minimum - upper),
        "inequalities": len(witness["weights"]),
    }


if __name__ == "__main__":
    print(json.dumps(verify(Path(__file__).resolve().parent), indent=2))
