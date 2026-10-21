#pragma once
#include <rgn/framework/math/timed_linear_separation.h>
#include <rgn/planning/coordination/linear_separation.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
namespace rgn::coordination_detail {
inline std::array<double, 3>
position(const NavigationTimedPoint& a, const NavigationTimedPoint& b, double time) {
    const double t = (time - a.seconds) / (b.seconds - a.seconds);
    return {std::lerp(static_cast<double>(a.position.x), static_cast<double>(b.position.x), t),
            std::lerp(static_cast<double>(a.position.y), static_cast<double>(b.position.y), t),
            std::lerp(static_cast<double>(a.position.z), static_cast<double>(b.position.z), t)};
}
// Solve the continuous relative-motion quadratic, not just vertex occupancy. This
// detects head-on edge swaps, crossing diagonals and partial temporal overlaps in 3D.
inline std::optional<double> firstConflict(const NavigationTimedPoint& a,
                                           const NavigationTimedPoint& b,
                                           const NavigationTimedPoint& c,
                                           const NavigationTimedPoint& d,
                                           framework_detail::LinearRadiusSum radii) {
    const double begin = std::max(a.seconds, c.seconds), end = std::min(b.seconds, d.seconds);
    if (end <= begin)
        return {};
    const auto primitive = [](const NavigationTimedPoint& point) {
        return framework_detail::TimedLinearPoint{{static_cast<double>(point.position.x),
                                                   static_cast<double>(point.position.y),
                                                   static_cast<double>(point.position.z)},
                                                  point.seconds};
    };
    // Certification uses primitive endpoints/times, before any rounded temporal
    // clipping. The shared O(1) filter defers ambiguous signs to bounded exact
    // arithmetic (O(B^2) work/O(B) stack, no heap). Closed tangency is a conflict.
    // The quadratic below only estimates its witness time; it cannot reject a
    // certified contact. Invalid arithmetic fails conservatively at overlap start.
    const auto comparison = framework_detail::compareTimedLinearSeparation(
        primitive(a), primitive(b), primitive(c), primitive(d), radii);
    if (comparison && *comparison > 0)
        return {};
    if (!comparison)
        return begin;
    const double radius = radii.approximate();
    const auto p = position(a, b, begin), q = position(c, d, begin);
    const auto r = position(a, b, end), s = position(c, d, end);
    const LinearSeparation separation(p, q, r, s);
    const auto lengthSquared = separation.lengthSquared;
    const auto dotProduct = separation.dotProduct;
    const auto initialSquared = separation.initialSquared;
    if (initialSquared <= radius * radius)
        return begin;
    const double discriminant =
        std::max(0., dotProduct * dotProduct - lengthSquared * (initialSquared - radius * radius));
    const double first =
        lengthSquared > 0
            ? std::clamp((-dotProduct - std::sqrt(discriminant)) / lengthSquared, 0., 1.)
            : 0;
    return std::lerp(begin, end, first);
}
/// An incomplete sweep cannot certify separation; a witness may be partial.
struct TrajectoryConflictScan {
    bool complete{};
    std::optional<double> conflict;
};
/// Merge two immutable, strictly time-ordered sequences, each supplying size()
/// and value operator[](i); both have at least two finite points. expand
/// charges/polls BEFORE every examined segment pair; false stops the scan. An
/// incomplete scan NEVER proves separation, even when conflict is absent. No callbacks
/// or point views escape. Return the minimum native witness, preserving the
/// reservation table's primitive endpoint and tie/advance rules.
/// For P/Q points: O(P+Q) segment probes, O(1) auxiliary/retained storage, no
/// allocation. Exact predicates have their own bounded arithmetic/stack cost;
/// point access, charge callbacks and reclamation costs are separate. This shares
/// the existing sweep, without an asymptotic improvement or measured CPU claim.
template <class First, class Second, class Expand>
TrajectoryConflictScan firstTrajectoryConflict(const First& first,
                                               const Second& second,
                                               framework_detail::LinearRadiusSum radii,
                                               const Expand& expand) {
    std::optional<double> result;
    std::size_t i = 0, j = 0;
    while (i + 1 < first.size() && j + 1 < second.size()) {
        if (!expand())
            return {false, result};
        const auto a = first[i], b = first[i + 1];
        const auto c = second[j], d = second[j + 1];
        if (const auto time = firstConflict(a, b, c, d, radii);
            time && (!result || *time < *result))
            result = time;
        if (b.seconds < d.seconds)
            ++i;
        else
            ++j;
    }
    return {true, result};
}
} // namespace rgn::coordination_detail
