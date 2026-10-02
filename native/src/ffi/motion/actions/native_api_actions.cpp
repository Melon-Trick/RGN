#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/actions/native_api_action_shared.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace {
bool validTarget(RgnNavigationActionTarget target, uint64_t identity) noexcept {
    return identity != 0 && target <= RGN_ACTION_TARGET_TRANSITION;
}
} // namespace

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_register_external_action(RgnNavigationEngine* engine,
                                               RgnNavigationActionTarget target,
                                               uint64_t identity,
                                               const RgnNavigationActionPolicy* policy) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !validTarget(target, identity)
        || !validStructure(policy, offsetof(RgnNavigationActionPolicy, require_landing_support))
        || policy->reserved != 0 || policy->capacity > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid external action registration");
    const uint32_t requireSupport =
        hasField(policy,
                 offsetof(RgnNavigationActionPolicy, require_landing_support),
                 sizeof(policy->require_landing_support))
            ? policy->require_landing_support
            : 0;
    if (requireSupport > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid landing support policy");
    auto registration = NavigationActionRegistration::external(
        static_cast<std::size_t>(policy->capacity), policy->timeout_seconds, requireSupport != 0);
    if (!registration.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid external action policy");
    return protect([&]() -> RgnNavigationStatus {
        bool accepted{};
        switch (target) {
            case RGN_ACTION_TARGET_ACTION:
                accepted = engine->value->registerTraversalAction(NavAction::fromValue(identity),
                                                                  std::move(registration));
                break;
            case RGN_ACTION_TARGET_DOMAIN:
                accepted = engine->value->registerProviderLinkHandler(
                    NavDomain::fromValue(identity), std::move(registration));
                break;
            case RGN_ACTION_TARGET_TRANSITION:
                accepted =
                    engine->value->registerTransitionHandler(identity, std::move(registration));
                break;
            default:
                break;
        }
        return accepted ? RGN_NAVIGATION_SUCCESS
                        : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "action registration rejected");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_unregister_external_action(
    RgnNavigationEngine* engine, RgnNavigationActionTarget target, uint64_t identity) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !validTarget(target, identity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action registration target");
    return protect([&]() -> RgnNavigationStatus {
        bool accepted{};
        switch (target) {
            case RGN_ACTION_TARGET_ACTION:
                accepted = engine->value->unregisterTraversalAction(NavAction::fromValue(identity));
                break;
            case RGN_ACTION_TARGET_DOMAIN:
                accepted =
                    engine->value->unregisterProviderLinkHandler(NavDomain::fromValue(identity));
                break;
            case RGN_ACTION_TARGET_TRANSITION:
                accepted = engine->value->unregisterTransitionHandler(identity);
                break;
            default:
                break;
        }
        return accepted
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "action registration missing or active");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_capture_pending_action(const RgnNavigationEngine* engine,
                                             const RgnNavigationEngineHandle* agent,
                                             RgnNavigationAction** output) {
    using namespace rgn::ffi_detail;
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output action is null");
    *output = nullptr;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid pending action request");
    return protect([&]() -> RgnNavigationStatus {
        auto pending = engine->value->pendingAction(agentHandle(*agent));
        if (!pending)
            return fail(RGN_NAVIGATION_NOT_READY, "no pending external action");
        auto captured = std::make_unique<RgnNavigationAction>();
        captured->value = std::move(*pending);
        *output = captured.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_action_destroy(RgnNavigationAction* action) {
    delete action;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_action_get_info(const RgnNavigationAction* action,
                               RgnNavigationActionInfo* info,
                               RgnMotionPlanActionInfo* traversal) {
    using namespace rgn::ffi_detail;
    if (!action || !validStructure(info, offsetof(RgnNavigationActionInfo, require_landing_support))
        || !validStructure(traversal, offsetof(RgnMotionPlanActionInfo, provider_domain)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action info request");
    const auto& value = action->value;
    info->execution_id = value.execution.id;
    info->request_id = value.execution.request;
    info->elapsed_seconds = value.execution.elapsedSeconds;
    info->timeout_seconds = value.execution.timeoutSeconds;
    info->segment_index = static_cast<uint64_t>(value.segmentIndex);
    if (hasField(info,
                 offsetof(RgnNavigationActionInfo, require_landing_support),
                 sizeof(info->require_landing_support)))
        info->require_landing_support = value.execution.requireLandingSupport ? 1U : 0U;
    if (hasField(info,
                 offsetof(RgnNavigationActionInfo, braking_requested),
                 sizeof(info->braking_requested)))
        info->braking_requested = value.braking ? 1U : 0U;
    writeActionInfo(*traversal, value.execution.traversal, value.takeoff, value.landing);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_action_copy_guide_points(
    const RgnNavigationAction* action, uint64_t first, uint64_t count, RgnVec3* output) {
    using namespace rgn::ffi_detail;
    if (!action || (count != 0 && !output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action guide output");
    const auto& guide = action->value.execution.traversal.constraint.guidePoints;
    if (first > guide.size() || count > guide.size() - first)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "action guide range out of bounds");
    for (uint64_t index = 0; index < count; ++index)
        output[index] = convert(guide[static_cast<std::size_t>(first + index)]);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_complete_action(RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* agent,
                                      uint64_t execution,
                                      uint64_t request,
                                      RgnNavigationActionOutcome outcome) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || outcome > RGN_ACTION_FAILED)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid action acknowledgement");
    return protect([&]() -> RgnNavigationStatus {
        const auto status = outcome == RGN_ACTION_SUCCEEDED ? NavigationActionStatus::succeeded
                                                            : NavigationActionStatus::failed;
        return engine->value->completeAction(agentHandle(*agent), execution, request, status)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                          "stale, duplicate or foreign action acknowledgement");
    });
}

} // extern "C"
