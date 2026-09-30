#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include <bts_editor/scene/document.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene/scene_json.h>

#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "moving_formation_corpus_fixture.h"
using namespace bts_editor::moving_formation_test;
using namespace bts_editor;
using namespace beyond_the_stars;
namespace {
void execute(const Document& document,
             Runner& runner,
             const std::filesystem::path& output,
             const std::string& name,
             bool edited) {
    saveDocument(document, output / (name + ".json"));
    const auto& timeline = runner.movingFormationResult;
    require(timeline.tracks.size() == 2, "external group requires two executed members");
    require(timeline.frames.size() == 9, "all guide frames retained");
    const double assembly = timeline.frames.front().seconds;
    const bool assembled = assembly > timeline.tracks.front().points.front().seconds;
    require(timeline.legs == (assembled ? 2U : 1U),
            "optional initial physical assembly then one continuous guide progression");
    if (assembled) {
        for (const auto& track : timeline.tracks) {
            const auto at = std::ranges::find_if(
                track.points, [&](const auto& point) { return point.seconds == assembly; });
            require(at != track.points.end() && at - track.points.begin() >= 2,
                    "initial assembly has an explicit completed clock");
            require(at->position == (at - 1)->position && (at - 1)->position == (at - 2)->position,
                    "initial assembly completes at exact rest before continuous guide execution");
        }
    }
    require(timeline.checks > 0 && timeline.checks <= document.formation.motion.maximumChecks
                && timeline.steps <= 60000,
            "shared preparation quotas remain bounded");
    require(timeline.tracks[0].points.size() == timeline.tracks[1].points.size()
                && timeline.tracks[0].points.size() * 2 <= 250000,
            "bounded common timeline");
    require(runner.routingBudget() && runner.routingBudget()->used() <= memoryLimit,
            "retained routing memory remains bounded");
    if (edited) {
        float minimum = timeline.frames.front().measuredWidth, maximum = minimum;
        bool narrowed = false;
        for (const auto& frame : timeline.frames) {
            minimum = std::min(minimum, frame.measuredWidth);
            maximum = std::max(maximum, frame.measuredWidth);
            narrowed |= frame.narrowed;
        }
        require(maximum - minimum > .5F && narrowed,
                "edited imported terrain produces measured contraction");
        require(!timeline.frames.back().narrowed,
                "formation expands after tail clears external bottleneck");
    }
    std::ofstream csv(output / (name + ".csv"));
    csv << "member,time,x,y,z,speed,acceleration,jerk,separation,body_width,longitudinal_span\n"
        << std::setprecision(12);
    std::array<MovementState, 2> previous{runner.actors()[0].observedMovement(),
                                          runner.actors()[1].observedMovement()};
    bool actualColumn = false;
    const auto guideCenter = timeline.frames[4].frame.translation;
    for (std::size_t point = 1; point + 1 < timeline.tracks[0].points.size(); ++point) {
        const auto before = previous;
        require(runner.step(document), "external collective physical update");
        const auto offset = runner.actors()[1].position - runner.actors()[0].position;
        const float lateral = std::abs(offset.y), longitudinal = std::abs(offset.x);
        const float bodyWidth =
            lateral + document.actors[0].profile.radius + document.actors[1].profile.radius;
        if (!edited)
            require(longitudinal <= geometryTolerance
                        && std::abs(lateral - twoMemberSpacing) <= geometryTolerance,
                    "rigid line retains its actual world-space shape on the curve");
        actualColumn |= edited && lateral <= geometryTolerance
                        && longitudinal > twoMemberSpacing - geometryTolerance;
        const auto from = before[0].position - before[1].position;
        const auto displacement = (runner.actors()[0].position - before[0].position)
                                  - (runner.actors()[1].position - before[1].position);
        const double denominator = static_cast<double>(displacement.lengthSquared());
        const double fraction =
            denominator > 0
                ? std::clamp(-static_cast<double>(dot(from, displacement)) / denominator, 0., 1.)
                : 0.;
        const auto closest = from + displacement * static_cast<float>(fraction);
        require(norm(closest) >= static_cast<double>(document.actors[0].profile.radius
                                                     + document.actors[1].profile.radius),
                "external independent swept centre separation");
        for (std::size_t i = 0; i < 2; ++i) {
            const auto actual = runner.actors()[i].observedMovement();
            const auto velocity = (actual.position - previous[i].position) / Runner::timeStep;
            const auto acceleration = (velocity - previous[i].velocity) / Runner::timeStep;
            const auto jerk = (acceleration - previous[i].acceleration) / Runner::timeStep;
            require(actual.position == timeline.tracks[i].points[point].position,
                    "external common forecast/live exact");
            require(actual.velocity == velocity && actual.acceleration == acceleration,
                    "external state describes exact applied positions");
            require(norm(velocity) <= static_cast<double>(document.actors[i].profile.maximumSpeed),
                    "external individual speed");
            require(norm(acceleration) <= static_cast<double>(
                        std::min(document.actors[i].profile.maximumAcceleration,
                                 document.actors[i].profile.maximumDeceleration)),
                    "external individual acceleration");
            require(norm(jerk) <= static_cast<double>(document.actors[i].profile.maximumJerk),
                    "external observed jerk");
            if (!edited) {
                const auto a = timeline.frames.front().frame.translation;
                const auto delta = timeline.frames.back().frame.translation - a;
                const float progress = dot(actual.position - a, delta) / delta.lengthSquared();
                if (progress > .125F && progress < .875F)
                    require(norm(velocity) > .05, "no unjustified stop on free imported curve");
            }
            if (edited && std::abs(actual.position.x - guideCenter.x) < .65F)
                require(std::abs(actual.position.y - guideCenter.y)
                                + document.actors[i].profile.radius
                            <= .8F + geometryTolerance,
                        "actual member body fits the edited physical opening");
            require(timeline.tracks[i].points[point].seconds == runner.seconds,
                    "one shared applied clock");
            previous[i] = actual;
            csv << i << ',' << runner.seconds << ',' << actual.position.x << ','
                << actual.position.y << ',' << actual.position.z << ',' << norm(velocity) << ','
                << norm(acceleration) << ',' << norm(jerk) << ',' << norm(closest) << ','
                << bodyWidth << ',' << longitudinal << '\n';
        }
    }
    const auto finalOffset = runner.actors()[1].position - runner.actors()[0].position;
    require(!edited || actualColumn, "adaptive execution actually forms a column");
    require(std::abs(finalOffset.x) <= geometryTolerance
                && std::abs(std::abs(finalOffset.y) - twoMemberSpacing) <= geometryTolerance,
            "executed formation expands back to the requested line");
    require(runner.seconds < 60, "bounded simulated arrival time");
    for (const auto& actor : runner.actors())
        require(actor.arrived && actor.velocity == Vec3{} && actor.acceleration == Vec3{},
                "all members finish at physical rest");
    for (const auto& agent : runner.report().agents)
        require(agent.bodyChecks > 0 && !agent.bodyFailed,
                "independent host body audit executed successfully");
    saveRunReport(document, runner, output / (name + "-report.json"), true);
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "external group physical arrival");
}
void run(const std::filesystem::path& input, const std::filesystem::path& output) {
    std::filesystem::create_directories(output);
    auto world = loadDocument(input);
    world.ground.maximumInspectionCells = 0;
    for (bool volume : {false, true})
        for (int variant : {0, 1, 2})
            for (bool reverse : {false, true}) {
                const bool edited = variant != 0, curved = variant == 2;
                const auto name = std::string(volume ? "volume" : "ground")
                                  + (curved   ? "-curved-edited"
                                     : edited ? "-edited"
                                              : "-original")
                                  + (reverse ? "-return" : "-out");
                auto document = twoMemberDocument(world, roomCenter, volume, reverse, edited);
                Runner runner;
                const bool prepared = prepareTwoMembers(document, runner, reverse, edited, curved);
                if (!prepared)
                    saveRunReport(
                        document, runner, output / (name + "-failed-admission.json"), true);
                require(prepared, "fixed external room admits this exact formation");
                saveDocument(document, output / (name + ".json"));
                document = loadDocument(output / (name + ".json"));
                require(runner.rebuild(document) && !runner.report().failed(),
                        "persisted external case repeats full preparation");
                execute(document, runner, output, name, edited);
                std::cout << name << " arrival=" << runner.seconds
                          << " checks=" << runner.movingFormationResult.checks
                          << " legs=" << runner.movingFormationResult.legs
                          << " steps=" << runner.movingFormationResult.steps
                          << " memory=" << runner.routingBudget()->used() << '\n';
            }
    std::cout << "fixed external formation executions=12\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 3, "external-moving-formations mesh.obj output");
        run(argv[1], argv[2]);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
