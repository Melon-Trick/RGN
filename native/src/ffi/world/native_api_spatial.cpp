#include <rgn/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/native_volume_source.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/queries/navigation_reachability_query.h>
#include <rgn/world/query/navigation_spatial_query.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnPathSamples {
    std::vector<Vec3> value;
};
namespace {
template <class Operation>
RgnNavigationStatus withSettings(const RgnSpatialQuerySettings* in, Operation operation) {
    if (!validStructure(in, sizeof(*in))
        || in->maximum_visited_voxels > std::numeric_limits<std::size_t>::max()
        || in->random_attempt_budget > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid spatial settings");
    NavigationSpatialQuerySettings settings;
    settings.agentRadius = in->agent_radius;
    settings.maximumProjectionDistance = in->maximum_projection_distance;
    settings.maximumVisitedVoxels = static_cast<std::size_t>(in->maximum_visited_voxels);
    settings.randomAttemptBudget = static_cast<std::size_t>(in->random_attempt_budget);
    settings.randomSeed = in->random_seed;
    if (!settings.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid spatial limits");
    if (!in->scratch_budget)
        return operation(settings);
    try {
        const auto& budget = *in->scratch_budget->value;
        foundation_detail::BudgetMemoryResource scratch(budget);
        settings.scratch = &scratch;
        return operation(settings);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "spatial projection scratch budget exceeded");
    }
}
RgnSpatialProjection projection(const std::optional<NavigationProjection>& in) {
    RgnSpatialProjection out{};
    out.struct_size = sizeof(out);
    out.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
    if (in) {
        out.position = convert(in->position);
        out.voxel = {in->voxel.x, in->voxel.y, in->voxel.z};
        out.distance = in->distance;
        out.found = 1;
    }
    return out;
}
std::vector<Vec3> pointsFrom(const RgnVec3* points, uint64_t count) {
    std::vector<Vec3> result;
    result.reserve(static_cast<std::size_t>(count));
    for (const auto& point : std::span(points, static_cast<std::size_t>(count)))
        result.push_back(convert(point));
    return result;
}
RgnReachabilityDistance reachableDistance(const std::optional<float>& value) {
    return {value.value_or(0), value ? 1U : 0U};
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_path_length(const RgnSpatialQueries* source,
                                   const RgnNavigationPathQuery* query,
                                   RgnReachabilityDistance* output) {
    if (!source || !source->value || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid distance query");
    return protect([&]() -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid distance policy");
        const auto owner = source->value;
        *output = reachableDistance(NavigationReachabilityQuery::pathLength(
            *owner, convert(query->start), convert(query->goal), *options));
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_path_lengths(const RgnSpatialQueries* source,
                                    const RgnNavigationPathQuery* query,
                                    const RgnVec3* goals,
                                    uint64_t count,
                                    RgnReachabilityDistance* output) {
    if (!source || !source->value || !validBuffer(goals, count) || !validBuffer(output, count))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid distance batch");
    return protect([&] {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid distance policy");
        const auto owner = source->value;
        const auto inputs = pointsFrom(goals, count);
        const auto result = NavigationReachabilityQuery::pathLengths(
            *owner, convert(query->start), inputs, *options);
        return copyRange(std::span<const std::optional<float>>(result),
                         0,
                         result.size(),
                         output,
                         reachableDistance);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_random_reachable(const RgnSpatialQueries* source,
                                        const RgnNavigationPathQuery* query,
                                        const RgnAabb* region,
                                        uint64_t requested_count,
                                        const RgnSpatialQuerySettings* settings,
                                        RgnReachablePoint* output,
                                        uint64_t* count) {
    if (!source || !source->value || !region || !count || !validBuffer(output, requested_count))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reachable sampling input");
    return protect([&] {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid reachable sampling policy");
        const auto owner = source->value;
        const Vec3 origin = convert(query->start);
        const Aabb bounds{convert(region->min), convert(region->max)};
        return withSettings(settings, [&](const auto& config) {
            const auto result =
                NavigationReachabilityQuery::randomPoints(*owner,
                                                          origin,
                                                          bounds,
                                                          static_cast<std::size_t>(requested_count),
                                                          *options,
                                                          config);
            const auto status = copyRange(std::span<const ReachableNavigationPoint>(result),
                                          0,
                                          result.size(),
                                          output,
                                          [](const auto& point) -> RgnReachablePoint {
                                              return {convert(point.position), point.pathLength};
                                          });
            *count = result.size();
            return status;
        });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_sample(const RgnNavigationPath* path,
                                                               float spacing,
                                                               uint64_t maximum_samples,
                                                               RgnPathSamples** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null sample output");
    *output = nullptr;
    if (!path || !std::isfinite(spacing) || spacing <= 0
        || maximum_samples > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path sampling input");
    return protect([&]() -> RgnNavigationStatus {
        for (const auto& point : path->value.points)
            if (!point.position.finite())
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "nonfinite path point");
        try {
            auto points = NavigationReachabilityQuery::samplePath(
                path->value, spacing, static_cast<std::size_t>(maximum_samples));
            *output = new RgnPathSamples{std::move(points)};
            return RGN_NAVIGATION_SUCCESS;
        } catch (const std::length_error&) {
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "path sampling output quota exceeded");
        }
    });
}
void RGN_NATIVE_CALL rgn_navigation_path_samples_destroy(RgnPathSamples* samples) {
    delete samples;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_samples_count(const RgnPathSamples* samples,
                                                                      uint64_t* count) {
    if (!samples || !count)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid samples count");
    *count = samples->value.size();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_samples_copy(const RgnPathSamples* samples,
                                                                     uint64_t first,
                                                                     uint64_t count,
                                                                     RgnVec3* output) {
    if (!samples)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null samples");
    return copyRange(std::span<const Vec3>(samples->value), first, count, output, [](Vec3 point) {
        return convert(point);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_spatial_queries(
    const RgnNavigationVolume* volume, RgnSpatialQueries** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null spatial owner output");
    *output = nullptr;
    if (!volume || !volume->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid spatial volume");
    return protect([&] {
        *output = new RgnSpatialQueries{volume->value};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_spatial_queries(
    const RgnNavigationProvider* provider, RgnSpatialQueries** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null spatial owner output");
    *output = nullptr;
    if (!provider || !provider->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid spatial provider");
    const auto volume = providerVolume(provider);
    if (!volume)
        return fail(RGN_NAVIGATION_NOT_SUPPORTED, "provider has no native Volume spatial queries");
    return protect([&] {
        *output = new RgnSpatialQueries{volume};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_spatial_destroy(RgnSpatialQueries* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_spatial_navigable(const RgnSpatialQueries* value,
                                                                     const RgnVec3* point,
                                                                     float radius,
                                                                     uint32_t* output) {
    if (!value || !value->value || !point || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigability input");
    return protect([&] {
        *output =
            NavigationSpatialQuery::navigable(*value->value, convert(*point), radius) ? 1U : 0U;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_navigable_batch(const RgnSpatialQueries* value,
                                       const RgnVec3* points,
                                       uint64_t count,
                                       float radius,
                                       uint32_t* output) {
    if (!value || !value->value || !validBuffer(points, count) || !validBuffer(output, count))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigability batch");
    return protect([&] {
        const auto inputs = pointsFrom(points, count);
        const auto result = NavigationSpatialQuery::navigableBatch(*value->value, inputs, radius);
        for (std::size_t i = 0; i < result.size(); ++i)
            output[i] = result[i] ? 1U : 0U;
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_project(const RgnSpatialQueries* value,
                               const RgnVec3* point,
                               const RgnSpatialQuerySettings* settings,
                               RgnSpatialProjection* output) {
    if (!value || !value->value || !point || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid projection input");
    return protect([&] {
        return withSettings(settings, [&](const auto& config) -> RgnNavigationStatus {
            const auto result =
                NavigationSpatialQuery::project(*value->value, convert(*point), config);
            *output = projection(result);
            return result ? RGN_NAVIGATION_SUCCESS
                          : fail(RGN_NAVIGATION_NOT_READY, "no projection within limits");
        });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_project_batch(const RgnSpatialQueries* value,
                                     const RgnVec3* points,
                                     uint64_t count,
                                     const RgnSpatialQuerySettings* settings,
                                     RgnSpatialProjection* output) {
    if (!value || !value->value || !validBuffer(points, count) || !validBuffer(output, count))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid projection batch");
    return protect([&] {
        return withSettings(settings, [&](const auto& config) {
            const auto inputs = pointsFrom(points, count);
            const auto result = NavigationSpatialQuery::projectBatch(*value->value, inputs, config);
            return copyRange(std::span<const std::optional<NavigationProjection>>(result),
                             0,
                             result.size(),
                             output,
                             projection);
        });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_random(const RgnSpatialQueries* value,
                              const RgnAabb* region,
                              uint64_t requested_count,
                              const RgnSpatialQuerySettings* settings,
                              RgnVec3* output,
                              uint64_t* count) {
    if (!value || !value->value || !region || !count || !validBuffer(output, requested_count))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid spatial sampling input");
    return protect([&] {
        return withSettings(settings, [&](const auto& config) {
            const auto result = NavigationSpatialQuery::randomNavigable(
                *value->value,
                {convert(region->min), convert(region->max)},
                static_cast<std::size_t>(requested_count),
                config);
            const auto status =
                copyRange(std::span<const Vec3>(result), 0, result.size(), output, [](Vec3 point) {
                    return convert(point);
                });
            *count = result.size();
            return status;
        });
    });
}
}
