#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <bts_editor/actors/body.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>

#include "bts_editor/scene/document.h"
#include "moving_formation_corpus_fixture.h"
using namespace bts_editor::moving_formation_test;
using namespace bts_editor;
using namespace beyond_the_stars;
namespace {
constexpr float spacing = .5F;
struct Case {
    std::size_t count;
    bool volume, reverse;
    float voxel;
};
Document configured(const Document& world, Case config) {
    auto document = twoMemberDocument(world, roomCenter, config.volume, config.reverse, true);
    document.voxelSize = config.voxel;
    if (config.volume)
        document.importedBounds = Aabb{roomCenter + Vec3{-10, -6, -2}, roomCenter + Vec3{10, 6, 5}};
    auto actor = document.actors.back();
    document.actors.assign(config.count, actor);
    auto center = roomCenter;
    if (config.volume)
        center.z += 1.2F;
    const float sign = config.reverse ? -1.F : 1.F;
    NavigationTransform from, to;
    from.translation = center + Vec3{-4 * sign, 0, 0};
    to.translation = center + Vec3{4 * sign, 0, 0};
    NavigationFormationSettings layout;
    layout.layout(NavigationFormationShape::grid).gridColumns(4).separation(spacing);
    const float radius = bodyClearanceRadius(BodyKind::capsule, .15F, .3F, !config.volume)
                         + document.reservationRecovery.trackingMargin;
    const auto starts = generateFormationLayout(config.count, radius, from, layout),
               goals = generateFormationLayout(config.count, radius, to, layout);
    require(starts.status == PathStatus::success && goals.status == PathStatus::success,
            "fixed requested grid geometry");
    for (std::size_t i = 0; i < config.count; ++i) {
        document.actors[i].start = starts.slots[i].position;
        document.actors[i].goal = goals.slots[i].position;
        document.actors[i].profile.maximumSpeed = i ? 1.5F : 2.5F;
    }
    return document;
}
bool prepare(Document& document, Runner& runner, Case config) {
    Runner seed;
    if (!seed.rebuild(document) || seed.report().failed()) {
        runner = std::move(seed);
        return false;
    }
    for (std::size_t i = 0; i < config.count; ++i)
        document.actors[i].start = seed.actors()[i].position;
    auto center = (document.actors[0].start + document.actors[3].start) * .5F;
    center.x += config.reverse ? -4.F : 4.F;
    auto& program = document.formation;
    program.enabled = program.moving = true;
    program.settings.layout(NavigationFormationShape::grid).gridColumns(4).separation(spacing);
    program.motion.behavior(NavigationMovingFormationMode::adaptive)
        .probe(3, .01F)
        .anticipation(2)
        .retiming(12, .65F)
        .checks(1000000)
        .frames(1024);
    program.guide.clear();
    for (int i = -4; i <= 4; ++i) {
        NavigationTransform frame;
        frame.translation =
            center + Vec3{static_cast<float>(i) * (config.reverse ? -1.F : 1.F), 0, 0};
        frame.forward = {1, 0, 0};
        program.guide.push_back(frame);
    }
    document.reservationsEnabled = true;
    document.reservationRecovery.steps(60000).points(250000).hold(1).delay(false);
    ++document.revision;
    return runner.rebuild(document) && !runner.report().failed()
           && runner.movingFormationResult.status == PathStatus::success;
}
double pairClearance(Vec3 a, Vec3 b, Vec3 nextA, Vec3 nextB) {
    std::array<double, 3> relative{
        double(a.x) - double(b.x), double(a.y) - double(b.y), double(a.z) - double(b.z)};
    const std::array<double, 3> delta{double(nextA.x) - double(a.x) - double(nextB.x) + double(b.x),
                                      double(nextA.y) - double(a.y) - double(nextB.y) + double(b.y),
                                      double(nextA.z) - double(a.z) - double(nextB.z)
                                          + double(b.z)};
    double squared{}, projection{};
    for (std::size_t axis = 0; axis < 3; ++axis) {
        squared += delta[axis] * delta[axis];
        projection += relative[axis] * delta[axis];
    }
    const double t = squared > 0 ? std::clamp(-projection / squared, 0., 1.) : 0.;
    for (std::size_t axis = 0; axis < 3; ++axis)
        relative[axis] += t * delta[axis];
    return std::hypot(relative[0], relative[1], relative[2]);
}
void execute(const Document& document,
             Runner& runner,
             const std::filesystem::path& output,
             const std::string& name,
             std::size_t groupCount) {
    saveDocument(document, output / (name + ".json"));
    const auto& timeline = runner.movingFormationResult;
    require(timeline.tracks.size() == groupCount, "all group members forecast");
    std::cout << "prepared " << name << " status=" << static_cast<int>(timeline.status)
              << " checks=" << timeline.checks << " steps=" << timeline.steps
              << " legs=" << timeline.legs << '\n';
    std::vector<MovementState> previous;
    for (const auto& actor : runner.actors())
        previous.push_back(actor.observedMovement());
    const auto initial = previous;
    std::ofstream csv(output / (name + ".csv"));
    csv << "member,time,x,y,z,speed,acceleration,jerk,separation,body_width\n"
        << std::setprecision(12);
    float minimumWidth = 1000;
    for (std::size_t point = 1; point + 1 < timeline.tracks[0].points.size(); ++point) {
        if (!runner.step(document)) {
            saveRunReport(document, runner, output / (name + "-failed-replay.json"), false);
            throw std::runtime_error("group live: " + runner.message);
        }
        double separation = 1000;
        float ymin = runner.actors().front().position.y, ymax = ymin;
        for (std::size_t a = 0; a < groupCount; ++a) {
            ymin = std::min(ymin, runner.actors()[a].position.y);
            ymax = std::max(ymax, runner.actors()[a].position.y);
            for (std::size_t b = a + 1; b < groupCount; ++b) {
                const auto fromA = previous[a].position + timeline.tracks[a].reservationOffset;
                const auto fromB = previous[b].position + timeline.tracks[b].reservationOffset;
                const auto toA = runner.actors()[a].position + timeline.tracks[a].reservationOffset;
                const auto toB = runner.actors()[b].position + timeline.tracks[b].reservationOffset;
                const double minimum = pairClearance(fromA, fromB, toA, toB);
                require(minimum
                            > double(timeline.tracks[a].radius) + double(timeline.tracks[b].radius),
                        "independent continuous occupancy separation");
                separation = std::min(separation, minimum);
            }
        }
        require(separation >= .3F, "all pair swept body separation");
        const float width = ymax - ymin + .3F;
        minimumWidth = std::min(minimumWidth, width);
        for (std::size_t i = 0; i < groupCount; ++i) {
            const auto actual = runner.actors()[i].observedMovement();
            const auto velocity = (actual.position - previous[i].position) / Runner::timeStep;
            const auto acceleration = (velocity - previous[i].velocity) / Runner::timeStep;
            const auto jerk = (acceleration - previous[i].acceleration) / Runner::timeStep;
            require(actual.position == timeline.tracks[i].points[point].position
                        && runner.seconds == timeline.tracks[i].points[point].seconds,
                    "group live forecast and clock exact");
            require(actual.velocity == velocity && actual.acceleration == acceleration,
                    "group state exact");
            const auto& profile = document.actors[i].profile;
            require(norm(velocity) <= profile.maximumSpeed
                        && norm(acceleration)
                               <= std::min(profile.maximumAcceleration, profile.maximumDeceleration)
                        && norm(jerk) <= profile.maximumJerk,
                    "group physical limits");

            if (std::abs(actual.position.x - roomCenter.x) < .65F)
                require(std::abs(actual.position.y - roomCenter.y) + profile.radius
                            <= .8F + geometryTolerance,
                        "group body in true opening");
            previous[i] = actual;
            csv << i << ',' << runner.seconds << ',' << actual.position.x << ','
                << actual.position.y << ',' << actual.position.z << ',' << norm(velocity) << ','
                << norm(acceleration) << ',' << norm(jerk) << ',' << separation << ',' << width
                << '\n';
        }
    }
    require(minimumWidth < 1.4F, "actual group contraction");
    require(timeline.checks <= 1000000 && timeline.steps <= 60000
                && runner.routingBudget()->used() <= memoryLimit,
            "group common budgets");
    for (std::size_t i = 0; i < groupCount; ++i) {
        const auto& actor = runner.actors()[i];
        require(actor.arrived && actor.velocity == Vec3{} && actor.acceleration == Vec3{},
                "group rest arrival");
        require(norm((actor.position - runner.actors()[0].position)
                     - (initial[i].position - initial[0].position))
                    < geometryTolerance,
                "final grid restored");
        require(runner.report().agents[i].bodyChecks > 0 && !runner.report().agents[i].bodyFailed,
                "group real body audit");
    }
    saveRunReport(document, runner, output / (name + "-report.json"), false);
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "external group physical arrival");
}

