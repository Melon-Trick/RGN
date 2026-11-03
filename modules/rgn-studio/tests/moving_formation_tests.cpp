#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_moving_formation.h"
#include "rgn/navigation/foundation/navigation_domain.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/coordination/navigation_formation.h"
#include "rgn/planning/core/navigation_pathing_types.h"
using namespace rgn;
using namespace rgn_editor;
namespace {
void require(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}
Document formationDocument(const std::filesystem::path& input, bool volume, bool reverse) {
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
    return document;
}
void replay(const std::filesystem::path& input,
            const std::filesystem::path& out,
            bool volume,
            bool reverse) {
    auto document = formationDocument(input, volume, reverse);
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
std::size_t replayProgress(Runner& runner, const Document& document) {
    std::size_t steps{};
    const auto& tracks = runner.movingFormationResult.tracks;
    for (std::size_t point = 1; point + 1 < tracks.front().points.size(); ++point) {
        require(runner.step(document), "Studio progress common actor frame");
        ++steps;
        for (std::size_t member = 0; member < 2; ++member)
            require(runner.actors()[member].position == tracks[member].points[point].position,
                    "Studio observations equal the exact native formation timeline");
    }
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "Studio progress reaches its admitted terminal frame");
    for (const auto& actor : runner.actors())
        require(actor.velocity == Vec3{} && actor.acceleration == Vec3{},
                "Studio progress finishes at rest without inferred contact");
    return steps;
}
void progressCase(const std::filesystem::path& input,
                  const std::filesystem::path& output,
                  unsigned category,
                  unsigned variant) {
    const bool volume = variant != 2, reverse = variant == 1;
    auto document = formationDocument(input, volume, reverse);
    const float sign = reverse ? -1.F : 1.F;
    if (category == 0)
        document.formation.guide[0].translation.x =
            std::nextafter(document.formation.guide[0].translation.x,
                           sign * std::numeric_limits<float>::infinity());
    else if (category == 1)
        document.formation.guide[0].translation.x += sign * .5F;
    else if (category == 2)
        document.formation.guide[0].forward = document.formation.guide[0].up;
    else if (category == 3)
        document.formation.guide.clear();
    else
        document.publicationWorkspaceBytes = 1;
    const auto name = "progress-" + std::to_string(category) + "-" + std::to_string(variant);
    saveDocument(document, output / (name + "-scene.json"));
    if (category == 2) {
        bool refused{};
        try {
            static_cast<void>(loadDocument(output / (name + "-scene.json")));
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        require(refused, "Studio codec rejects malformed guide before creating a runner");
        std::cout << "studio_formation_progress category=" << category << " variant=" << variant
                  << " volume=" << volume << " decoder_refused=1 actor_frames=0 tracks=0\n";
        return;
    }
    document = loadDocument(output / (name + "-scene.json"));
    Runner runner;
    const bool built = runner.rebuild(document);
    std::size_t steps{};
    if (category < 2) {
        if (!built || runner.report().failed()
            || runner.movingFormationResult.status != PathStatus::success) {
            saveRunReport(document, runner, output / (name + "-refused.json"), true);
            std::cout << "studio_formation_progress category=" << category << " variant=" << variant
                      << " volume=" << volume << " admission_refused=1 status="
                      << static_cast<int>(runner.movingFormationResult.status)
                      << " failure=" << static_cast<int>(runner.movingFormationResult.failure)
                      << " native_steps=" << runner.movingFormationResult.steps
                      << " actor_frames=0 tracks=" << runner.movingFormationResult.tracks.size()
                      << '\n';
        }
        require(built && !runner.report().failed()
                    && runner.movingFormationResult.status == PathStatus::success
                    && runner.movingFormationResult.tracks.size() == 2,
                "Studio progress candidate and group admission");
        steps = replayProgress(runner, document);
    } else {
        require((category == 3 ? built : !built) && runner.report().failed() && runner.seconds == 0
                    && runner.movingFormationResult.status == PathStatus::invalidRequest
                    && runner.movingFormationResult.failure
                           == NavigationMovingFormationFailure::invalidInput
                    && runner.movingFormationResult.tracks.empty()
                    && runner.movingFormationResult.frames.empty(),
                "Studio refusal has no timeline or applied frame");
        std::vector<Vec3> observed;
        for (const auto& actor : runner.actors()) {
            require(actor.trail.size() <= 1, "Studio refusal appends no movement trail");
            observed.push_back(actor.position);
        }
        require(!runner.step(document) && runner.seconds == 0,
                "Studio refusal does not authorize a retry or advance time");
        for (std::size_t i = 0; i < observed.size(); ++i)
            require(runner.actors()[i].position == observed[i],
                    "Studio refused step preserves every observed body");
    }
    saveRunReport(document, runner, output / (name + "-report.json"), true);
    std::cout << "studio_formation_progress category=" << category << " variant=" << variant
              << " volume=" << volume
              << " status=" << static_cast<int>(runner.movingFormationResult.status)
              << " failure=" << static_cast<int>(runner.movingFormationResult.failure)
              << " built=" << built << " native_steps=" << runner.movingFormationResult.steps
              << " actor_frames=" << steps
              << " tracks=" << runner.movingFormationResult.tracks.size() << '\n';
}
void progressContracts(const std::filesystem::path& input, const std::filesystem::path& output) {
    std::exception_ptr firstFailure;
    for (unsigned category = 0; category < 5; ++category)
        for (unsigned variant = 0; variant < 3; ++variant)
            try {
                progressCase(input, output, category, variant);
            } catch (...) {
                if (!firstFailure)
                    firstFailure = std::current_exception();
            }
    if (firstFailure)
        std::rethrow_exception(firstFailure);
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "moving-formations fixture.json output");
        const std::filesystem::path output = argv[2];
        std::filesystem::create_directories(output);
        for (bool volume : {false, true})
            for (bool reverse : {false, true})
                replay(argv[1], output, volume, reverse);
        progressContracts(argv[1], output);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
