#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/moving_progress_execution.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <utility>
namespace beyond_the_stars::moving_formation_detail {
namespace {
class AssemblyTiming {
    Work& work_;
    const NavigationTransform& frame_;
    std::span<const Vec3> origins_, destinations_;
    const DeformationSpan& deformation_;

public:
    AssemblyTiming(Work& work,
                   const NavigationTransform& frame,
                   std::span<const Vec3> origins,
                   std::span<const Vec3> destinations,
                   const DeformationSpan& deformation)
        : work_(work), frame_(frame), origins_(origins), destinations_(destinations),
          deformation_(deformation) {}
    float begin(const NavigationAgentProfile&) const {
        // 15/8 is the exact maximum derivative of the unit quintic blend. It seeds
        // timing conservatively, but only the common physical checks certify a step.
        const double length = 1.875 * deformation_.progress.back();
        if (!std::isfinite(length) || length <= 0
            || length > double(std::numeric_limits<float>::max()))
            work_.fail(PathStatus::noPath, Reason::dynamics);
        return static_cast<float>(length);
    }
    std::optional<Vec3> position(std::size_t member, float phase) const {
        if (phase == 1)
            return destinations_[member];
        return frame_.transformPoint(
            deformOffset(frame_.inverseTransformPoint(origins_[member]),
                         frame_.inverseTransformPoint(destinations_[member]),
                         deformation_,
                         member,
                         phase));
    }
    void refine(NavigationAgentProfile& driver) const {
        driver.maximumSpeed *= work_.settings.retimingScale;
        driver.maximumAcceleration *= work_.settings.retimingScale;
        driver.maximumDeceleration *= work_.settings.retimingScale;
        driver.maximumJerk *= work_.settings.retimingScale;
    }
};
} // namespace
void executeAssembly(Work& work,
                     const NavigationTransform& frame,
                     std::span<const Vec3> destinations) {
    if (destinations.size() != work.agents.size())
        work.fail(PathStatus::invalidRequest, Reason::invalidInput);
    auto origins = work.storage<Vec3>(work.agents.size());
    bool changed = false;
    for (std::size_t i = 0; i < origins.size(); ++i) {
        work.check();
        origins[i] = work.result.tracks[i].points.back().position;
        changed = changed || origins[i] != destinations[i];
    }
    if (!changed)
        return;
    const std::array frames{frame, frame};
    auto points = work.storage<OffsetTargets>();
    points.push_back(std::move(origins));
    points.push_back(work.storage<Vec3>());
    points.back().assign(destinations.begin(), destinations.end());
    auto deformation = prepareDeformations(work, frames, points);
    AssemblyTiming timing(work, frame, points.front(), destinations, deformation.front());
    (void)executeRetimed(work, timing);
}
} // namespace beyond_the_stars::moving_formation_detail
