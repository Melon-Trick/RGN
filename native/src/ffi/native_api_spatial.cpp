#include <beyond_the_stars/ffi/copy_range.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/native_volume_source.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>

#include <optional>
#include <span>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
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
        const auto& budget = in->scratch_budget->value;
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
} // namespace
extern "C" {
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
