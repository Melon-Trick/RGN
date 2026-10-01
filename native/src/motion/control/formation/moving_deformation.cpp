#include <beyond_the_stars/motion/control/formation_transition.h>
#include <beyond_the_stars/motion/control/moving_deformation_candidates.h>
#include <beyond_the_stars/motion/control/moving_formation_deformation.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>
#include <span>
namespace beyond_the_stars::moving_formation_detail {
namespace {
Vec3 blend(Vec3 a, Vec3 b, float t) noexcept {
    return a + (b - a) * formationTransition(t);
}
} // namespace
using namespace deformation_detail;
Vec3 deformOffset(
    Vec3 from, Vec3 to, const DeformationSpan& span, std::size_t member, float phase) noexcept {
    if (phase == 0)
        return from;
    if (phase == 1)
        return to;
    if (span.knots.empty())
        return blend(from, to, phase);
    if (span.progress.empty() || span.progress.back() == 0)
        return from;
    const double parameter = double(phase) * span.progress.back();
    const auto next = std::upper_bound(span.progress.begin(), span.progress.end(), parameter);
    const auto index =
        std::min(static_cast<std::size_t>(next - span.progress.begin() - 1), span.knots.size() - 2);
    const float local = static_cast<float>((parameter - span.progress[index])
                                           / (span.progress[index + 1] - span.progress[index]));
    return blend(span.knots[index][member], span.knots[index + 1][member], local);
}
Vec3 mapDeformation(Vec3 from,
                    Vec3 to,
                    const DeformationSpan& span,
                    std::size_t member,
                    float phase,
                    const NavigationTransform& frame,
                    Vec3 translatedDelta) noexcept {
    auto result = frame.transformPoint(deformOffset(from, to, span, member, phase));
    if (span.targetFrame)
        result -= translatedDelta * formationTransition(phase);
    return result;
}
foundation_detail::SharedBudgetVector<DeformationSpan>
prepareDeformations(Work& work,
                    std::span<const NavigationTransform> guide,
                    std::span<const OffsetTargets> targets,
                    const NavigationTrajectory* centre) {
    if (guide.size() < 2 || targets.size() != guide.size() || work.agents.empty())
        work.fail(PathStatus::invalidRequest, Reason::invalidInput);
    for (const auto& target : targets)
        if (target.size() != work.agents.size())
            work.fail(PathStatus::invalidRequest, Reason::invalidInput);
    auto result = work.storage<DeformationSpan>(guide.size() - 1);
    auto from = work.storage<Vec3>(work.agents.size()), to = work.storage<Vec3>(work.agents.size()),
         offset = work.storage<Vec3>(work.agents.size());
    for (std::size_t span = 0; span + 1 < guide.size(); ++span) {
        if (guide[span].forward != guide[span + 1].forward || guide[span].up != guide[span + 1].up)
            continue;
        for (std::size_t i = 0; i < work.agents.size(); ++i) {
            from[i] = guide[span].inverseTransformPoint(targets[span][i]);
            to[i] = guide[span + 1].inverseTransformPoint(targets[span + 1][i]);
            offset[i] = guide[span].inverseTransformVector(work.agents[i].reservationOffset);
        }
        bool accepted = false;
        Reason refusal = Reason::separation;
        const bool stationary = guide[span] == guide[span + 1];
        for (int attempt = 0; attempt < (stationary ? 1 : 2) && !accepted; ++attempt) {
            const bool fixed = stationary || attempt == 1;
            if (attempt == 1)
                for (std::size_t i = 0; i < work.agents.size(); ++i)
                    to[i] = guide[span].inverseTransformPoint(targets[span + 1][i]);
            const DeformationInput input{work, from, to, offset, fixed ? &guide[span] : nullptr};
            if (attempt == 1 && !supportedEndpoints(input)) {
                refusal = Reason::terrain;
                break;
            }
            for (const auto builder : candidates()) {
                work.check();
                auto candidate = builder(input);
                const auto certificate = certify(input, candidate);
                if (certificate == Certificate::terrain)
                    refusal = Reason::terrain;
                if (certificate != Certificate::accepted)
                    continue;
                parameterize(input, candidate);
                if (attempt == 1)
                    candidate.targetFrame = guide[span];
                if (centre && !stationary
                    && !prefilter(input, candidate, *centre, guide[span], guide[span + 1], span)) {
                    refusal = Reason::terrain;
                    continue;
                }
                result[span].knots.swap(candidate.knots);
                result[span].progress.swap(candidate.progress);
                if (attempt == 1)
                    result[span].targetFrame = guide[span];
                accepted = true;
                break;
            }
        }
        if (!accepted) {
            work.result.failedFrame = span + 1;
            work.fail(PathStatus::noPath, refusal);
        }
    }
    return result;
}
} // namespace beyond_the_stars::moving_formation_detail
