#include <beyond_the_stars/ffi/abi/budget_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/native_volume_source.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/queries/navigation_reachability_query.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>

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

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsPathSamples {
    std::vector<Vec3> value;
};
namespace {
template <class Operation>
BtsNavigationStatus withSettings(const BtsSpatialQuerySettings* in, Operation operation) {
    if (!validStructure(in, sizeof(*in))
        || in->maximum_visited_voxels > std::numeric_limits<std::size_t>::max()
        || in->random_attempt_budget > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid spatial settings");
    NavigationSpatialQuerySettings settings;
    settings.agentRadius = in->agent_radius;
    settings.maximumProjectionDistance = in->maximum_projection_distance;
    settings.maximumVisitedVoxels = static_cast<std::size_t>(in->maximum_visited_voxels);
    settings.randomAttemptBudget = static_cast<std::size_t>(in->random_attempt_budget);
    settings.randomSeed = in->random_seed;
    if (!settings.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid spatial limits");
    if (!in->scratch_budget)
        return operation(settings);
    try {
        const auto& budget = *in->scratch_budget->value;
        foundation_detail::BudgetMemoryResource scratch(budget);
        settings.scratch = &scratch;
        return operation(settings);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "spatial projection scratch budget exceeded");
    }
}
BtsSpatialProjection projection(const std::optional<NavigationProjection>& in) {
    BtsSpatialProjection out{};
    out.struct_size = sizeof(out);
    out.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
    if (in) {
        out.position = convert(in->position);
        out.voxel = {in->voxel.x, in->voxel.y, in->voxel.z};
        out.distance = in->distance;
        out.found = 1;
    }
    return out;
}
std::vector<Vec3> pointsFrom(const BtsVec3* points, uint64_t count) {
    std::vector<Vec3> result;
    result.reserve(static_cast<std::size_t>(count));
    for (const auto& point : std::span(points, static_cast<std::size_t>(count)))
        result.push_back(convert(point));
    return result;
}
BtsReachabilityDistance reachableDistance(const std::optional<float>& value) {
    return {value.value_or(0), value ? 1U : 0U};
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_path_length(const BtsSpatialQueries* source,
                                   const BtsNavigationPathQuery* query,
                                   BtsReachabilityDistance* output) {
    if (!source || !source->value || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid distance query");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid distance policy");
        const auto owner = source->value;
        *output = reachableDistance(NavigationReachabilityQuery::pathLength(
            *owner, convert(query->start), convert(query->goal), *options));
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_path_lengths(const BtsSpatialQueries* source,
                                    const BtsNavigationPathQuery* query,
                                    const BtsVec3* goals,
                                    uint64_t count,
                                    BtsReachabilityDistance* output) {
    if (!source || !source->value || !validBuffer(goals, count) || !validBuffer(output, count))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid distance batch");
    return protect([&] {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid distance policy");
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
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_random_reachable(const BtsSpatialQueries* source,
                                        const BtsNavigationPathQuery* query,
                                        const BtsAabb* region,
                                        uint64_t requested_count,
                                        const BtsSpatialQuerySettings* settings,
                                        BtsReachablePoint* output,
                                        uint64_t* count) {
    if (!source || !source->value || !region || !count || !validBuffer(output, requested_count))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reachable sampling input");
    return protect([&] {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid reachable sampling policy");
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
                                          [](const auto& point) -> BtsReachablePoint {
                                              return {convert(point.position), point.pathLength};
                                          });
            *count = result.size();
            return status;
        });
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_sample(const BtsNavigationPath* path,
                                                               float spacing,
                                                               uint64_t maximum_samples,
                                                               BtsPathSamples** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null sample output");
    *output = nullptr;
    if (!path || !std::isfinite(spacing) || spacing <= 0
        || maximum_samples > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path sampling input");
    return protect([&]() -> BtsNavigationStatus {
        for (const auto& point : path->value.points)
            if (!point.position.finite())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "nonfinite path point");
        try {
            auto points = NavigationReachabilityQuery::samplePath(
                path->value, spacing, static_cast<std::size_t>(maximum_samples));
            *output = new BtsPathSamples{std::move(points)};
            return BTS_NAVIGATION_SUCCESS;
        } catch (const std::length_error&) {
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "path sampling output quota exceeded");
        }
    });
}
void BTS_NATIVE_CALL bts_navigation_path_samples_destroy(BtsPathSamples* samples) {
    delete samples;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_samples_count(const BtsPathSamples* samples,
                                                                      uint64_t* count) {
    if (!samples || !count)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid samples count");
    *count = samples->value.size();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_samples_copy(const BtsPathSamples* samples,
                                                                     uint64_t first,
                                                                     uint64_t count,
                                                                     BtsVec3* output) {
    if (!samples)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null samples");
    return copyRange(std::span<const Vec3>(samples->value), first, count, output, [](Vec3 point) {
        return convert(point);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_spatial_queries(
    const BtsNavigationVolume* volume, BtsSpatialQueries** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null spatial owner output");
    *output = nullptr;
    if (!volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid spatial volume");
    return protect([&] {
        *output = new BtsSpatialQueries{volume->value};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_spatial_queries(
    const BtsNavigationProvider* provider, BtsSpatialQueries** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null spatial owner output");
    *output = nullptr;
    if (!provider || !provider->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid spatial provider");
    const auto volume = providerVolume(provider);
    if (!volume)
        return fail(BTS_NAVIGATION_NOT_SUPPORTED, "provider has no native Volume spatial queries");
    return protect([&] {
        *output = new BtsSpatialQueries{volume};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_spatial_destroy(BtsSpatialQueries* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_spatial_navigable(const BtsSpatialQueries* value,
                                                                     const BtsVec3* point,
                                                                     float radius,
                                                                     uint32_t* output) {
    if (!value || !value->value || !point || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigability input");
    return protect([&] {
        *output =
            NavigationSpatialQuery::navigable(*value->value, convert(*point), radius) ? 1U : 0U;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_navigable_batch(const BtsSpatialQueries* value,
                                       const BtsVec3* points,
                                       uint64_t count,
                                       float radius,
                                       uint32_t* output) {
    if (!value || !value->value || !validBuffer(points, count) || !validBuffer(output, count))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigability batch");
    return protect([&] {
        const auto inputs = pointsFrom(points, count);
        const auto result = NavigationSpatialQuery::navigableBatch(*value->value, inputs, radius);
        for (std::size_t i = 0; i < result.size(); ++i)
            output[i] = result[i] ? 1U : 0U;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_project(const BtsSpatialQueries* value,
                               const BtsVec3* point,
                               const BtsSpatialQuerySettings* settings,
                               BtsSpatialProjection* output) {
    if (!value || !value->value || !point || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid projection input");
    return protect([&] {
        return withSettings(settings, [&](const auto& config) -> BtsNavigationStatus {
            const auto result =
                NavigationSpatialQuery::project(*value->value, convert(*point), config);
            *output = projection(result);
            return result ? BTS_NAVIGATION_SUCCESS
                          : fail(BTS_NAVIGATION_NOT_READY, "no projection within limits");
        });
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_project_batch(const BtsSpatialQueries* value,
                                     const BtsVec3* points,
                                     uint64_t count,
                                     const BtsSpatialQuerySettings* settings,
                                     BtsSpatialProjection* output) {
    if (!value || !value->value || !validBuffer(points, count) || !validBuffer(output, count))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid projection batch");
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
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_random(const BtsSpatialQueries* value,
                              const BtsAabb* region,
                              uint64_t requested_count,
                              const BtsSpatialQuerySettings* settings,
                              BtsVec3* output,
                              uint64_t* count) {
    if (!value || !value->value || !region || !count || !validBuffer(output, requested_count))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid spatial sampling input");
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
