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

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_moving_formation.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
using namespace beyond_the_stars;
using namespace bts_editor;
namespace {
void require(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}
void replay(const std::filesystem::path& input,
            const std::filesystem::path& out,
            bool volume,
            bool reverse) {
    auto document = loadDocument(input);
    document.actors.assign(2, ActorDefinition{});
    document.ground.maximumInspectionCells = 0;
    document.voxelSize = .5F;
    const float sign = reverse ? -1.F : 1.F;
    for (std::size_t i = 0; i < 2; ++i) {
        auto& actor = document.actors[i];
        actor.start = {-4 * sign, i ? 1.2F : -1.2F, volume ? 3.F : 0.F};
        actor.goal = {4 * sign, actor.start.y, actor.start.z};
        actor.profile.radius = .2F;
        actor.profile.height = .4F;
        actor.profile.maximumSpeed = i ? 2.F : 3.F;
        if (volume) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = {navigation_domains::volume};
        }
    }
    document.formation.enabled = false;
    document.reservationsEnabled = false;
    Runner seed;
    require(seed.rebuild(document) && !seed.report().failed(), "projected initial routes");
    for (std::size_t i = 0; i < 2; ++i)
        document.actors[i].start = seed.actors()[i].position;
    const auto center = (document.actors[0].start + document.actors[1].start) * .5F;
    auto& formation = document.formation;
    formation.enabled = formation.moving = true;
    formation.settings.layout(NavigationFormationShape::line).separation(2.4F);
    formation.motion.behavior(NavigationMovingFormationMode::rigid).probe(3, .01F);
    formation.guide.resize(3);
    formation.guide[0].translation = center;
    formation.guide[1].translation = {0, 1, center.z};
    formation.guide[2].translation = {4 * sign, 0, center.z};
    document.reservationsEnabled = true;
    document.reservationRecovery.steps(30000).points(150000).hold(2).delay(false);
    const auto name = std::string(volume ? "volume" : "ground") + (reverse ? "-return" : "-out");
    saveDocument(document, out / (name + "-scene.json"));
    document = loadDocument(out / (name + "-scene.json"));
    require(document.snapshot().formation.guide.size() == 3 && document.formation.moving,
            "guide and execution survive scene/worker snapshots");
    Runner runner;
    const bool built = runner.rebuild(document);
    saveRunReport(document, runner, out / (name + "-admission.json"), true);
    if (!built || runner.report().failed())
        throw std::runtime_error("moving formation build: " + runner.message);
    const auto& timeline = runner.movingFormationResult;
    require(timeline.status == PathStatus::success && timeline.legs == 1,
            "one continuous native progression");
    std::ofstream csv(out / (name + ".csv"));
    csv << "member,time,x,y,z,speed,acceleration,jerk,separation\n" << std::setprecision(12);
    std::array<MovementState, 2> previous{runner.actors()[0].observedMovement(),
                                          runner.actors()[1].observedMovement()};
    for (std::size_t point = 1; point + 1 < timeline.tracks[0].points.size(); ++point) {
        require(runner.step(document), "common Studio physical frame");
        for (std::size_t member = 0; member < 2; ++member) {
            const auto& actor = runner.actors()[member];
            require(actor.position == timeline.tracks[member].points[point].position,
                    "every live Studio state equals native group forecast");
            require(actor.velocity.length() <= document.actors[member].profile.maximumSpeed,
                    "actual individual speed limit");
            const auto acceleration =
                (actor.velocity - previous[member].velocity) / Runner::timeStep;
            const auto jerk =
                ((acceleration - previous[member].acceleration) / Runner::timeStep).length();
            const auto limit =
                dot(actor.velocity - previous[member].velocity, previous[member].velocity) < 0
                    ? document.actors[member].profile.maximumDeceleration
                    : document.actors[member].profile.maximumAcceleration;
            require(acceleration == actor.acceleration && acceleration.length() <= limit,
                    "actual acceleration and braking limit");
            previous[member] = actor.observedMovement();
            require(jerk <= document.actors[member].profile.maximumJerk,
                    "actual individual jerk limit");
            if (std::abs(actor.position.x) < 1)
                require(actor.velocity.length() > .02F, "no stop at smooth interior guide");
            csv << member << ',' << runner.seconds << ',' << actor.position.x << ','
                << actor.position.y << ',' << actor.position.z << ',' << actor.velocity.length()
                << ',' << actor.acceleration.length() << ',' << jerk << ','
                << runner.minimumSeparation << '\n';
        }
    }
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "physical group arrival");
    saveRunReport(document, runner, out / (name + "-report.json"), true);
    auto changed = document;
    ++changed.revision;
    const auto before = runner.actors()[0].position;
    require(!runner.step(changed) && runner.actors()[0].position == before,
            "stale scene refuses all movement");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "moving-formations fixture.json output");
        std::filesystem::create_directories(argv[2]);
        for (bool volume : {false, true})
            for (bool reverse : {false, true})
                replay(argv[1], argv[2], volume, reverse);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
