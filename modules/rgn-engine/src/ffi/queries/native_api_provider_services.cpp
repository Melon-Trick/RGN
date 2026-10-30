#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/host_trajectory_constraint.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;

struct RgnNavigationEstimate {
    PathEstimate value;
};

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_retain(
    const RgnRetainedConstraint* source, RgnRetainedConstraint** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null constraint output");
    *output = nullptr;
    if (!source || !source->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null constraint source");
    return protect([&] {
        *output = new RgnRetainedConstraint{source->value};
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_create(
    const RgnRetainedConstraintSettings* settings, RgnRetainedConstraint** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null constraint output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || !validCallbackOwnership(*settings)
        || !validConstraint(settings->callbacks)
        || (settings->callbacks->user_data && !settings->retain))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid retained constraint callbacks");
    return protect([&] {
        auto lifetime =
            std::make_shared<RetainedHostCallback<RgnRetainedConstraintSettings>>(*settings);
        auto value = makeHostTrajectoryConstraint(*settings->callbacks, std::move(lifetime));
        *output = new RgnRetainedConstraint{std::move(value)};
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_info(const RgnNavigationProvider* provider, RgnProviderInfo* output) {
    if (!provider || !provider->value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid provider metadata request");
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
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_capture_constraint(const RgnNavigationProvider* provider,
                                           const RgnNavigationPath* path,
                                           RgnRetainedConstraint** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null constraint output");
    *output = nullptr;
    if (!provider || !provider->value || !path)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid constraint capture");
    return protect([&]() -> RgnNavigationStatus {
        const auto owner = provider->value;
        auto constraint = owner->captureMotionConstraint(path->value);
        if (!constraint)
            return fail(RGN_NAVIGATION_NOT_SUPPORTED, "provider cannot certify this path snapshot");
        *output = new RgnRetainedConstraint{std::move(constraint)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_constraint_destroy(RgnRetainedConstraint* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_callbacks(
    const RgnRetainedConstraint* value, RgnTrajectoryConstraint* output) {
    if (!value || !value->value
        || !validStructure(output, offsetof(RgnTrajectoryConstraint, preferred_room))
        || (output->struct_size > offsetof(RgnTrajectoryConstraint, classify_segment)
            && output->struct_size < sizeof(RgnTrajectoryConstraint)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid constraint callback view");
    output->user_data = const_cast<RgnRetainedConstraint*>(value);
    output->stamp = [](void* owner, RgnTrajectoryConstraintStamp* result) {
        return rgn_navigation_constraint_stamp(static_cast<const RgnRetainedConstraint*>(owner),
                                               result);
    };
    output->contains = [](void* owner, const RgnVec3* point, uint32_t* result) {
        return rgn_navigation_constraint_contains(
            static_cast<const RgnRetainedConstraint*>(owner), point, result);
    };
    output->permits_segment =
        [](void* owner, const RgnVec3* start, const RgnVec3* end, float radius, uint32_t* result) {
            return rgn_navigation_constraint_permits_segment(
                static_cast<const RgnRetainedConstraint*>(owner), start, end, radius, result);
        };
    if (hasField(output,
                 offsetof(RgnTrajectoryConstraint, preferred_room),
                 sizeof(output->preferred_room)))
        output->preferred_room = [](void* owner,
                                    const RgnVec3* point,
                                    float radius,
                                    float horizon,
                                    float* result) {
            return rgn_navigation_constraint_preferred_room(
                static_cast<const RgnRetainedConstraint*>(owner), point, radius, horizon, result);
        };
    if (hasField(output,
                 offsetof(RgnTrajectoryConstraint, classify_segment),
                 sizeof(output->classify_segment)))
        output->classify_segment = [](void* owner,
                                      const RgnVec3* start,
                                      const RgnVec3* end,
                                      float radius,
                                      RgnTrajectorySegmentStatus* status) {
            return rgn_navigation_constraint_classify_segment(
                static_cast<const RgnRetainedConstraint*>(owner), start, end, radius, status);
        };
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_stamp(
    const RgnRetainedConstraint* value, RgnTrajectoryConstraintStamp* output) {
    if (!value || !value->value || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid constraint stamp");
    return protect([&] {
        const auto stamp = value->value->stamp();
        *output = {stamp.domain.value(), stamp.source, stamp.revision};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_constraint_contains(
    const RgnRetainedConstraint* value, const RgnVec3* point, uint32_t* output) {
    if (!value || !value->value || !point || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid constraint point");
    return protect([&] {
        *output = value->value->contains(convert(*point)) ? 1 : 0;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_constraint_permits_segment(const RgnRetainedConstraint* value,
                                          const RgnVec3* start,
                                          const RgnVec3* end,
                                          float radius,
                                          uint32_t* output) {
    if (!value || !value->value || !start || !end || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid constraint segment");
    return protect([&] {
        *output = value->value->permitsSegment(convert(*start), convert(*end), radius) ? 1 : 0;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_constraint_classify_segment(const RgnRetainedConstraint* value,
                                           const RgnVec3* start,
                                           const RgnVec3* end,
                                           float radius,
                                           RgnTrajectorySegmentStatus* output) {
    if (!value || !value->value || !start || !end || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid classified constraint query");
    return protect([&] {
        const auto status =
            classifyTrajectorySegment(*value->value, convert(*start), convert(*end), radius);
        *output = static_cast<RgnTrajectorySegmentStatus>(status);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_constraint_preferred_room(const RgnRetainedConstraint* value,
                                         const RgnVec3* point,
                                         float radius,
                                         float horizon,
                                         float* output) {
    if (!value || !value->value || !point || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid constraint room query");
    return protect([&] {
        *output = value->value->preferredRoom(convert(*point), radius, horizon);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_estimate(const RgnNavigationProvider* provider,
                                 const RgnNavigationPathQuery* query,
                                 RgnNavigationEstimate** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null estimate output");
    *output = nullptr;
    if (!provider || !provider->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid estimate source");
    return protect([&]() -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid estimate query");
        const auto owner = provider->value;
        auto estimate = owner->estimatePath(convert(query->start), convert(query->goal), *options);
        *output = new RgnNavigationEstimate{std::move(estimate)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_estimate_destroy(RgnNavigationEstimate* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_estimate_info(const RgnNavigationEstimate* estimate, RgnEstimateInfo* output) {
    if (!estimate || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid estimate info");
    const auto& value = estimate->value;
    output->status = static_cast<uint32_t>(value.status);
    output->cost = value.cost;
    output->endpoint = convert(value.endpoint);
    output->endpoint_projection_tolerance = value.endpointProjectionTolerance;
    output->has_path = value.materializedPath.has_value() ? 1 : 0;
    output->reserved = 0;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_estimate_path(const RgnNavigationEstimate* estimate, RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null estimated path output");
    *output = nullptr;
    if (!estimate)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null estimate");
    if (!estimate->value.materializedPath)
        return fail(RGN_NAVIGATION_NOT_READY, "estimate has no materialized path");
    return protect([&] {
        *output = new RgnNavigationPath{*estimate->value.materializedPath};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_estimate_message(
    const RgnNavigationEstimate* estimate, char* output, uint64_t capacity, uint64_t* count) {
    if (!estimate || !count || (!output && capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid estimate message buffer");
    return copyText(estimate->value.message, output, capacity, count);
}
}
