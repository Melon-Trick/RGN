#pragma once
#include <algorithm>
#include <limits>
namespace rgn::motion_detail {
// Retained numerical certificate policy, not a physical clearance or user tuning.
// These exact binary32 values preserve the historical reserve shared by constraint
// selection and swept-body audits. A different allowance needs qualification of
// both consumers; renaming them does not establish a new floating-error proof.
inline constexpr float worldSeparationEpsilonFactor = 32.F;
inline constexpr float worldSeparationMagnitudeFloor = 1.F;

/// Reserve for float WORLD-coordinate subtraction and swept-body comparisons.
/// Magnitudes describe absolute world positions, not pairwise distances or local
/// displacements. Callers supply nonnegative magnitudes; +infinity conservatively
/// preserves an unbounded reserve. Finite inputs need not imply a finite norm.
/// The magnitude floor preserves the existing positive reserve near the origin.
/// Translating a scene can change this reserve without changing relative geometry;
/// it is not a frame-invariant progress or arrival guarantee. Forecast consumers
/// retain their separate integration allowance, physics and publication checks.
/// Pure O(1) arithmetic/storage, with no allocation, callback or retained owner.
inline float separationRoundingMargin(float firstMagnitude, float secondMagnitude) noexcept {
    return worldSeparationEpsilonFactor * std::numeric_limits<float>::epsilon()
           * std::max({worldSeparationMagnitudeFloor, firstMagnitude, secondMagnitude});
}
} // namespace rgn::motion_detail
