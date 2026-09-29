
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory_tracker.h>
#include <beyond_the_stars/motion/trajectory/trajectory_tracking_setup.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
using namespace beyond_the_stars;
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void run() {
    auto volume = Volume::empty({{0, 0, 0}, {8, 8, 4}}, {.5F, 0, 32768});
    check(static_cast<bool>(volume), "world");
    Path path;
    path.points = {{{1, 1, 1}}, {{6, 1, 1}}};
    auto native = NavigationTrajectory::build(path, *volume.volume);
    auto copied = NavigationTrajectory::build(path, *volume.volume);
    check(native && copied, "curves");
    BtsNavigationTrajectory actual{std::move(*copied.trajectory)};
    const auto policy = trajectoryTrackingSettings([](auto& s) {
        s.maximumDeviation(.5F)
            .targetMovementThreshold(.25F)
            .projectionSpacing(.125F)
            .maximumProjectionSamples(100);
    });
    NavigationTrajectoryTracker expected(policy);
    BtsTrajectoryTrackingSettings settings = BTS_TRAJECTORY_TRACKING_SETTINGS_INIT;
    settings.maximum_deviation = policy.maximumDeviation;
    settings.target_movement_threshold = policy.targetMovementThreshold;
    settings.projection_spacing = policy.projectionSpacing;
    settings.maximum_projection_samples = policy.maximumProjectionSamples;
    BtsSpatialQueries source{volume.volume};
    BtsTrajectoryTracker* raw{};
    check(bts_navigation_tracker_create(&source, &settings, &raw) == 0 && raw, "create");
    const std::unique_ptr<BtsTrajectoryTracker, decltype(&bts_navigation_tracker_destroy)> tracker(
        raw, bts_navigation_tracker_destroy);
    source.value.reset(); // The tracker owns its source independently.
    BtsTrajectoryTrackingInfo info = BTS_TRAJECTORY_TRACKING_INFO_INIT;
    check(bts_navigation_tracker_info(raw, &info) == 0 && info.status == BTS_TRACKING_INVALID,
          "initial");
    const BtsVec3 agent{1, 1, 1};
    for (const Vec3 target : std::array{Vec3{6, 1, 1},
                                        Vec3{10, 1, 1},
                                        Vec3{10, 1, 1},
                                        Vec3{6, 1.1F, 1},
                                        Vec3{6, 1.2F, 1},
                                        Vec3{6, 1.3F, 1},
                                        Vec3{6, 1.3F, 1}}) {
        const BtsVec3 destination{target.x, target.y, target.z};
        const auto status = expected.update(*native.trajectory, *volume.volume, {1, 1, 1}, target);
        check(bts_navigation_tracker_update(raw, &actual, &agent, &destination, &info) == 0
                  && info.status == static_cast<uint32_t>(status)
                  && info.projected_distance == expected.projectedDistance()
                  && info.deviation == expected.deviation()
                  && actual.value.sourcePath().points.back().position
                         == native.trajectory->sourcePath().points.back().position,
              "exact native status/projection/endpoint parity");
    }
    const auto previous = info;
    auto malformed = info;
    malformed.struct_version = 99;
    check(bts_navigation_tracker_update(raw, &actual, &agent, &agent, &malformed)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && bts_navigation_tracker_info(raw, &info) == 0 && info.status == previous.status,
          "bad header is transactional");
    BtsVec3 invalid{std::numeric_limits<float>::quiet_NaN(), 0, 0};
    check(bts_navigation_tracker_update(raw, &actual, &invalid, &agent, &info) == 0
              && info.status == BTS_TRACKING_INVALID
              && info.projected_distance == previous.projected_distance,
          "native invalid observation");
    check(volume.volume->setOccupied(Int3{7, 7, 7}, true), "edit");
    check(bts_navigation_tracker_update(raw, &actual, &agent, &agent, &info) == 0
              && info.status == BTS_TRACKING_REPLAN_REQUIRED,
          "stale curve");
    volume.volume.reset();
    check(bts_navigation_tracker_reset(raw) == 0 && bts_navigation_tracker_info(raw, &info) == 0
              && info.status == BTS_TRACKING_INVALID && info.projected_distance == 0
              && info.deviation == 0,
          "reset and retained source");
    source.value = Volume::empty({{0, 0, 0}, {4, 4, 4}}, {1, 0, 4096}).volume;
    settings.projection_spacing = 0;
    BtsTrajectoryTracker* refused = raw;
    check(bts_navigation_tracker_create(&source, &settings, &refused)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && !refused,
          "invalid config");
}
} // namespace
int main() {
    try {
        run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
