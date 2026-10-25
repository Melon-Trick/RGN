#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/motion/trajectory/smoothing_strategy.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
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
using namespace rgn;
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
void RGN_NATIVE_CALL retain(void* data) {
    ++static_cast<Owner*>(data)->references;
}
void RGN_NATIVE_CALL release(void* data) {
    --static_cast<Owner*>(data)->references;
}
RgnNavigationStatus RGN_NATIVE_CALL propose(void* data,
                                            const RgnSmoothingContext* context,
                                            RgnVec3*) {
    ++static_cast<Owner*>(data)->calls;
    return context->knot_count >= 2 && context->domain != 0 ? RGN_NAVIGATION_SUCCESS
                                                            : RGN_NAVIGATION_INVALID_ARGUMENT;
}
void cOwnership() {
    Owner owner;
    RgnSmoothingStrategySettings settings = RGN_SMOOTHING_STRATEGY_SETTINGS_INIT;
    settings.user_data = &owner;
    settings.propose = propose;
    settings.retain = retain;
    settings.release = release;
    RgnSmoothingStrategy* strategy{};
    check(rgn_smoothing_strategy_create(&settings, &strategy) == RGN_NAVIGATION_SUCCESS
              && owner.references == 1,
          "C smoother ownership creation");
    RgnNavigationVolumeCreateInfo config = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    config.bounds = {{0, 0, 0}, {8, 8, 8}};
    RgnNavigationVolume* volume{};
    check(rgn_navigation_volume_create(&config, &volume) == RGN_NAVIGATION_SUCCESS, "C volume");
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = {2, 2, 2};
    query.goal = {6, 6, 6};
    RgnNavigationPath* path{};
    check(rgn_navigation_path_find(volume, &query, &path) == RGN_NAVIGATION_SUCCESS, "C path");
    RgnNavigationTrajectorySettings fitting = RGN_NAVIGATION_TRAJECTORY_SETTINGS_INIT;
    RgnSmoothingSettings smoothing = RGN_SMOOTHING_SETTINGS_INIT;
    RgnNavigationTrajectory* trajectory{};
    check(rgn_navigation_trajectory_create_custom(
              path, volume, &fitting, &smoothing, strategy, &trajectory)
                  == RGN_NAVIGATION_SUCCESS
              && owner.calls == 1,
          "C host fit");
    RgnNavigationAgentProfile agent = RGN_NAVIGATION_AGENT_PROFILE_INIT;
    RgnMovementControllerSettings movement = RGN_MOVEMENT_CONTROLLER_SETTINGS_INIT;
    movement.custom_smoothing = strategy;
    RgnMovementController *controller{}, *legacy{};
    check(rgn_movement_controller_create(&agent, &movement, &controller) == RGN_NAVIGATION_SUCCESS,
          "C controller custom settings");
    movement.struct_size =
        static_cast<std::uint32_t>(offsetof(RgnMovementControllerSettings, custom_smoothing));
    check(rgn_movement_controller_create(&agent, &movement, &legacy) == RGN_NAVIGATION_SUCCESS,
          "legacy controller prefix rejected");
    ++movement.struct_size;
    RgnMovementController* truncated{};
    check(rgn_movement_controller_create(&agent, &movement, &truncated)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && !truncated,
          "truncated controller tail accepted");
    rgn_smoothing_strategy_destroy(strategy);
    check(owner.references == 1, "trajectory did not retain host owner");
    rgn_navigation_trajectory_destroy(trajectory);
    check(owner.references == 1, "controller lost host owner");
    rgn_movement_controller_destroy(controller);
    check(owner.references == 0, "legacy prefix retained the new tail or controller leaked owner");
    rgn_movement_controller_destroy(legacy);
    rgn_navigation_path_destroy(path);
    rgn_navigation_volume_destroy(volume);
    settings.release = nullptr;
    strategy = nullptr;
    check(rgn_smoothing_strategy_create(&settings, &strategy) == RGN_NAVIGATION_INVALID_ARGUMENT
              && !strategy,
          "unpaired ownership accepted");
}
void cAdaptiveCertificates() {
    std::size_t variants{};
    for (const float scale : {.25F, 1.F, 4.F})
        for (const float shift : {0.F, 7.F})
            for (const bool reverse : {false, true})
                for (const bool repaired : {false, true}) {
                    Owner owner;
                    RgnSmoothingStrategySettings host = RGN_SMOOTHING_STRATEGY_SETTINGS_INIT;
                    host.user_data = &owner;
                    host.propose = propose;
                    host.retain = retain;
                    host.release = release;
                    RgnSmoothingStrategy* strategy{};
                    check(rgn_smoothing_strategy_create(&host, &strategy) == RGN_NAVIGATION_SUCCESS,
                          "C adaptive identity strategy");
                    RgnNavigationVolumeCreateInfo config = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
                    config.bounds = {{-scale, shift - scale, -scale},
                                     {(repaired ? 4.F : 3.F) * scale,
                                      shift + (repaired ? 1.140625F : 1.125F) * scale,
                                      scale}};
                    config.voxel_size = .125F * scale;
                    RgnNavigationVolume* volume{};
                    check(rgn_navigation_volume_create(&config, &volume) == RGN_NAVIGATION_SUCCESS,
                          "C adaptive half-space volume");
                    std::array<RgnPathDataPoint, 4> points{};
                    points[0].position = {0, shift, 0};
                    points[1].position = {scale, shift + scale, 0};
                    points[2].position = {2 * scale, shift, 0};
                    if (repaired) {
                        points[2].position = {2 * scale, shift + scale, 0};
                        points[3].position = {3 * scale, shift, 0};
                    }
                    auto selected = std::span(points).first(repaired ? 4U : 3U);
                    if (reverse)
                        std::ranges::reverse(selected);
                    RgnNavigationPathData data{};
                    data.struct_size = sizeof(data);
                    data.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
                    data.summary.hierarchy_layer = UINT32_MAX;
                    data.point_count = selected.size();
                    data.points = points.data();
                    RgnNavigationPath* path{};
                    check(rgn_navigation_path_create_data(&data, &path) == RGN_NAVIGATION_SUCCESS,
                          "C adaptive source path");
                    RgnNavigationTrajectorySettings fitting =
                        RGN_NAVIGATION_TRAJECTORY_SETTINGS_INIT;
                    fitting.agent_radius = .0625F * scale;
                    fitting.tangent_scale = 1;
                    fitting.maximum_chord_length = 4 * scale;
                    fitting.maximum_curve_deviation = .5F * scale;
                    fitting.maximum_samples = 64;
                    fitting.maximum_repair_iterations = 1;
                    RgnSmoothingSettings smoothing = RGN_SMOOTHING_SETTINGS_INIT;
                    smoothing.mode = RGN_SMOOTHING_CUBIC_HERMITE;
                    RgnNavigationTrajectory* trajectory{};
                    check(rgn_navigation_trajectory_create_custom(
                              path, volume, &fitting, &smoothing, strategy, &trajectory)
                              == RGN_NAVIGATION_SUCCESS,
                          "C adaptive certified trajectory");
                    RgnNavigationTrajectoryInfo info{};
                    info.struct_size = sizeof(info);
                    info.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
                    check(rgn_navigation_trajectory_get_info(trajectory, &info)
                                  == RGN_NAVIGATION_SUCCESS
                              && info.sample_count <= fitting.maximum_samples,
                          "C adaptive sample quota");
                    RgnNavigationTrajectorySample sample{};
                    sample.struct_size = sizeof(sample);
                    sample.struct_version = RGN_NATIVE_STRUCT_VERSION_1;
                    check(rgn_navigation_trajectory_sample(trajectory, info.length * .5F, &sample)
                                  == RGN_NAVIGATION_SUCCESS
                              && std::abs(sample.position.y
                                          - (shift + (repaired ? 1.0625F : 1.F) * scale))
                                     < .001F * scale,
                          "C certificate preserves the selected original or repaired cubic");
                    rgn_navigation_trajectory_destroy(trajectory);
                    rgn_navigation_path_destroy(path);
                    rgn_navigation_volume_destroy(volume);
                    rgn_smoothing_strategy_destroy(strategy);
                    check(owner.references == 0 && owner.calls == 1, "C adaptive owner released");
                    ++variants;
                }
    std::cout << "c_adaptive_curve_variants=" << variants << '\n';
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
        cAdaptiveCertificates();
        std::cout
            << "Custom smoothing: common contexts, failures, retarget and C ownership passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return EXIT_FAILURE;
    }
}
