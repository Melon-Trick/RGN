#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>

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
void run() {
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
