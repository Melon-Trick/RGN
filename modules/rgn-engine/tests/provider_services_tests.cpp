
#include <rgn/engine/navigation_engine.h>
#include <rgn/native_api.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_planner.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/engine/plugins/plugin_geometry_conversion.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/motion/motion_handles.h>   // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/path_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/inspection_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/foundation/navigation_inspection.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/navigation/surface/surface_navigation_provider.h>
#include <rgn/plugin_api.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

using namespace rgn;
namespace {
void check(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
template <class T>
T output() {
    T value{};
    value.struct_size = sizeof(value);
    value.struct_version = 1;
    return value;
}
void domain(const std::shared_ptr<const INavigationProvider>& native,
            Vec3 from,
            Vec3 to,
            bool supportsConstraint) {
    RgnNavigationProvider provider{native};
    auto info = output<RgnProviderInfo>();
    check(rgn_navigation_provider_info(&provider, &info) == 0
              && info.domain == native->domain().value() && info.valid == 1
              && info.revision == native->revision(),
          "direct metadata");
    const auto revision = native->queryRevision();
    check(info.has_query_revision == revision.has_value()
              && info.query_revision == revision.value_or(0),
          "checked revision");
    auto capabilities = output<RgnQueryCapabilities>();
    check(rgn_navigation_provider_query_capabilities(&provider, &capabilities) == 0
              && capabilities.supported_features == native->queryCapabilities().supported,
          "capability declaration");
    RgnInspectionSettings settings = RGN_INSPECTION_SETTINGS_INIT;
    settings.maximum_primitives = 3;
    RgnNavigationInspection* inspection{};
    check(rgn_navigation_provider_inspect(&provider, &settings, &inspection) == 0, "inspection");
    auto inspectionInfo = output<RgnInspectionInfo>();
    check(rgn_navigation_inspection_get_info(inspection, &inspectionInfo) == 0
              && inspectionInfo.domain == info.domain && inspectionInfo.primitive_count <= 3,
          "inspection budget");
    rgn_navigation_inspection_destroy(inspection);
    for (int direction = 0; direction < 2; ++direction) {
        RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
        query.start = plugin_detail::convert(from);
        query.goal = plugin_detail::convert(to);
        RgnNavigationEstimate* estimate{};
        check(rgn_navigation_provider_estimate(&provider, &query, &estimate) == 0, "estimate");
        auto actual = output<RgnEstimateInfo>();
        check(rgn_navigation_estimate_info(estimate, &actual) == 0, "estimate metadata");
        auto expected = native->estimatePath(from, to);
        check(actual.status == static_cast<uint32_t>(expected.status)
                  && std::abs(actual.cost - expected.cost) < .001F
                  && actual.has_path == expected.materializedPath.has_value(),
              "native estimate parity");
        uint64_t bytes{};
        check(rgn_navigation_estimate_message(estimate, nullptr, 0, &bytes) == 0
                  && bytes == expected.message.size(),
              "diagnostic text");
        RgnNavigationPath* materialized{};
        check(rgn_navigation_estimate_path(estimate, &materialized)
                  == (actual.has_path ? RGN_NAVIGATION_SUCCESS : RGN_NAVIGATION_NOT_READY),
              "optional path");
        rgn_navigation_estimate_destroy(estimate);
        rgn_navigation_path_destroy(materialized);
        RgnNavigationPath* path{};
        check(rgn_navigation_provider_find_path(&provider, &query, &path) == 0, "route");
        RgnRetainedConstraint* oracle{};
        const auto status = rgn_navigation_provider_capture_constraint(&provider, path, &oracle);
        check(status
                  == (supportsConstraint ? RGN_NAVIGATION_SUCCESS : RGN_NAVIGATION_NOT_SUPPORTED),
              "explicit oracle availability");
        if (oracle) {
            const auto expectedOracle = native->captureMotionConstraint(path->value);
            const auto point = plugin_detail::convert(path->value.points.front().position);
            const auto end = plugin_detail::convert(path->value.points.back().position);
            RgnTrajectoryConstraintStamp stamp{};
            uint32_t allowed{};
            float room{};
            check(rgn_navigation_constraint_stamp(oracle, &stamp) == 0
                      && stamp.domain == info.domain,
                  "stamp");
            check(rgn_navigation_constraint_contains(oracle, &point, &allowed) == 0
                      && (allowed != 0) == expectedOracle->contains(plugin_detail::convert(point)),
                  "contains");
            check(rgn_navigation_constraint_permits_segment(oracle, &point, &end, .1F, &allowed)
                          == 0
                      && (allowed != 0)
                             == expectedOracle->permitsSegment(
                                 plugin_detail::convert(point), plugin_detail::convert(end), .1F),
                  "swept oracle parity");
            check(rgn_navigation_constraint_preferred_room(oracle, &point, .1F, 1.F, &room) == 0
                      && room
                             == expectedOracle->preferredRoom(
                                 plugin_detail::convert(point), .1F, 1.F),
                  "room parity");
            rgn_navigation_constraint_destroy(oracle);
        }
        rgn_navigation_path_destroy(path);
        std::swap(from, to);
    }
}
#if defined(RGN_HAS_GROUND)
void closeGroundEndpoints(const std::shared_ptr<GroundNavigationProvider>& native) {
    RgnNavigationProvider provider{native};
    const float cellSize = GroundBuildSettings{}.cellSize;
    for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}})
        for (const float sign : {-1.F, 1.F}) {
            RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
            const Vec3 start{-1, 0, 0};
            const Vec3 goal = start + axis * (sign * cellSize / 16.F);
            query.start = plugin_detail::convert(start);
            query.goal = plugin_detail::convert(goal);
            RgnNavigationPath* path{};
            check(rgn_navigation_provider_find_path(&provider, &query, &path) == 0,
                  "C Ground close query");
            RgnPathPoint last{};
            const bool retained = rgn_navigation_path_point_count(path) == 2
                                  && rgn_navigation_path_point(path, 1, &last) == 0
                                  && last.position.x == goal.x && last.position.y == goal.y;
            rgn_navigation_path_destroy(path);
            check(retained, "C Ground result must retain a distinct short funnel endpoint");
        }
}
#endif

