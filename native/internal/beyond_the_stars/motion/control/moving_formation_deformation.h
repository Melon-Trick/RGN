#pragma once

#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <span>
#include <utility>
namespace beyond_the_stars::moving_formation_detail {
struct Work;
using OffsetTargets = foundation_detail::SharedBudgetVector<Vec3>;
// Piecewise C2 local motion with stable member indices and exact endpoint slots.
// progress is the cumulative maximum member displacement per phase, strictly increasing
// after exact duplicate knots are removed. A single stationary knot has progress {0}.
// Empty knots retain the original rotating-frame interpolation; no local proof is claimed.
struct DeformationSpan {
    foundation_detail::SharedBudgetVector<OffsetTargets> knots;
    foundation_detail::SharedBudgetVector<double> progress;
    explicit DeformationSpan(foundation_detail::SharedBudgetVector<OffsetTargets> values = {})
        : knots(std::move(values)) {}
    ~DeformationSpan() = default;
    DeformationSpan(const DeformationSpan&) = default;
    DeformationSpan(DeformationSpan&&) noexcept = default;
    DeformationSpan& operator=(const DeformationSpan& other) {
        if (this != &other) {
            DeformationSpan copy(other);
            *this = std::move(copy);
        }
        return *this;
    }
    DeformationSpan& operator=(DeformationSpan&& other) noexcept {
        if (this != &other) {
            knots.swap(other.knots);
            progress.swap(other.progress);
        }
        return *this;
    }
};
// Synchronous same-frame input; all spans match Work agents. stationaryFrame is supplied
// only for an exactly constant world transform. It is borrowed and permits pruning through
// the common Work oracle without duplicating clearance or retaining host callbacks.
struct DeformationInput {
    Work& work;
    std::span<const Vec3> from, to, offset;
    const NavigationTransform* stationaryFrame{};
};
using DeformationBuilder = DeformationSpan (*)(const DeformationInput&);
[[nodiscard]] Vec3
deformOffset(Vec3 from, Vec3 to, const DeformationSpan&, std::size_t member, float phase) noexcept;
// All output knots own Work-ledger storage. Same-orientation spans try deterministic
// candidates under shared checks. Other rotations retain the original interpolation and
// rely solely on final timed Work certification. centre is an optional borrowed prefilter,
// never a substitute for physical, pair or support certification on the actual time grid.
[[nodiscard]] foundation_detail::SharedBudgetVector<DeformationSpan>
prepareDeformations(Work&,
                    std::span<const NavigationTransform>,
                    std::span<const OffsetTargets>,
                    const NavigationTrajectory* centre = nullptr);
} // namespace beyond_the_stars::moving_formation_detail
