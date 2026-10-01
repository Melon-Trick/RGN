#pragma once

#include <beyond_the_stars/framework/memory/shared_budget_allocator.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <optional>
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
    // A fallback may construct both endpoints in the first frame to use the actual
    // translated motion for staging. Mapping removes that endpoint translation with
    // the shared C2 blend, preserving the continuous centre's boundary derivatives.
    std::optional<NavigationTransform> targetFrame;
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
            targetFrame.swap(other.targetFrame);
            knots.swap(other.knots);
            progress.swap(other.progress);
        }
        return *this;
    }
};
// Synchronous same-frame input; all spans match Work agents. stationaryFrame is the
// borrowed fixed transform of proposal knots, also used when staging translated endpoints.
// Its support certificate does not cover later centre compensation: the shared prefilter
// and final timed Work certification must check that mapped curve again.
struct DeformationInput {
    Work& work;
    std::span<const Vec3> from, to, offset;
    const NavigationTransform* stationaryFrame{};
};
using DeformationBuilder = DeformationSpan (*)(const DeformationInput&);
[[nodiscard]] Vec3
deformOffset(Vec3 from, Vec3 to, const DeformationSpan&, std::size_t member, float phase) noexcept;
// Map one certified local offset proposal onto the moving frame. translatedDelta is
// the difference between the guide's endpoint translations, never a velocity.
[[nodiscard]] Vec3 mapDeformation(Vec3 from,
                                  Vec3 to,
                                  const DeformationSpan&,
                                  std::size_t,
                                  float phase,
                                  const NavigationTransform& frame,
                                  Vec3 translatedDelta) noexcept;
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
