#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <bts_editor/actors/body.h>
#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_moving_formation.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "moving_formation_corpus_fixture.h"
using namespace bts_editor::moving_formation_test;
using namespace bts_editor;
using namespace beyond_the_stars;
namespace {
constexpr float spacing = .5F;
std::size_t groupCount = 8;
Document configured(const Document& world, Vec3 center, bool volume, bool reverse, bool edited) {
    auto document = world;
    document.actors.assign(groupCount, ActorDefinition{});
    document.voxelSize = .3F;
    document.retainedRoutingBudgetBytes = memoryLimit;
    document.ground.agentRadius = .15F;
    document.ground.agentHeight = .3F;
    document.ground.cellSize = .1F;
    document.ground.cellHeight = .05F;
    const auto captureBounds = Aabb{center + Vec3{-10, -6, -2}, center + Vec3{10, 6, 5}};
    if (volume)
        document.importedBounds = captureBounds;
    else
        document.importedBounds.reset();
    document.formation.enabled = false;
    document.reservationsEnabled = false;
    const float sign = reverse ? -1.F : 1.F;
    if (volume)
        center.z += 1.2F;
    NavigationFormationSettings layout;
    layout.layout(NavigationFormationShape::grid).gridColumns(2).separation(spacing);
    NavigationTransform from, to;
    from.translation = center + Vec3{-2 * sign, 0, 0};
    to.translation = center + Vec3{8 * sign, 0, 0};
    from.forward = to.forward = Vec3{sign, 0, 0};
    const float bodyRadius = bodyClearanceRadius(BodyKind::capsule, .15F, .3F, !volume)
                             + document.reservationRecovery.trackingMargin;
    const auto starts = generateFormationLayout(groupCount, bodyRadius, from, layout);
    const auto goals = generateFormationLayout(groupCount, bodyRadius, to, layout);
    require(starts.status == PathStatus::success && goals.status == PathStatus::success,
            "group geometry layout");
    for (std::size_t i = 0; i < groupCount; ++i) {
        auto& actor = document.actors[i];
        actor.start = starts.slots[i].position;
        actor.goal = goals.slots[i].position;
        actor.profile.radius = .15F;
        actor.profile.height = .3F;
        actor.profile.maximumSpeed = i ? 1.5F : 2.5F;
        if (volume) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = {navigation_domains::volume};
        }
    }
    if (edited) {
        // Two real edits in the imported world bound a physical bottleneck. All original
        // Recast triangles remain present; the edit is saved with the replayable scene.
        document.addBox(center + Vec3{0, 2.3F, 1}, {1, 2.4F, 2});
        document.addBox(center + Vec3{0, -2.3F, 1}, {1, 2.4F, 2});
    }
    if (volume)
        document.importedBounds = captureBounds;
    else
        document.importedBounds.reset();
    return document;
}
bool prepare(Document& document, Runner& runner, bool reverse, bool edited) {
    Runner seed;
    if (!seed.rebuild(document) || seed.report().failed()) {
        std::cerr << "SEED edited=" << edited << " reverse=" << reverse << " " << seed.message
                  << "\n";
        return false;
    }
    for (std::size_t i = 0; i < groupCount; ++i)
        document.actors[i].start = seed.actors()[i].position;
    auto center = (document.actors[0].start + document.actors[1].start) * .5F;
    center.x += reverse ? -2.F : 2.F;
    const float sign = reverse ? -1.F : 1.F;
    auto& program = document.formation;
    program.enabled = program.moving = true;
    program.settings.layout(NavigationFormationShape::grid).gridColumns(2).separation(spacing);
    program.motion
        .behavior(edited ? NavigationMovingFormationMode::adaptive
                         : NavigationMovingFormationMode::rigid)
        .probe(3, .01F)
        .anticipation(2)
        .retiming(12, .65F)
        .checks(1000000)
        .frames(1024);
    program.guide.clear();
    for (float x : {-2.F, -1.F, 0.F, 1.F, 2.F, 3.F, 4.F, 5.F, 6.F, 7.F, 8.F}) {
        NavigationTransform frame;
        frame.translation = center + Vec3{x * sign, edited ? 0.F : .3F * (1 - x * x / 16), 0};
        frame.forward = {sign, 0, 0}; // Frame orientation is independent of travel direction.
        program.guide.push_back(frame);
    }
    document.reservationsEnabled = true;
    document.reservationRecovery.steps(60000).points(250000).hold(1).delay(false);
    ++document.revision;
    return runner.rebuild(document) && !runner.report().failed()
           && runner.movingFormationResult.status == PathStatus::success;
}
void execute(const Document& document,
             Runner& runner,
             const std::filesystem::path& output,
             const std::string& name,
             bool edited) {
    saveDocument(document, output / (name + ".json"));
    const auto& timeline = runner.movingFormationResult;
    require(timeline.tracks.size() == groupCount, "all group members forecast");
    require(timeline.legs == 1, "one continuous compatible group progression");
    for (const auto& frame : timeline.frames)
        require(frame.columns == 2 && !frame.narrowed,
                "requested two-column group fits actual passage");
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
            saveRunReport(document, runner, output / (name + "-failed-replay.json"), true);
            throw std::runtime_error("group live: " + runner.message);
        }
        double separation = 1000;
        float ymin = runner.actors().front().position.y, ymax = ymin;
        for (std::size_t a = 0; a < groupCount; ++a) {
            ymin = std::min(ymin, runner.actors()[a].position.y);
            ymax = std::max(ymax, runner.actors()[a].position.y);
            for (std::size_t b = a + 1; b < groupCount; ++b) {
                const auto from = previous[a].position - previous[b].position;
                const auto delta = (runner.actors()[a].position - previous[a].position)
                                   - (runner.actors()[b].position - previous[b].position);
                const double q = delta.lengthSquared();
                const double t =
                    q > 0 ? std::clamp(-static_cast<double>(dot(from, delta)) / q, 0., 1.) : 0.;
                separation = std::min(separation, norm(from + delta * static_cast<float>(t)));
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
            require(norm((actual.position - runner.actors()[0].position)
                         - (initial[i].position - initial[0].position))
                        < geometryTolerance,
                    "rigid group shape");
            if (edited && std::abs(actual.position.x - roomCenter.x) < .65F)
                require(std::abs(actual.position.y - roomCenter.y) + profile.radius
                            <= 1.1F + geometryTolerance,
                        "group body in true opening");
            previous[i] = actual;
            csv << i << ',' << runner.seconds << ',' << actual.position.x << ','
                << actual.position.y << ',' << actual.position.z << ',' << norm(velocity) << ','
                << norm(acceleration) << ',' << norm(jerk) << ',' << separation << ',' << width
                << '\n';
        }
    }
    require(minimumWidth > 0, "actual group width");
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
    saveRunReport(document, runner, output / (name + "-report.json"), true);
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "external group physical arrival");
}
void run(const std::filesystem::path& input, const std::filesystem::path& output) {
    std::filesystem::create_directories(output);
    auto world = loadDocument(input);
    world.ground.maximumInspectionCells = 0;
    for (bool volume : {false, true})
        for (bool edited : {true})
            for (bool reverse : {false, true}) {
                const auto name =
                    std::to_string(groupCount) + "-" + std::string(volume ? "volume" : "ground")
                    + (edited ? "-edited" : "-original") + (reverse ? "-return" : "-out");
                auto document = configured(world, roomCenter, volume, reverse, edited);
                Runner runner;
                const bool prepared = prepare(document, runner, reverse, edited);
                if (!prepared)
                    saveRunReport(
                        document, runner, output / (name + "-failed-admission.json"), true);
                require(prepared, "fixed physical large-group passage admitted");
                saveDocument(document, output / (name + ".json"));
                document = loadDocument(output / (name + ".json"));
                require(runner.rebuild(document) && !runner.report().failed(),
                        "persisted external case repeats full preparation");
                execute(document, runner, output, name, edited);
                std::cout << name << " arrival=" << runner.seconds
                          << " checks=" << runner.movingFormationResult.checks
                          << " steps=" << runner.movingFormationResult.steps
                          << " memory=" << runner.routingBudget()->used() << '\n';
            }
    std::cout << "fixed group passages executions=4\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "external-moving-formations mesh.obj output");
        for (auto count : {8U, 16U}) {
            groupCount = count;
            run(argv[1], argv[2]);
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