void hostServices() {
    int references{};
    RgnTrajectoryConstraint callbacks = RGN_TRAJECTORY_CONSTRAINT_INIT;
    callbacks.user_data = &references;
    callbacks.stamp = [](void*, RgnTrajectoryConstraintStamp* out) -> RgnNavigationStatus {
        *out = {19, 41, 3};
        return RGN_NAVIGATION_SUCCESS;
    };
    callbacks.contains = [](void*, const RgnVec3* p, uint32_t* out) -> RgnNavigationStatus {
        *out = p->x >= 0 ? 1U : 0U;
        return RGN_NAVIGATION_SUCCESS;
    };
    callbacks.permits_segment = [](void*,
                                   const RgnVec3* a,
                                   const RgnVec3* b,
                                   float r,
                                   uint32_t* out) -> RgnNavigationStatus {
        *out = a->x >= r && b->x >= r ? 1U : 0U;
        return RGN_NAVIGATION_SUCCESS;
    };
    callbacks.preferred_room =
        [](void*, const RgnVec3*, float, float horizon, float* out) -> RgnNavigationStatus {
        *out = horizon * .5F;
        return RGN_NAVIGATION_SUCCESS;
    };
    RgnRetainedConstraintSettings settings = RGN_RETAINED_CONSTRAINT_SETTINGS_INIT;
    settings.callbacks = &callbacks;
    settings.user_data = &references;
    settings.retain = [](void* value) { ++*static_cast<int*>(value); };
    settings.release = [](void* value) { --*static_cast<int*>(value); };
    RgnRetainedConstraint* constraint{};
    check(rgn_navigation_constraint_create(&settings, &constraint) == 0 && references == 1,
          "retained host oracle");
    RgnRetainedConstraint* alias{};
    check(rgn_navigation_constraint_retain(constraint, &alias) == 0 && references == 1,
          "shared alias");
    rgn_navigation_constraint_destroy(constraint);
    RgnVec3 point{2, 0, 0};
    float room{};
    check(rgn_navigation_constraint_preferred_room(alias, &point, .2F, 2, &room) == 0 && room == 1,
          "host room");
    RgnTrajectoryConstraint borrowed = RGN_TRAJECTORY_CONSTRAINT_INIT;
    check(rgn_navigation_constraint_callbacks(alias, &borrowed) == 0 && borrowed.preferred_room,
          "room callback view");
    check(borrowed.preferred_room(borrowed.user_data, &point, .2F, 4, &room) == 0 && room == 2,
          "room callback forwarding");
    rgn_navigation_constraint_destroy(alias);
    check(references == 0, "last owner releases");
    alignas(RgnTrajectoryConstraint) std::array<std::byte, 40> legacy{};
    callbacks.struct_size = 40;
    std::memcpy(legacy.data(), &callbacks, legacy.size());
    settings.callbacks = reinterpret_cast<const RgnTrajectoryConstraint*>(legacy.data());
    check(rgn_navigation_constraint_create(&settings, &constraint) == 0, "legacy oracle prefix");
    check(rgn_navigation_constraint_preferred_room(constraint, &point, .2F, 1, &room) == 0
              && room == constraint->value->TrajectoryConstraint::preferredRoom({2, 0, 0}, .2F, 1),
          "native default room");
    rgn_navigation_constraint_destroy(constraint);
    RgnPluginProviderDescriptor descriptor = RGN_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    descriptor.name = {"host-services", 13};
    descriptor.domain = 19;
    descriptor.bounds = {{0, 0, 0}, {4, 4, 4}};
    descriptor.plan = [](void*, const RgnPluginPathRequest*) -> RgnPluginPathStatus {
        return RGN_PLUGIN_PATH_NO_PATH;
    };
    RgnNavigationProviderSettings providerSettings = RGN_NAVIGATION_PROVIDER_SETTINGS_INIT;
    providerSettings.descriptor = &descriptor;
    providerSettings.user_data = &references;
    providerSettings.retain = settings.retain;
    providerSettings.release = settings.release;
    providerSettings.inspect = [](void*,
                                  const RgnInspectionSettings* request,
                                  RgnNavigationInspection** result) -> RgnNavigationStatus {
        RgnInspectionInfo info = RGN_INSPECTION_INFO_INIT;
        info.domain = 19;
        info.source = 41;
        info.revision = 3;
        info.supported_layers = RGN_INSPECTION_REGIONS;
        info.available_layers = info.supported_layers;
        RgnInspectionPrimitive primitive = RGN_INSPECTION_PRIMITIVE_INIT;
        primitive.layer = info.supported_layers;
        primitive.points[0] = {2, 1, 1};
        primitive.reference = 7;
        info.primitive_count = request->maximum_primitives && request->maximum_work_items
                                       && (request->layers & info.available_layers)
                                   ? 1
                                   : 0;
        info.work_items = info.primitive_count;
        return rgn_navigation_inspection_create(&info, &primitive, info.primitive_count, result);
    };
    providerSettings.capture_constraint =
        [](void*,
           const RgnNavigationPath* path,
           RgnRetainedConstraint** result) -> RgnNavigationStatus {
        check(path->value.points.size() == 2 && path->value.volumeRevisions.size() == 1,
              "complete callback path");
        *result = nullptr;
        return RGN_NAVIGATION_NOT_SUPPORTED;
    };
    RgnNavigationProvider* provider{};
    check(rgn_navigation_provider_create(&providerSettings, &provider) == 0 && references == 1,
          "provider retained");
    RgnInspectionSettings request = RGN_INSPECTION_SETTINGS_INIT;
    request.layers = RGN_INSPECTION_REGIONS;
    request.maximum_primitives = 1;
    RgnNavigationInspection* captured{};
    check(rgn_navigation_provider_inspect(provider, &request, &captured) == 0
              && captured->value.primitives.size() == 1,
          "host inspection");
    rgn_navigation_inspection_destroy(captured);
    request.maximum_primitives = 0;
    check(rgn_navigation_provider_inspect(provider, &request, &captured) == 0
              && captured->value.primitives.empty() && captured->value.available == request.layers,
          "availability only");
    rgn_navigation_inspection_destroy(captured);
    RgnNavigationPath path;
    path.value.points.resize(2);
    path.value.volumeRevisions.push_back({41, 3});
    check(rgn_navigation_provider_capture_constraint(provider, &path, &constraint)
                  == RGN_NAVIGATION_NOT_SUPPORTED
              && !constraint,
          "explicit host refusal");
    rgn_navigation_provider_destroy(provider);
    check(references == 0, "provider released");
    alignas(RgnNavigationProviderSettings) std::array<std::byte, 40> oldProvider{};
    providerSettings.struct_size = 40;
    std::memcpy(oldProvider.data(), &providerSettings, oldProvider.size());
    check(rgn_navigation_provider_create(
              reinterpret_cast<const RgnNavigationProviderSettings*>(oldProvider.data()), &provider)
              == 0,
          "legacy provider prefix");
    check(rgn_navigation_provider_inspect(provider, &request, &captured) == 0
              && captured->value.status == InspectionStatus::unavailable,
          "legacy unavailable");
    rgn_navigation_inspection_destroy(captured);
    rgn_navigation_provider_destroy(provider);
    RgnInspectionInfo bad = RGN_INSPECTION_INFO_INIT;
    bad.available_layers = RGN_INSPECTION_REGIONS;
    check(rgn_navigation_inspection_create(&bad, nullptr, 0, &captured)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && !captured,
          "invalid availability refused");
}
void run() {
    hostServices();
    auto volume = Volume::empty({{-4, -4, -4}, {4, 4, 4}}, {1.F}).volume;
    domain(std::make_shared<VolumeNavigationProvider>(volume),
           {-2.5F, -1.5F, -.5F},
           {2.5F, 1.5F, -.5F},
           true);
    TriangleSoup floor(
        {{{-4, -4, 0}, {4, -4, 0}, {4, 4, 0}}, {{-4, -4, 0}, {4, 4, 0}, {-4, 4, 0}}});
    auto surface = std::make_shared<SurfaceNavigationProvider>();
    check(static_cast<bool>(surface->build(floor)), "surface build");
    domain(surface, {-2, -1, 0}, {2, 1, 0}, false);
#if defined(RGN_HAS_GROUND)
    auto ground = std::make_shared<GroundNavigationProvider>();
    check(static_cast<bool>(ground->build(floor, {{-4, -4, -1}, {4, 4, 2}})), "ground build");
    domain(ground, {-2, -1, 0}, {2, 1, 0}, false);
    closeGroundEndpoints(ground);
#endif
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Provider service contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