void replay(const Document& world, const std::filesystem::path& output, Case config) {
    const auto name = std::to_string(config.count) + "-" + (config.volume ? "volume" : "ground")
                      + "-edited-" + (config.reverse ? "return" : "out");
    auto document = configured(world, config);
    Runner runner;
    const bool prepared = prepare(document, runner, config);
    if (!prepared)
        saveRunReport(document, runner, output / (name + "-failed-admission.json"), false);
    if (!prepared)
        std::cerr << name << " status=" << static_cast<int>(runner.movingFormationResult.status)
                  << " frame=" << runner.movingFormationResult.failedFrame
                  << " agent=" << runner.movingFormationResult.failedAgent
                  << " checks=" << runner.movingFormationResult.checks << '\n';
    require(prepared, "fixed morph preparation succeeds");
    saveDocument(document, output / (name + ".json"));
    document = loadDocument(output / (name + ".json"));
    require(runner.rebuild(document) && !runner.report().failed(),
            "persisted morph repeats physical preparation");
    execute(document, runner, output, name, config.count);
    const auto& result = runner.movingFormationResult;
    require(result.frames.back().columns == 4 && !result.frames.back().narrowed,
            "requested final grid physically restored");
    if (config.volume && config.count == 16 && !config.reverse)
        require(result.restoration.attempted && result.restoration.status == PathStatus::success,
                "long tail uses explicit successful terminal assembly");
    std::cout << name << " arrival=" << runner.seconds << " checks=" << result.checks
              << " steps=" << result.steps << " memory=" << runner.routingBudget()->used() << '\n';
}
void coarseRefusal(const Document& world, const std::filesystem::path& output) {
    const Case config{16, true, false, .3F};
    auto document = configured(world, config);
    Runner runner;
    const bool prepared = prepare(document, runner, config);
    saveDocument(document, output / "16-volume-coarse-refused.json");
    saveRunReport(document, runner, output / "16-volume-coarse-refused-report.json", false);
    require(!prepared && runner.movingFormationResult.status == PathStatus::noPath
                && runner.movingFormationResult.failure == NavigationMovingFormationFailure::terrain
                && runner.movingFormationResult.tracks.empty(),
            "coarse Volume capture retains explicit terrain refusal without partial program");
}
} // namespace
int main(int argc, char** argv) {
    try {
        const auto mode = argc == 4 ? std::string_view(argv[3]) : std::string_view{};
        require(argc == 3 || (argc == 4 && (mode == "--large" || mode == "--ground-large")),
                "moving deformation corpus mesh.obj output [--large|--ground-large]");
        const std::filesystem::path output = argv[2];
        std::filesystem::create_directories(output);
        auto world = loadDocument(argv[1]);
        world.ground.maximumInspectionCells = 0;
        const std::array counts = argc == 4 ? std::array{24U, 32U} : std::array{8U, 16U};
        std::size_t failures{};
        for (auto count : counts)
            for (bool volume : {false, true})
                for (bool reverse : {false, true}) {
                    if (mode == "--ground-large" && (count != 24 || volume))
                        continue;
                    try {
                        replay(world, output, {count, volume, reverse, volume ? .15F : .3F});
                    } catch (const std::exception& error) {
                        ++failures;
                        std::cerr << error.what() << '\n';
                    }
                }
        coarseRefusal(world, output);
        require(failures == 0, "every external deformation must pass");
        std::cout << "All selected external morphs and coarse refusal passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
