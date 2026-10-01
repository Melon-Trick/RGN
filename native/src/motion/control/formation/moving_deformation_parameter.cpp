#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
namespace beyond_the_stars::moving_formation_detail::deformation_detail {

void parameterize(const DeformationInput& input, DeformationSpan& candidate) {
    auto& work = input.work;
    auto distinct = work.storage<OffsetTargets>();
    for (auto& knot : candidate.knots) {
        work.check();
        if (distinct.empty() || knot != distinct.back())
            distinct.push_back(std::move(knot));
    }
    candidate.knots.swap(distinct);
    auto progress = work.storage<double>(candidate.knots.size());
    for (std::size_t k = 1; k < candidate.knots.size(); ++k) {
        double distance{};
        for (std::size_t member = 0; member < work.agents.size(); ++member) {
            work.check();
            const auto a = candidate.knots[k][member], b = candidate.knots[k - 1][member];
            distance = std::max(distance,
                                std::hypot(double(a.x) - double(b.x),
                                           double(a.y) - double(b.y),
                                           double(a.z) - double(b.z)));
        }
        progress[k] = progress[k - 1] + distance;
        if (!std::isfinite(progress[k]) || progress[k] <= progress[k - 1])
            work.fail(PathStatus::noPath, Reason::dynamics);
    }
    candidate.progress.swap(progress);
}
// The count is a bounded selection heuristic based on chord policy and local deformation
// distance. Curved centre deviations and the eventual time grid are certified only by Work.
bool prefilter(const DeformationInput& input,
               const DeformationSpan& candidate,
               const NavigationTrajectory& centre,
               const NavigationTransform& from,
               const NavigationTransform& to,
               std::size_t span) {
    if (candidate.progress.back() == 0)
        return true;
    auto& work = input.work;
    const double length =
        double(distance(from.translation, to.translation)) + 1.875 * candidate.progress.back();
    const double segments =
        std::max(2., std::ceil(length / double(work.settings.fitting.maximumChordLength)));
    if (!std::isfinite(segments) || segments >= double(std::numeric_limits<std::size_t>::max()))
        work.fail(PathStatus::budgetExceeded, Reason::interrupted);
    const auto count = static_cast<std::size_t>(segments);
    if (count > work.settings.fitting.maximumSamples)
        work.fail(PathStatus::budgetExceeded, Reason::interrupted);
    for (std::size_t member = 0; member < work.agents.size(); ++member) {
        auto previous = from.transformPoint(input.from[member]);
        for (std::size_t step = 1; step <= count; ++step) {
            const float phase = static_cast<float>(double(step) / double(count));
            const auto sample = centre.sampleSpan(span, phase);
            if (!sample)
                work.fail(PathStatus::invalidRequest, Reason::unsupportedCapability);
            auto frame = from;
            frame.translation = sample->position;
            const auto next = mapDeformation(input.from[member],
                                             input.to[member],
                                             candidate,
                                             member,
                                             phase,
                                             frame,
                                             to.translation - from.translation);
            if (!work.permits(member, previous, next))
                return false;
            previous = next;
        }
    }
    return true;
}
} // namespace beyond_the_stars::moving_formation_detail::deformation_detail
