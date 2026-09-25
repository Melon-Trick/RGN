#include <beyond_the_stars/ffi/native_api_action_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/native_api.h>

#include <limits>
#include <memory>
#include <span>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsActionTrajectory {
    std::shared_ptr<const NavigationActionTrajectory> value;
};
BtsNavigationStatus BTS_NATIVE_CALL
bts_action_trajectory_create(const BtsMotionPlanActionInfo* action,
                             const BtsVec3* guide,
                             uint64_t maximumGuidePoints,
                             BtsActionTrajectory** output,
                             float* duration) {
    if (output)
        *output = nullptr;
    if (!validStructure(action, sizeof(*action)) || !output || !duration

        || action->guide_point_count > std::numeric_limits<std::size_t>::max()
        || maximumGuidePoints > std::numeric_limits<std::size_t>::max()
        || (action->guide_point_count && !guide))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action trajectory input");
    if (action->guide_point_count > maximumGuidePoints)
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "action trajectory guide budget exceeded");
    if (action->motion == BTS_NAVIGATION_TRANSITION_UNCONSTRAINED)
        return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                    "unconstrained action requires a host trajectory");
    return protect([&]() -> BtsNavigationStatus {
        auto constraint = readActionConstraint(
            *action, std::span{guide, static_cast<std::size_t>(action->guide_point_count)});
        if (!constraint)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action envelope");
        auto value = makeActionTrajectory(convert(action->takeoff),
                                          convert(action->landing),
                                          *constraint,
                                          static_cast<std::size_t>(maximumGuidePoints));
        if (!value)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "unsupported or infeasible action trajectory");
        auto handle = std::make_unique<BtsActionTrajectory>();
        handle->value = std::move(value);
        *duration = handle->value->duration();
        *output = handle.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_action_trajectory_destroy(BtsActionTrajectory* trajectory) {
    delete trajectory;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_action_trajectory_sample(
    const BtsActionTrajectory* trajectory, float seconds, BtsMovementState* output) {
    if (!trajectory || !trajectory->value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action trajectory sample");
    return protect([&]() -> BtsNavigationStatus {
        const auto state = trajectory->value->sample(seconds);
        if (!state)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "action time outside trajectory");
        output->position = convert(state->position);
        output->velocity = convert(state->velocity);
        output->acceleration = convert(state->acceleration);
        output->forward = convert(state->forward);
        output->up = convert(state->up);
        output->support = static_cast<BtsNavigationSupportState>(state->support);
        return BTS_NAVIGATION_SUCCESS;
    });
}
