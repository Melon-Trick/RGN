#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/actions/native_api_action_shared.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace {
bool validTarget(BtsNavigationActionTarget target, uint64_t identity) noexcept {
    return identity != 0 && target <= BTS_ACTION_TARGET_TRANSITION;
}
} // namespace

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_register_external_action(BtsNavigationEngine* engine,
                                               BtsNavigationActionTarget target,
                                               uint64_t identity,
                                               const BtsNavigationActionPolicy* policy) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validTarget(target, identity)
        || !validStructure(policy, offsetof(BtsNavigationActionPolicy, require_landing_support))
        || policy->reserved != 0 || policy->capacity > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid external action registration");
    const uint32_t requireSupport =
        hasField(policy,
                 offsetof(BtsNavigationActionPolicy, require_landing_support),
                 sizeof(policy->require_landing_support))
            ? policy->require_landing_support
            : 0;
    if (requireSupport > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid landing support policy");
    auto registration = NavigationActionRegistration::external(
        static_cast<std::size_t>(policy->capacity), policy->timeout_seconds, requireSupport != 0);
    if (!registration.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid external action policy");
    return protect([&]() -> BtsNavigationStatus {
        bool accepted{};
        switch (target) {
            case BTS_ACTION_TARGET_ACTION:
                accepted = engine->value->registerTraversalAction(NavAction::fromValue(identity),
                                                                  std::move(registration));
                break;
            case BTS_ACTION_TARGET_DOMAIN:
                accepted = engine->value->registerProviderLinkHandler(
                    NavDomain::fromValue(identity), std::move(registration));
                break;
            case BTS_ACTION_TARGET_TRANSITION:
                accepted =
                    engine->value->registerTransitionHandler(identity, std::move(registration));
                break;
            default:
                break;
        }
        return accepted ? BTS_NAVIGATION_SUCCESS
                        : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "action registration rejected");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_unregister_external_action(
    BtsNavigationEngine* engine, BtsNavigationActionTarget target, uint64_t identity) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validTarget(target, identity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action registration target");
    return protect([&]() -> BtsNavigationStatus {
        bool accepted{};
        switch (target) {
            case BTS_ACTION_TARGET_ACTION:
                accepted = engine->value->unregisterTraversalAction(NavAction::fromValue(identity));
                break;
            case BTS_ACTION_TARGET_DOMAIN:
                accepted =
                    engine->value->unregisterProviderLinkHandler(NavDomain::fromValue(identity));
                break;
            case BTS_ACTION_TARGET_TRANSITION:
                accepted = engine->value->unregisterTransitionHandler(identity);
                break;
            default:
                break;
        }
        return accepted
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "action registration missing or active");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_capture_pending_action(const BtsNavigationEngine* engine,
                                             const BtsNavigationEngineHandle* agent,
                                             BtsNavigationAction** output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output action is null");
    *output = nullptr;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid pending action request");
    return protect([&]() -> BtsNavigationStatus {
        auto pending = engine->value->pendingAction(agentHandle(*agent));
        if (!pending)
            return fail(BTS_NAVIGATION_NOT_READY, "no pending external action");
        auto captured = std::make_unique<BtsNavigationAction>();
        captured->value = std::move(*pending);
        *output = captured.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_action_destroy(BtsNavigationAction* action) {
    delete action;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_action_get_info(const BtsNavigationAction* action,
                               BtsNavigationActionInfo* info,
                               BtsMotionPlanActionInfo* traversal) {
    using namespace beyond_the_stars::ffi_detail;
    if (!action || !validStructure(info, offsetof(BtsNavigationActionInfo, require_landing_support))
        || !validStructure(traversal, offsetof(BtsMotionPlanActionInfo, provider_domain)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action info request");
    const auto& value = action->value;
    info->execution_id = value.execution.id;
    info->request_id = value.execution.request;
    info->elapsed_seconds = value.execution.elapsedSeconds;
    info->timeout_seconds = value.execution.timeoutSeconds;
    info->segment_index = static_cast<uint64_t>(value.segmentIndex);
    if (hasField(info,
                 offsetof(BtsNavigationActionInfo, require_landing_support),
                 sizeof(info->require_landing_support)))
        info->require_landing_support = value.execution.requireLandingSupport ? 1U : 0U;
    if (hasField(info,
                 offsetof(BtsNavigationActionInfo, braking_requested),
                 sizeof(info->braking_requested)))
        info->braking_requested = value.braking ? 1U : 0U;
    writeActionInfo(*traversal, value.execution.traversal, value.takeoff, value.landing);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_action_copy_guide_points(
    const BtsNavigationAction* action, uint64_t first, uint64_t count, BtsVec3* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!action || (count != 0 && !output))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action guide output");
    const auto& guide = action->value.execution.traversal.constraint.guidePoints;
    if (first > guide.size() || count > guide.size() - first)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "action guide range out of bounds");
    for (uint64_t index = 0; index < count; ++index)
        output[index] = convert(guide[static_cast<std::size_t>(first + index)]);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_complete_action(BtsNavigationEngine* engine,
                                      const BtsNavigationEngineHandle* agent,
                                      uint64_t execution,
                                      uint64_t request,
                                      BtsNavigationActionOutcome outcome) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || outcome > BTS_ACTION_FAILED)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid action acknowledgement");
    return protect([&]() -> BtsNavigationStatus {
        const auto status = outcome == BTS_ACTION_SUCCEEDED ? NavigationActionStatus::succeeded
                                                            : NavigationActionStatus::failed;
        return engine->value->completeAction(agentHandle(*agent), execution, request, status)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                          "stale, duplicate or foreign action acknowledgement");
    });
}

} // extern "C"
