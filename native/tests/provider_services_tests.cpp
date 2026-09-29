
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/inspection_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/plugin_api.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume.h>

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

using namespace beyond_the_stars;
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
    BtsNavigationProvider provider{native};
    auto info = output<BtsProviderInfo>();
    check(bts_navigation_provider_info(&provider, &info) == 0
              && info.domain == native->domain().value() && info.valid == 1
              && info.revision == native->revision(),
          "direct metadata");
    const auto revision = native->queryRevision();
    check(info.has_query_revision == revision.has_value()
              && info.query_revision == revision.value_or(0),
          "checked revision");
    auto capabilities = output<BtsQueryCapabilities>();
    check(bts_navigation_provider_query_capabilities(&provider, &capabilities) == 0
              && capabilities.supported_features == native->queryCapabilities().supported,
          "capability declaration");
    BtsInspectionSettings settings = BTS_INSPECTION_SETTINGS_INIT;
    settings.maximum_primitives = 3;
    BtsNavigationInspection* inspection{};
    check(bts_navigation_provider_inspect(&provider, &settings, &inspection) == 0, "inspection");
    auto inspectionInfo = output<BtsInspectionInfo>();
    check(bts_navigation_inspection_get_info(inspection, &inspectionInfo) == 0
              && inspectionInfo.domain == info.domain && inspectionInfo.primitive_count <= 3,
          "inspection budget");
    bts_navigation_inspection_destroy(inspection);
    for (int direction = 0; direction < 2; ++direction) {
        BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
        query.start = plugin_detail::convert(from);
        query.goal = plugin_detail::convert(to);
        BtsNavigationEstimate* estimate{};
        check(bts_navigation_provider_estimate(&provider, &query, &estimate) == 0, "estimate");
        auto actual = output<BtsEstimateInfo>();
        check(bts_navigation_estimate_info(estimate, &actual) == 0, "estimate metadata");
        auto expected = native->estimatePath(from, to);
        check(actual.status == static_cast<uint32_t>(expected.status)
                  && std::abs(actual.cost - expected.cost) < .001F
                  && actual.has_path == expected.materializedPath.has_value(),
              "native estimate parity");
        uint64_t bytes{};
        check(bts_navigation_estimate_message(estimate, nullptr, 0, &bytes) == 0
                  && bytes == expected.message.size(),
              "diagnostic text");
        BtsNavigationPath* materialized{};
        check(bts_navigation_estimate_path(estimate, &materialized)
                  == (actual.has_path ? BTS_NAVIGATION_SUCCESS : BTS_NAVIGATION_NOT_READY),
              "optional path");
        bts_navigation_estimate_destroy(estimate);
        bts_navigation_path_destroy(materialized);
        BtsNavigationPath* path{};
        check(bts_navigation_provider_find_path(&provider, &query, &path) == 0, "route");
        BtsRetainedConstraint* oracle{};
        const auto status = bts_navigation_provider_capture_constraint(&provider, path, &oracle);
        check(status
                  == (supportsConstraint ? BTS_NAVIGATION_SUCCESS : BTS_NAVIGATION_NOT_SUPPORTED),
              "explicit oracle availability");
        if (oracle) {
            const auto expectedOracle = native->captureMotionConstraint(path->value);
            const auto point = plugin_detail::convert(path->value.points.front().position);
            const auto end = plugin_detail::convert(path->value.points.back().position);
            BtsTrajectoryConstraintStamp stamp{};
            uint32_t allowed{};
            float room{};
            check(bts_navigation_constraint_stamp(oracle, &stamp) == 0
                      && stamp.domain == info.domain,
                  "stamp");
            check(bts_navigation_constraint_contains(oracle, &point, &allowed) == 0
                      && (allowed != 0) == expectedOracle->contains(plugin_detail::convert(point)),
                  "contains");
            check(bts_navigation_constraint_permits_segment(oracle, &point, &end, .1F, &allowed)
                          == 0
                      && (allowed != 0)
                             == expectedOracle->permitsSegment(
                                 plugin_detail::convert(point), plugin_detail::convert(end), .1F),
                  "swept oracle parity");
            check(bts_navigation_constraint_preferred_room(oracle, &point, .1F, 1.F, &room) == 0
                      && room
                             == expectedOracle->preferredRoom(
                                 plugin_detail::convert(point), .1F, 1.F),
                  "room parity");
            bts_navigation_constraint_destroy(oracle);
        }
        bts_navigation_path_destroy(path);
        std::swap(from, to);
    }
}
void hostServices() {
    int references{};
    BtsTrajectoryConstraint callbacks = BTS_TRAJECTORY_CONSTRAINT_INIT;
    callbacks.user_data = &references;
    callbacks.stamp = [](void*, BtsTrajectoryConstraintStamp* out) -> BtsNavigationStatus {
        *out = {19, 41, 3};
        return BTS_NAVIGATION_SUCCESS;
    };
    callbacks.contains = [](void*, const BtsVec3* p, uint32_t* out) -> BtsNavigationStatus {
        *out = p->x >= 0 ? 1U : 0U;
        return BTS_NAVIGATION_SUCCESS;
    };
    callbacks.permits_segment = [](void*,
                                   const BtsVec3* a,
                                   const BtsVec3* b,
                                   float r,
                                   uint32_t* out) -> BtsNavigationStatus {
        *out = a->x >= r && b->x >= r ? 1U : 0U;
        return BTS_NAVIGATION_SUCCESS;
    };
    callbacks.preferred_room =
        [](void*, const BtsVec3*, float, float horizon, float* out) -> BtsNavigationStatus {
        *out = horizon * .5F;
        return BTS_NAVIGATION_SUCCESS;
    };
    BtsRetainedConstraintSettings settings = BTS_RETAINED_CONSTRAINT_SETTINGS_INIT;
    settings.callbacks = &callbacks;
    settings.user_data = &references;
    settings.retain = [](void* value) { ++*static_cast<int*>(value); };
    settings.release = [](void* value) { --*static_cast<int*>(value); };
    BtsRetainedConstraint* constraint{};
    check(bts_navigation_constraint_create(&settings, &constraint) == 0 && references == 1,
          "retained host oracle");
    BtsRetainedConstraint* alias{};
    check(bts_navigation_constraint_retain(constraint, &alias) == 0 && references == 1,
          "shared alias");
    bts_navigation_constraint_destroy(constraint);
    BtsVec3 point{2, 0, 0};
    float room{};
    check(bts_navigation_constraint_preferred_room(alias, &point, .2F, 2, &room) == 0 && room == 1,
          "host room");
    BtsTrajectoryConstraint borrowed = BTS_TRAJECTORY_CONSTRAINT_INIT;
    check(bts_navigation_constraint_callbacks(alias, &borrowed) == 0 && borrowed.preferred_room,
          "room callback view");
    check(borrowed.preferred_room(borrowed.user_data, &point, .2F, 4, &room) == 0 && room == 2,
          "room callback forwarding");
    bts_navigation_constraint_destroy(alias);
    check(references == 0, "last owner releases");
    alignas(BtsTrajectoryConstraint) std::array<std::byte, 40> legacy{};
    callbacks.struct_size = 40;
    std::memcpy(legacy.data(), &callbacks, legacy.size());
    settings.callbacks = reinterpret_cast<const BtsTrajectoryConstraint*>(legacy.data());
    check(bts_navigation_constraint_create(&settings, &constraint) == 0, "legacy oracle prefix");
    check(bts_navigation_constraint_preferred_room(constraint, &point, .2F, 1, &room) == 0
              && room == constraint->value->TrajectoryConstraint::preferredRoom({2, 0, 0}, .2F, 1),
          "native default room");
    bts_navigation_constraint_destroy(constraint);
    BtsPluginProviderDescriptor descriptor = BTS_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    descriptor.name = {"host-services", 13};
    descriptor.domain = 19;
    descriptor.bounds = {{0, 0, 0}, {4, 4, 4}};
    descriptor.plan = [](void*, const BtsPluginPathRequest*) -> BtsPluginPathStatus {
        return BTS_PLUGIN_PATH_NO_PATH;
    };
    BtsNavigationProviderSettings providerSettings = BTS_NAVIGATION_PROVIDER_SETTINGS_INIT;
    providerSettings.descriptor = &descriptor;
    providerSettings.user_data = &references;
    providerSettings.retain = settings.retain;
    providerSettings.release = settings.release;
    providerSettings.inspect = [](void*,
                                  const BtsInspectionSettings* request,
                                  BtsNavigationInspection** result) -> BtsNavigationStatus {
        BtsInspectionInfo info = BTS_INSPECTION_INFO_INIT;
        info.domain = 19;
        info.source = 41;
        info.revision = 3;
        info.supported_layers = BTS_INSPECTION_REGIONS;
        info.available_layers = info.supported_layers;
        BtsInspectionPrimitive primitive = BTS_INSPECTION_PRIMITIVE_INIT;
        primitive.layer = info.supported_layers;
        primitive.points[0] = {2, 1, 1};
        primitive.reference = 7;
        info.primitive_count = request->maximum_primitives && request->maximum_work_items
                                       && (request->layers & info.available_layers)
                                   ? 1
                                   : 0;
        info.work_items = info.primitive_count;
        return bts_navigation_inspection_create(&info, &primitive, info.primitive_count, result);
    };
    providerSettings.capture_constraint =
        [](void*,
           const BtsNavigationPath* path,
           BtsRetainedConstraint** result) -> BtsNavigationStatus {
        check(path->value.points.size() == 2 && path->value.volumeRevisions.size() == 1,
              "complete callback path");
        *result = nullptr;
        return BTS_NAVIGATION_NOT_SUPPORTED;
    };
    BtsNavigationProvider* provider{};
    check(bts_navigation_provider_create(&providerSettings, &provider) == 0 && references == 1,
          "provider retained");
    BtsInspectionSettings request = BTS_INSPECTION_SETTINGS_INIT;
    request.layers = BTS_INSPECTION_REGIONS;
    request.maximum_primitives = 1;
    BtsNavigationInspection* captured{};
    check(bts_navigation_provider_inspect(provider, &request, &captured) == 0
              && captured->value.primitives.size() == 1,
          "host inspection");
    bts_navigation_inspection_destroy(captured);
    request.maximum_primitives = 0;
    check(bts_navigation_provider_inspect(provider, &request, &captured) == 0
              && captured->value.primitives.empty() && captured->value.available == request.layers,
          "availability only");
    bts_navigation_inspection_destroy(captured);
    BtsNavigationPath path;
    path.value.points.resize(2);
    path.value.volumeRevisions.push_back({41, 3});
    check(bts_navigation_provider_capture_constraint(provider, &path, &constraint)
                  == BTS_NAVIGATION_NOT_SUPPORTED
              && !constraint,
          "explicit host refusal");
    bts_navigation_provider_destroy(provider);
    check(references == 0, "provider released");
    alignas(BtsNavigationProviderSettings) std::array<std::byte, 40> oldProvider{};
    providerSettings.struct_size = 40;
    std::memcpy(oldProvider.data(), &providerSettings, oldProvider.size());
    check(bts_navigation_provider_create(
              reinterpret_cast<const BtsNavigationProviderSettings*>(oldProvider.data()), &provider)
              == 0,
          "legacy provider prefix");
    check(bts_navigation_provider_inspect(provider, &request, &captured) == 0
              && captured->value.status == InspectionStatus::unavailable,
          "legacy unavailable");
    bts_navigation_inspection_destroy(captured);
    bts_navigation_provider_destroy(provider);
    BtsInspectionInfo bad = BTS_INSPECTION_INFO_INIT;
    bad.available_layers = BTS_INSPECTION_REGIONS;
    check(bts_navigation_inspection_create(&bad, nullptr, 0, &captured)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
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
#if defined(BEYONDTHESTARS_HAS_GROUND)
    auto ground = std::make_shared<GroundNavigationProvider>();
    check(static_cast<bool>(ground->build(floor, {{-4, -4, -1}, {4, 4, 2}})), "ground build");
    domain(ground, {-2, -1, 0}, {2, 1, 0}, false);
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
