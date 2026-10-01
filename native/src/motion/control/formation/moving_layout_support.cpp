#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/moving_layout_support.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>

namespace beyond_the_stars::moving_formation_detail {
namespace {
bool supported(Work& work, std::span<const Vec3> targets, Vec3 shift) {
    for (std::size_t member = 0; member < targets.size(); ++member) {
        const auto target = targets[member] + shift;
        if (!target.finite() || !work.permits(member, target, target))
            return false;
    }
    return true;
}

// Search complete pitch increments in increasing magnitude, forward then backward. This is a
// bounded proposal, not a completeness claim: no endpoint fitting can establish reachability.
std::optional<Vec3> translation(Work& work,
                                const NavigationTransform& frame,
                                float radius,
                                std::span<const Vec3> targets) {
    const double pitch =
        std::max(double(work.settings.formation.spacing),
                 2 * double(radius) + double(work.settings.formation.clearanceMargin));
    const auto forward = frame.forward.normalized();
    for (std::size_t step = 0; step < targets.size(); ++step) {
        const double distance = pitch * (double(step) + 1);
        if (!std::isfinite(distance) || distance > double(std::numeric_limits<float>::max()))
            break;
        for (const float sign : {1.F, -1.F}) {
            work.check();
            const auto shift = forward * (sign * static_cast<float>(distance));
            if (supported(work, targets, shift))
                return shift;
        }
    }
    return std::nullopt;
}
} // namespace

void fitLayoutSupport(Work& work,
                      const NavigationTransform& frame,
                      float maximumRadius,
                      Targets& targets) {
    if (work.settings.mode != NavigationMovingFormationMode::adaptive
        || supported(work, targets, {}))
        return;
    const auto shift = translation(work, frame, maximumRadius, targets);
    if (!shift)
        work.fail(PathStatus::noPath, Reason::terrain);
    for (auto& target : targets)
        target += *shift;
}
} // namespace beyond_the_stars::moving_formation_detail
