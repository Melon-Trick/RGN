#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/host_trajectory_constraint.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsNavigationEstimate {
    PathEstimate value;
};

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_retain(
    const BtsRetainedConstraint* source, BtsRetainedConstraint** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null constraint output");
    *output = nullptr;
    if (!source || !source->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null constraint source");
    return protect([&] {
        *output = new BtsRetainedConstraint{source->value};
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_create(
    const BtsRetainedConstraintSettings* settings, BtsRetainedConstraint** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null constraint output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || !validCallbackOwnership(*settings)
        || !validConstraint(settings->callbacks)
        || (settings->callbacks->user_data && !settings->retain))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid retained constraint callbacks");
    return protect([&] {
        auto lifetime =
            std::make_shared<RetainedHostCallback<BtsRetainedConstraintSettings>>(*settings);
        auto value =
            std::make_shared<HostTrajectoryConstraint>(*settings->callbacks, std::move(lifetime));
        *output = new BtsRetainedConstraint{std::move(value)};
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_info(const BtsNavigationProvider* provider, BtsProviderInfo* output) {
    if (!provider || !provider->value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider metadata request");
    return protect([&] {
        const auto owner = provider->value;
        const auto bounds = owner->bounds();
        const auto revision = owner->queryRevision();
        output->domain = owner->domain().value();
        output->bounds = {convert(bounds.min), convert(bounds.max)};
        output->revision = owner->revision();
        output->query_revision = revision.value_or(0);
        output->has_query_revision = revision.has_value() ? 1 : 0;
        output->valid = owner->valid() ? 1 : 0;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_capture_constraint(const BtsNavigationProvider* provider,
                                           const BtsNavigationPath* path,
                                           BtsRetainedConstraint** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null constraint output");
    *output = nullptr;
    if (!provider || !provider->value || !path)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid constraint capture");
    return protect([&]() -> BtsNavigationStatus {
        const auto owner = provider->value;
        auto constraint = owner->captureMotionConstraint(path->value);
        if (!constraint)
            return fail(BTS_NAVIGATION_NOT_SUPPORTED, "provider cannot certify this path snapshot");
        *output = new BtsRetainedConstraint{std::move(constraint)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_constraint_destroy(BtsRetainedConstraint* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_callbacks(
    const BtsRetainedConstraint* value, BtsTrajectoryConstraint* output) {
    if (!value || !value->value
        || !validStructure(output, offsetof(BtsTrajectoryConstraint, preferred_room)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid constraint callback view");
    output->user_data = const_cast<BtsRetainedConstraint*>(value);
    output->stamp = [](void* owner, BtsTrajectoryConstraintStamp* result) {
        return bts_navigation_constraint_stamp(static_cast<const BtsRetainedConstraint*>(owner),
                                               result);
    };
    output->contains = [](void* owner, const BtsVec3* point, uint32_t* result) {
        return bts_navigation_constraint_contains(
            static_cast<const BtsRetainedConstraint*>(owner), point, result);
    };
    output->permits_segment =
        [](void* owner, const BtsVec3* start, const BtsVec3* end, float radius, uint32_t* result) {
            return bts_navigation_constraint_permits_segment(
                static_cast<const BtsRetainedConstraint*>(owner), start, end, radius, result);
        };
    if (hasField(output,
                 offsetof(BtsTrajectoryConstraint, preferred_room),
                 sizeof(output->preferred_room)))
        output->preferred_room = [](void* owner,
                                    const BtsVec3* point,
                                    float radius,
                                    float horizon,
                                    float* result) {
            return bts_navigation_constraint_preferred_room(
                static_cast<const BtsRetainedConstraint*>(owner), point, radius, horizon, result);
        };
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_stamp(
    const BtsRetainedConstraint* value, BtsTrajectoryConstraintStamp* output) {
    if (!value || !value->value || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid constraint stamp");
    return protect([&] {
        const auto stamp = value->value->stamp();
        *output = {stamp.domain.value(), stamp.source, stamp.revision};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_constraint_contains(
    const BtsRetainedConstraint* value, const BtsVec3* point, uint32_t* output) {
    if (!value || !value->value || !point || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid constraint point");
    return protect([&] {
        *output = value->value->contains(convert(*point)) ? 1 : 0;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_constraint_permits_segment(const BtsRetainedConstraint* value,
                                          const BtsVec3* start,
                                          const BtsVec3* end,
                                          float radius,
                                          uint32_t* output) {
    if (!value || !value->value || !start || !end || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid constraint segment");
    return protect([&] {
        *output = value->value->permitsSegment(convert(*start), convert(*end), radius) ? 1 : 0;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_constraint_preferred_room(const BtsRetainedConstraint* value,
                                         const BtsVec3* point,
                                         float radius,
                                         float horizon,
                                         float* output) {
    if (!value || !value->value || !point || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid constraint room query");
    return protect([&] {
        *output = value->value->preferredRoom(convert(*point), radius, horizon);
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_estimate(const BtsNavigationProvider* provider,
                                 const BtsNavigationPathQuery* query,
                                 BtsNavigationEstimate** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null estimate output");
    *output = nullptr;
    if (!provider || !provider->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid estimate source");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid estimate query");
        const auto owner = provider->value;
        auto estimate = owner->estimatePath(convert(query->start), convert(query->goal), *options);
        *output = new BtsNavigationEstimate{std::move(estimate)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_estimate_destroy(BtsNavigationEstimate* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_estimate_info(const BtsNavigationEstimate* estimate, BtsEstimateInfo* output) {
    if (!estimate || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid estimate info");
    const auto& value = estimate->value;
    output->status = static_cast<uint32_t>(value.status);
    output->cost = value.cost;
    output->endpoint = convert(value.endpoint);
    output->endpoint_projection_tolerance = value.endpointProjectionTolerance;
    output->has_path = value.materializedPath.has_value() ? 1 : 0;
    output->reserved = 0;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_estimate_path(const BtsNavigationEstimate* estimate, BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null estimated path output");
    *output = nullptr;
    if (!estimate)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null estimate");
    if (!estimate->value.materializedPath)
        return fail(BTS_NAVIGATION_NOT_READY, "estimate has no materialized path");
    return protect([&] {
        *output = new BtsNavigationPath{*estimate->value.materializedPath};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_estimate_message(
    const BtsNavigationEstimate* estimate, char* output, uint64_t capacity, uint64_t* count) {
    if (!estimate || !count || (!output && capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid estimate message buffer");
    return copyText(estimate->value.message, output, capacity, count);
}
}
