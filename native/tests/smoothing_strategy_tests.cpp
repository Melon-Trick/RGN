#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/smoothing_settings.h>
#include <beyond_the_stars/motion/trajectory/smoothing_strategy.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>

namespace {
using namespace beyond_the_stars;
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Space final : public TrajectoryConstraint {
public:
    NavDomain domain{navigation_domains::volume};
    std::uint64_t revision{1};
    bool block{};
    TrajectoryConstraintStamp stamp() const override {
        return {domain, 42, revision};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return contains(a) && contains(b) && radius >= 0 && !block;
    }
};
void exportCurve(std::ostream& out, const char* name, const NavigationTrajectory& curve) {
    for (int i = 0; i <= 128; ++i) {
        const auto sample = curve.sampleNormalized(static_cast<float>(i) / 128);
        check(sample.has_value(), "missing curve sample");
        out << name << ',' << sample->position.x << ',' << sample->position.y << ','
            << sample->position.z << ',' << curve.length() << '\n';
    }
}
void contracts(std::ostream& output) {
    for (auto domain :
         {navigation_domains::volume, navigation_domains::ground, navigation_domains::surface})
        for (float scale : {.25F, 1.F, 16.F})
            for (bool reverse : {false, true})
                for (auto mode :
                     {SmoothingMode::linear, SmoothingMode::rounded, SmoothingMode::comfort}) {
                    Space space;
                    space.domain = domain;
                    Path path;
                    for (Vec3 p : {Vec3{0, 0, 0}, {2, 2, 1}, {4, 0, 2}})
                        path.points.push_back({p * scale});
                    if (reverse)
                        std::ranges::reverse(path.points);
                    SmoothingSettings smoothing;
                    smoothing.mode = mode;
                    smoothing.maximumKnotOffset = 2 * scale;
                    smoothing.preferredClearance = 0;
                    NavigationTrajectorySettings fitting;
                    fitting.maximumChordLength *= scale;
                    fitting.maximumCurveDeviation *= scale;
                    int calls = 0;
                    smoothing.strategy = std::make_shared<SmoothingStrategy>(
                        [&](const SmoothingContext& c, std::span<Vec3> points) {
                            check(c.stamp == space.stamp() && c.source.size() == path.points.size(),
                                  "host proposal context lost provenance or source");
                            ++calls;
                            points[1].y = scale;
                            return true;
                        });
                    auto built = NavigationTrajectory::build(path, space, fitting, smoothing);
                    check(built && calls == 1, "host smoother ignored, repeated or rejected");
                    check(built.trajectory->sourcePath().points[1].position
                              == path.points[1].position,
                          "source route changed");
                    const auto originalLength = built.trajectory->length();
                    if (domain == navigation_domains::volume && scale == 1 && !reverse
                        && mode == SmoothingMode::rounded) {
                        auto baseline = NavigationTrajectory::build(path, space, fitting);
                        check(static_cast<bool>(baseline), "baseline curve failed");
                        exportCurve(output, "builtin", *baseline.trajectory);
                        exportCurve(output, "host", *built.trajectory);
                    }
                    check(built.trajectory->retarget(space, path.points.back().position)
                                  == NavigationTrajectoryBuildStatus::success
                              && calls == 2,
                          "retarget lost retained strategy");
                    space.block = true;
                    check(built.trajectory->retarget(space, path.points.back().position)
                                  == NavigationTrajectoryBuildStatus::customSmoothingFailed
                              && built.trajectory->length() == originalLength,
                          "failed retarget changed published trajectory");
                    space.block = false;
                    for (int failure = 0; failure < 7; ++failure) {
                        smoothing.strategy = std::make_shared<SmoothingStrategy>(
                            [&](const SmoothingContext&, std::span<Vec3> points) {
                                switch (failure) {
                                    default:
                                        throw std::logic_error("unknown test fault");
                                    case 0:
                                        return false;
                                    case 1:
                                        throw std::runtime_error("host error");
                                    case 2:
                                        points.front().x += scale;
                                        break;
                                    case 3:
                                        points[1].x = std::numeric_limits<float>::quiet_NaN();
                                        break;
                                    case 4:
                                        points[1].y += 3 * scale;
                                        break;
                                    case 5:
                                        space.block = true;
                                        break;
                                    case 6:
                                        ++space.revision;
                                        break;
                                }
                                return true;
                            });
                        auto rejected =
                            NavigationTrajectory::build(path, space, fitting, smoothing);
                        check(!rejected
                                  && rejected.status
                                         == NavigationTrajectoryBuildStatus::customSmoothingFailed,
                              "invalid host proposal published a curve");
                        space.block = false;
                    }
                }
}
struct Owner {
    int references{}, calls{};
};
void BTS_NATIVE_CALL retain(void* data) {
    ++static_cast<Owner*>(data)->references;
}
void BTS_NATIVE_CALL release(void* data) {
    --static_cast<Owner*>(data)->references;
}
BtsNavigationStatus BTS_NATIVE_CALL propose(void* data,
                                            const BtsSmoothingContext* context,
                                            BtsVec3*) {
    ++static_cast<Owner*>(data)->calls;
    return context->knot_count >= 2 && context->domain != 0 ? BTS_NAVIGATION_SUCCESS
                                                            : BTS_NAVIGATION_INVALID_ARGUMENT;
}
void cOwnership() {
    Owner owner;
    BtsSmoothingStrategySettings settings = BTS_SMOOTHING_STRATEGY_SETTINGS_INIT;
    settings.user_data = &owner;
    settings.propose = propose;
    settings.retain = retain;
    settings.release = release;
    BtsSmoothingStrategy* strategy{};
    check(bts_smoothing_strategy_create(&settings, &strategy) == BTS_NAVIGATION_SUCCESS
              && owner.references == 1,
          "C smoother ownership creation");
    BtsNavigationVolumeCreateInfo config = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    config.bounds = {{0, 0, 0}, {8, 8, 8}};
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&config, &volume) == BTS_NAVIGATION_SUCCESS, "C volume");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {2, 2, 2};
    query.goal = {6, 6, 6};
    BtsNavigationPath* path{};
    check(bts_navigation_path_find(volume, &query, &path) == BTS_NAVIGATION_SUCCESS, "C path");
    BtsNavigationTrajectorySettings fitting = BTS_NAVIGATION_TRAJECTORY_SETTINGS_INIT;
    BtsSmoothingSettings smoothing = BTS_SMOOTHING_SETTINGS_INIT;
    BtsNavigationTrajectory* trajectory{};
    check(bts_navigation_trajectory_create_custom(
              path, volume, &fitting, &smoothing, strategy, &trajectory)
                  == BTS_NAVIGATION_SUCCESS
              && owner.calls == 1,
          "C host fit");
    BtsNavigationAgentProfile agent = BTS_NAVIGATION_AGENT_PROFILE_INIT;
    BtsMovementControllerSettings movement = BTS_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    movement.custom_smoothing = strategy;
    BtsMovementController *controller{}, *legacy{};
    check(bts_movement_controller_create(&agent, &movement, &controller) == BTS_NAVIGATION_SUCCESS,
          "C controller custom settings");
    movement.struct_size =
        static_cast<std::uint32_t>(offsetof(BtsMovementControllerSettings, custom_smoothing));
    check(bts_movement_controller_create(&agent, &movement, &legacy) == BTS_NAVIGATION_SUCCESS,
          "legacy controller prefix rejected");
    ++movement.struct_size;
    BtsMovementController* truncated{};
    check(bts_movement_controller_create(&agent, &movement, &truncated)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && !truncated,
          "truncated controller tail accepted");
    bts_smoothing_strategy_destroy(strategy);
    check(owner.references == 1, "trajectory did not retain host owner");
    bts_navigation_trajectory_destroy(trajectory);
    check(owner.references == 1, "controller lost host owner");
    bts_movement_controller_destroy(controller);
    check(owner.references == 0, "legacy prefix retained the new tail or controller leaked owner");
    bts_movement_controller_destroy(legacy);
    bts_navigation_path_destroy(path);
    bts_navigation_volume_destroy(volume);
    settings.release = nullptr;
    strategy = nullptr;
    check(bts_smoothing_strategy_create(&settings, &strategy) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !strategy,
          "unpaired ownership accepted");
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::ofstream output;
        if (argc > 1)
            output.open(argv[1]);
        output << "curve,x,y,z,length\n";
        contracts(output);
        cOwnership();
        std::cout
            << "Custom smoothing: common contexts, failures, retarget and C ownership passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return EXIT_FAILURE;
    }
}
