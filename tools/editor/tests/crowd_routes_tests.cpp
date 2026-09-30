#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_incremental_routes.h"

using namespace beyond_the_stars;
using namespace bts_editor;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void replay(const std::filesystem::path& output,
            std::size_t count,
            bool volume,
            IncrementalAlgorithm algorithm) {
    Document document(InitialScene::empty);
    document.avoidanceMotion.strategy(AvoidanceMotionAlgorithm::reciprocalBraking);
    document.procedural.terrain.resolution = 65;
    document.generate();
    document.ground.maximumInspectionCells = 0;
    document.importedBounds = Aabb{{-32, -32, -1}, {32, 32, 12}};
    if (volume)
        document.voxelSize = 2;
    document.retainedRoutingBudgetBytes = std::size_t{128} * 1024 * 1024;
    document.actors.assign(count, ActorDefinition{});
    const float radius = count > 32 ? 10.F : 6.F;
    for (std::size_t i = 0; i < count; ++i) {
        auto& actor = document.actors[i];
        const float angle =
            2 * std::numbers::pi_v<float> * static_cast<float>(i) / static_cast<float>(count);
        const float altitude = volume ? 5.F : 0.F;
        actor.start = {20 * std::cos(angle), 20 * std::sin(angle), altitude};
        actor.goal = {0, 0, altitude};
        actor.profile.radius = .3F;
        actor.profile.height = .6F;
        actor.controller.arrivalRadius(radius);
        actor.query.search.algorithm = SearchAlgorithm::aStar;
        actor.navigationDomain = volume ? navigation_domains::volume : navigation_domains::ground;
        actor.profile.domains = {actor.navigationDomain};
        actor.incremental.fineGraph().strategy(algorithm);
        actor.incrementalFlow = true;
    }
    const auto name = std::to_string(count) + '-' + (volume ? "volume-" : "ground-")
                      + std::to_string(static_cast<unsigned>(algorithm));
    const auto scene = output / (name + "-scene.json");
    saveDocument(document, scene);
    document = loadDocument(scene);
    require(document.actors.front().controller.arrivalTolerance == radius,
            "arrival region persistence");
    Runner runner;
    require(runner.rebuild(document), "crowd rebuild");
    for (const auto& actor : runner.actors())
        require(actor.retainedRouting == runner.actors().front().retainedRouting,
                "crowd must share the destination field");
    std::ofstream trace(output / (name + "-physical.csv"));
    trace << "seconds,agent,x,y,z,speed,acceleration,jerk,parked\n" << std::setprecision(12);
    double maximumSpeed{}, maximumAcceleration{}, maximumJerk{}, minimumCentre = 1.e9;
    const auto norm = [](Vec3 value) {
        return std::hypot(static_cast<double>(value.x),
                          static_cast<double>(value.y),
                          static_cast<double>(value.z));
    };
    std::vector<MovementState> before(count);
    for (int frame = 0; frame < 5400 && runner.report().navigation() == RunVerdict::running;
         ++frame) {
        for (std::size_t i = 0; i < count; ++i)
            before[i] = runner.actors()[i].observedMovement();
        if (!runner.step(document))
            break;
        for (std::size_t i = 0; i < count; ++i) {
            const auto& actor = runner.actors()[i];
            const auto& profile = actor.controller.agent();
            const auto actual = actor.velocity;
            const auto acceleration = (actual - before[i].velocity) / Runner::timeStep;
            const auto jerk = (acceleration - before[i].acceleration) / Runner::timeStep;
            maximumSpeed = std::max(maximumSpeed, norm(actual));
            maximumAcceleration = std::max(maximumAcceleration, norm(acceleration));
            maximumJerk = std::max(maximumJerk, norm(jerk));
            trace << runner.seconds << ',' << i << ',' << actor.position.x << ','
                  << actor.position.y << ',' << actor.position.z << ',' << norm(actual) << ','
                  << norm(acceleration) << ',' << norm(jerk) << ',' << actor.parked << '\n';
            require(actor.acceleration == acceleration
                        && permitsKinematicPosition(
                            before[i].position, actual, Runner::timeStep, actor.position),
                    "physical observation and bounded published world-coordinate integration");
            require(norm(actual) <= static_cast<double>(profile.maximumSpeed)
                        && norm(acceleration) <= static_cast<double>(
                               std::min(profile.maximumAcceleration, profile.maximumDeceleration))
                        && norm(jerk) <= static_cast<double>(profile.maximumJerk),
                    "each executed crowd tick respects individual physical bounds");
            for (std::size_t other = 0; other < i; ++other) {
                const auto from = before[i].position - before[other].position;
                const auto displacement =
                    (actor.position - before[i].position)
                    - (runner.actors()[other].position - before[other].position);
                const auto phase =
                    displacement.lengthSquared() > 0
                        ? std::clamp(
                              -dot(from, displacement) / displacement.lengthSquared(), 0.F, 1.F)
                        : 0.F;
                const auto separation = norm(from + displacement * phase);
                minimumCentre = std::min(minimumCentre, separation);
                const auto radii = static_cast<double>(document.actors[i].profile.radius
                                                       + document.actors[other].profile.radius);
                if (separation < radii)
                    std::cerr << name << " frame=" << frame << " pair=" << i << ',' << other
                              << " separation=" << separation << " radii=" << radii << '\n';
                require(separation >= radii, "swept crowd bodies never penetrate");
            }
        }
    }
    runner.finishReport();
    saveRunReport(document, runner, output / (name + "-report.json"), true);
    require(!runner.report().failed() && runner.report().navigation() == RunVerdict::succeeded,
            "every physical actor must arrive without collision or oscillation");
    for (const auto& actor : runner.actors()) {
        require(actor.parked && actor.arrived, "arrival means a parked physical actor");
        require(actor.velocity == Vec3{} && actor.acceleration == Vec3{},
                "arrival preserves actual rest without a parking impulse");
        require(distance(actor.position, document.actors.front().goal) <= radius,
                "all arrivals remain inside the requested final region");
    }
    std::cout << name << " arrived=" << count << " seconds=" << runner.seconds
              << " separation=" << runner.minimumSeparation << " centre=" << minimumCentre
              << " maxSpeed=" << maximumSpeed << " maxAcceleration=" << maximumAcceleration
              << " maxJerk=" << maximumJerk << '\n';
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "expected output directory");
        std::filesystem::create_directories(argv[1]);
        for (const auto algorithm :
             {IncrementalAlgorithm::reverseLpa, IncrementalAlgorithm::dStarLite})
            for (const bool volume : {false, true})
                for (const std::size_t count : {32U, 64U})
                    replay(argv[1], count, volume, algorithm);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
