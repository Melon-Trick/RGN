#include <rgn/planning/coordination/navigation_reservations.h>

#include <algorithm>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <nlohmann/json.hpp>
#include <rgn_editor/inspection_view.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"

int main(int argc, char** argv) {
    using editor_tests::require;
    using namespace rgn;
    try {
        require(argc == 3, "scene and output directory required");
        auto document = rgn_editor::loadDocument(argv[1]);
        // This contract inspects timed motion; avoid retaining an unrelated full raster dump.
        document.ground.maximumInspectionCells = 0;
        document.inspection.capacity(2048);
        document.actors.assign(2, rgn_editor::ActorDefinition{});
        document.actors[0].start = {-8, 0, 0};
        document.actors[0].goal = {8, 0, 0};
        document.actors[1].start = {0, -8, 0};
        document.actors[1].goal = {0, 8, 0};
        document.actors[1].dynamics.forward = {0, -1, 0};
        document.reservationsEnabled = true;
        document.reservationDelaySteps = 600;
        document.reservationRecovery.steps(3000).hold(2).delay();
        const std::filesystem::path output(argv[2]);
        std::filesystem::create_directories(output);
        document.reservationRecovery.orders(2);
        const auto snapshot = document.snapshot();
        require(snapshot.reservationsEnabled && snapshot.reservationDelaySteps == 600
                    && snapshot.reservationRecovery.maximumSteps == 3000
                    && snapshot.reservationRecovery.delayDeparture
                    && snapshot.reservationRecovery.maximumPriorityOrders == 2,
                "worker snapshot retains reservation configuration");
        rgn_editor::saveDocument(document, output / "crossing.json");
        document = rgn_editor::loadDocument(output / "crossing.json");
        require(document.reservationsEnabled && document.reservationRecovery.goalHoldSeconds == 2
                    && document.reservationRecovery.delayDeparture
                    && document.reservationRecovery.maximumPriorityOrders == 2,
                "reservation persistence round trip");
        {
            auto reordered = document.snapshot();
            reordered.actors[1].start = {0, 0, 0};
            reordered.reservationBrakeOnConflict = false;
            rgn_editor::Runner runner;
            require(runner.rebuild(reordered), "reordered starting bodies admitted");
            require(runner.reservationRecoverySuccesses == 1,
                    "initial group uses shared priority scheduler");
            for (std::size_t step = 0;
                 step < 3000 && runner.report().navigation() != rgn_editor::RunVerdict::succeeded;
                 ++step)
                require(runner.step(reordered), "reordered Studio execution");
            require(runner.report().navigation() == rgn_editor::RunVerdict::succeeded
                        && !runner.report().failed(),
                    "reordered Studio arrivals");
            rgn_editor::saveRunReport(reordered, runner, output / "priority-orders.json", true);
        }
        document.reservationRecovery.orders(1);
        for (bool temporal : {false, true}) {
            document.reservationRecovery.delay(temporal);
            rgn_editor::Runner fallback;
            require(fallback.rebuild(document), "automatic braking crossing build");
            for (int i = 0; i < 20; ++i)
                require(fallback.step(document), "automatic braking approach");
            fallback.requestReservationRecovery();
            require(fallback.step(document) && fallback.reservationRecoveryBraking,
                    "conflicting immediate recovery falls back to admitted braking");
            for (int i = 0; i < 180; ++i)
                require(fallback.step(document), "automatic braking retains physical occupancy");
            if (temporal) {
                require(!fallback.reservationRecoveryBraking
                            && fallback.reservationRecoverySuccesses == 2,
                        "resting group resumes automatically with new departure times");
                for (int i = 0;
                     i < 3000
                     && !std::ranges::all_of(
                         fallback.actors(), [](const auto& actor) { return actor.arrived; });
                     ++i)
                    require(fallback.step(document),
                            "temporally rescheduled crossing remains executable");
                require(std::ranges::all_of(fallback.actors(),
                                            [](const auto& actor) { return actor.arrived; })
                            && fallback.minimumSeparation >= 0 && !fallback.report().failed(),
                        "rescheduled crossing physically arrives without collision");
            } else {
                for (const auto& actor : fallback.actors())
                    require(actor.controller.isBraking() && actor.velocity == Vec3{}
                                && !actor.arrived,
                            "automatic braking must neither move unsafely nor claim arrival");
            }
            rgn_editor::saveRunReport(
                document,
                fallback,
                output / (temporal ? "temporal-resumption.json" : "automatic-braking.json"),
                true);
        }
        document.reservationRecovery.delay(false);
        for (int direction = 0; direction < 2; ++direction) {
            rgn_editor::Runner runner;
            require(runner.rebuild(document), "reserved crossing build");
            require(!runner.report().failed(), "crossing schedules admitted");
            require(rgn_editor::layerAvailable(runner, document, rgn_editor::Layer::reservations),
                    "reserved schedules are visible");
            const auto savedSchedule = runner.timeline().frames().front().actors[1].route;
            require(savedSchedule->reservations.size() == runner.actors()[1].reservedPoints.size(),
                    "timeline retains the complete allocated schedule");
            const auto& second = runner.actors()[1].reservedPoints;
            require(second.size() > 2 && second[0].position == second[1].position,
                    "conflicting crossing inserts a real stationary departure wait");
            rgn_editor::saveRunReport(
                document,
                runner,
                output / (direction == 0 ? "forward-start.json" : "reverse-start.json"),
                true);
            std::size_t steps = 0;
            for (; steps < 3000; ++steps) {
                if (std::ranges::all_of(runner.actors(),
                                        [](const auto& actor) { return actor.arrived; }))
                    break;
                if (!runner.step(document)) {
                    rgn_editor::saveRunReport(document, runner, output / "failed.json", true);
                    throw std::runtime_error("reserved frame failed: " + runner.message);
                }
            }
            require(steps < 3000 && !runner.report().failed(),
                    "both agents arrive without collision");
            for (const auto& actor : runner.actors()) {
                require(actor.velocity == Vec3{} && actor.acceleration == Vec3{},
                        "reserved arrival retains a complete physical stop");
                require(actor.reservationResult.status == ReservationStatus::success,
                        "all executed commands stay inside their timed allocation");
            }
            require(runner.minimumSeparation >= 0, "positive physical separation");
            require(savedSchedule == runner.timeline().frames().back().actors[1].route,
                    "unchanged schedule shares one bounded timeline snapshot");
            rgn_editor::saveRunReport(document,
                                      runner,
                                      output / (direction == 0 ? "forward.json" : "reverse.json"),
                                      true);
            std::cout << "direction=" << direction << " frames=" << steps
                      << " separation=" << runner.minimumSeparation << '\n';
            for (auto& actor : document.actors)
                std::swap(actor.start, actor.goal);
            ++document.revision;
        }
        // Explicit recovery while both bodies are already moving must replace the whole
        // group through the same native preview, preserving historical timeline snapshots.
        for (const bool automatic : {true, false}) {
            document.reservationAutomaticRecovery = automatic;
            document.actors[0].start = {-8, -4, 0};
            document.actors[0].goal = {8, -4, 0};
            document.actors[1].start = {-8, 4, 0};
            document.actors[1].goal = {8, 4, 0};
            ++document.revision;
            rgn_editor::Runner runner;
            require(runner.rebuild(document) && !runner.report().failed(), "recovery lanes build");
            for (int i = 0; i < 20; ++i)
                require(runner.step(document), "moving recovery group");
            const auto before = runner.actors()[0].velocity;
            require(before.length() > 0, "recovery with nonzero momentum");
            const auto historical = runner.timeline().frames().back().actors[0].route;
            runner.requestReservationRecovery();
            require(runner.step(document), "explicit group recovery at a frame boundary");
            require(runner.reservationRecoveryAttempts == 1
                        && runner.reservationRecoverySuccesses == 1,
                    "one shared group recovery");
            require(runner.actors()[0].velocity.length() > 0, "recovery preserves momentum");
            require(historical != runner.timeline().frames().back().actors[0].route,
                    "new schedules get their own timeline revision");
            rgn_editor::saveRunReport(
                document,
                runner,
                output / (automatic ? "recovered-start.json" : "manual-start.json"),
                true);
            if (automatic) {
                runner.requestReservationRecovery(true);
                require(runner.step(document) && runner.reservationRecoveryBraking,
                        "manual coordinated braking admitted");
                require(runner.actors()[0].velocity.length() > 0,
                        "Studio braking preserves initial momentum");
                rgn_editor::saveRunReport(document, runner, output / "braking-start.json", true);
                for (int i = 0; i < 180; ++i)
                    require(runner.step(document), "braking and held occupancy remain executable");
                for (const auto& actor : runner.actors())
                    require(actor.velocity == Vec3{} && actor.acceleration == Vec3{}
                                && !actor.arrived,
                            "braked Studio group waits without claiming arrival");
                require(runner.reservationRecoverySuccesses == 2,
                        "stationary hold must not restart repeated group previews");
                rgn_editor::saveRunReport(document, runner, output / "braking-held.json", true);
                runner.requestReservationRecovery();
                require(runner.step(document) && !runner.reservationRecoveryBraking,
                        "manual resume publishes new physical schedules");
            }
            for (int i = 0; i < 3000 && !runner.actors()[0].arrived; ++i)
                require(runner.step(document), "recovered Studio execution");
            require(std::ranges::all_of(runner.actors(),
                                        [](const auto& actor) { return actor.arrived; }),
                    "recovered group reaches rest");
            rgn_editor::saveRunReport(
                document,
                runner,
                output / (automatic ? "recovered.json" : "recovery-disabled.json"),
                true);
        }
        document.reservationAutomaticRecovery = true;
        document.actors[0].start = {-8, 0, 0};
        document.actors[0].goal = {8, 0, 0};
        document.actors[1].start = {0, -8, 0};
        document.actors[1].goal = {0, 8, 0};
        document.reservationDelaySteps = 0;
        ++document.revision;
        rgn_editor::Runner refused;
        require(refused.rebuild(document) && refused.report().failed(),
                "unavailable reservation stays an inspectable navigation failure");
        require(!refused.step(document) && refused.seconds == 0
                    && refused.report().agents[1].failure->code.name()
                           == "reservation_schedule_failed",
                "quota refusal publishes no physical movement");
        require(refused.actors()[1].reservation->table->info().agents == 2,
                "failed allocation preserves the stationary peer occupancy");
        rgn_editor::saveRunReport(document, refused, output / "refused.json", true);
        auto invalid = rgn_editor::documentJson(document);
        invalid["reservations"]["goal_hold_seconds"] = 0;
        std::ofstream(output / "invalid.json") << invalid.dump();
        bool rejected = false;
        try {
            static_cast<void>(rgn_editor::loadDocument(output / "invalid.json"));
        } catch (const std::exception&) {
            rejected = true;
        }
        require(rejected, "invalid persisted reservation interval rejected");
        std::cout << "Studio reservations: crossing, waits, physical stop, persistence passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
