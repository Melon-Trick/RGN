// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/coordinated_journey.h"
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Scene {
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    PreviewDefinition definition = [] {
        auto value = defaultVolumePreview();
        value.obstacles.clear();
        return value;
    }();
    PreviewScene scene{definition, {ground, volume}, {1, 1}, memory};
    JourneySettings profile = [] {
        auto value = defaultVolumeJourneySettings();
        value.smoothing.enabled = false;
        value.following.enabled = false;
        return value;
    }();
    CoordinatedJourneySettings settings{{8, 4, 2},
                                        {8, 4, 14},
                                        12,
                                        128 * 1024,
                                        {2, 2, 65536},
                                        {2, 100, 1, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
                                        {2, 2, 65536, 12},
                                        1e-6};
};

void prepare(CoordinatedJourney& journey) {
    journey.plan();
    for (unsigned i = 0; i < 1000; ++i) {
        if (journey.report().phase != JourneyPhase::planning)
            return;
        journey.step();
    }
    throw std::runtime_error("coordinated planning did not terminate");
}

void run(CoordinatedJourney& journey) {
    for (unsigned i = 0; i < 1000; ++i) {
        const auto phase = journey.report().phase;
        if (phase != JourneyPhase::ready && phase != JourneyPhase::executing
            && phase != JourneyPhase::stopping)
            return;
        journey.step();
        const auto report = journey.report();
        const auto& a = report.observations[0];
        const auto& b = report.observations[1];
        require(a.time == b.time && (a.state.position - b.state.position).length() > 1.55,
                "observed bodies stay synchronized and separated");
    }
    throw std::runtime_error("coordinated journey did not terminate");
}

void crossing() {
    Scene scene;
    for (const bool alternate : {false, true}) {
        if (alternate) {
            scene.settings.secondSpawn = {8, 4, 14};
            scene.settings.secondGoal = {8, 4, 2};
        }
        CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
        const auto initial = journey.report();
        prepare(journey);
        const auto planned = journey.report();
        require(planned.phase == JourneyPhase::ready
                    && planned.calendar.status == SearchStatus::found
                    && planned.routes[0].status == SearchStatus::found
                    && planned.routes[1].status == SearchStatus::found && journey.prepared(0)
                    && journey.prepared(1)
                    && planned.observations[0].state == initial.observations[0].state
                    && planned.observations[1].state == initial.observations[1].state
                    && !planned.observations[0].owner && !planned.observations[1].owner,
                "provider routes and schedule are proposals without effects");
        run(journey);
        const auto arrived = journey.report();
        require(arrived.phase == JourneyPhase::arrived
                    && arrived.settledSlots + 1 == arrived.calendar.pathSize
                    && (arrived.observations[0].state.position - scene.definition.goal).length()
                           < 1e-6
                    && (arrived.observations[1].state.position - scene.settings.secondGoal).length()
                           < 1e-6
                    && !arrived.observations[0].owner && !arrived.observations[1].owner,
                "every slot settles before the physical arrivals");
    }
}

void blocked() {
    Scene scene;
    scene.settings.secondSpawn = scene.definition.goal;
    scene.settings.secondGoal = scene.definition.spawn;
    CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(journey);
    const auto report = journey.report();
    require(report.phase == JourneyPhase::failed && report.calendar.status == SearchStatus::noPath
                && report.routes[0].status == SearchStatus::found
                && report.routes[1].status == SearchStatus::found && report.physicalWork == 0,
            "two valid individual routes do not imply a valid exchange");

    scene.definition.goal = scene.definition.spawn;
    scene.settings.secondSpawn = scene.definition.spawn;
    scene.settings.secondGoal = scene.definition.spawn;
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 2}, scene.memory);
    CoordinatedJourney overlapping(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(overlapping);
    require(overlapping.report().phase == JourneyPhase::failed
                && overlapping.report().physicalWork == 0,
            "overlapping bodies cannot report arrival on a zero-slot route");
}

void interruption() {
    Scene scene;
    CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(journey);
    journey.step();
    journey.step();
    const auto moving = journey.report();
    require(moving.phase == JourneyPhase::executing && moving.observations[0].owner
                && moving.observations[1].owner,
            "first slot physically starts with a motion and hold");
    journey.interrupt();
    run(journey);
    const auto stopped = journey.report();
    require(
        stopped.phase == JourneyPhase::stopped && stopped.settledSlots == 1
            && !stopped.observations[0].owner && !stopped.observations[1].owner
            && stopped.observations[0].state.velocity == Vec3{}
            && stopped.observations[1].state.velocity == Vec3{}
            && stopped.observations[0].time > moving.observations[0].time,
        "interruption settles at the observed common boundary and leaves later slots unapplied");
}

void resourcesAndRevision() {
    Scene scene;
    scene.definition.obstacles.push_back(*Aabb::fromCorners({10, 10, 10}, {11, 11, 11}));
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 1}, scene.memory);
    scene.settings.transactionBytes = 0;
    CoordinatedJourney shortScratch(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(shortScratch);
    shortScratch.step();
    const auto refused = shortScratch.report();
    require(refused.phase == JourneyPhase::failed
                && refused.execution.movement == MovementStatus::memoryLimit
                && !refused.observations[0].owner && !refused.observations[1].owner,
            "zero scratch refuses the group before either departure");
    scene.settings.transactionBytes = 128 * 1024;
    CoordinatedJourney stale(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(stale);
    require(stale.report().phase == JourneyPhase::ready, "a schedule awaits publication");
    scene.definition.obstacles.clear();
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 2}, scene.memory);
    stale.step();
    const auto expired = stale.report();
    require(expired.phase == JourneyPhase::failed
                && expired.execution.movement == MovementStatus::stale && expired.physicalWork == 0
                && !expired.observations[0].owner && !expired.observations[1].owner,
            "a scene revision invalidates a copied schedule before effects");
}

void planningSlices() {
    Scene scene;
    scene.profile.searchExpansionsPerTick = 1;
    CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
    const auto start = journey.report();
    const auto expansions = [](const CoordinatedJourneyReport& value) {
        return value.routes[0].statistics.expansions + value.routes[1].statistics.expansions
               + value.calendar.statistics.expansions;
    };
    journey.plan();
    require(journey.report().phase == JourneyPhase::planning && expansions(journey.report()) == 0,
            "starting a request leaves search and physics for subsequent frames");
    bool calendarAdvanced = false;
    for (unsigned i = 0; i < 1000 && journey.report().phase == JourneyPhase::planning; ++i) {
        const auto before = journey.report();
        journey.step();
        const auto after = journey.report();
        require(expansions(after) >= expansions(before)
                    && expansions(after) - expansions(before) <= 1
                    && after.planningWork >= before.planningWork && after.physicalWork == 0,
                "one step consumes at most one expansion from the same attempt");
        for (std::size_t member = 0; member < start.observations.size(); ++member)
            require(after.observations[member].state == start.observations[member].state
                        && after.observations[member].version == start.observations[member].version
                        && !after.observations[member].owner,
                    "planning cannot apply a host effect");
        if (after.calendar.status == SearchStatus::inProgress
            && after.calendar.statistics.expansions)
            calendarAdvanced = true;
    }
    require(journey.report().phase == JourneyPhase::ready && calendarAdvanced,
            "the window can observe calendar progress before a complete proposal");

    CoordinatedJourney cancelled(scene.scene, scene.profile, scene.settings, scene.memory);
    cancelled.plan();
    for (unsigned i = 0; i < 1000 && cancelled.report().phase == JourneyPhase::planning
                         && cancelled.report().calendar.statistics.expansions == 0;
         ++i)
        cancelled.step();
    const auto before = cancelled.report();
    require(before.phase == JourneyPhase::planning && before.calendar.statistics.expansions == 1,
            "a live calendar exists before cancellation");
    cancelled.interrupt();
    cancelled.step();
    const auto after = cancelled.report();
    require(after.phase == JourneyPhase::stopped && after.calendar.status == SearchStatus::cancelled
                && after.planningWork == before.planningWork && after.physicalWork == 0,
            "cancelling a live query applies no effects and spends no additional work");

    CoordinatedJourney cancelledRoute(scene.scene, scene.profile, scene.settings, scene.memory);
    cancelledRoute.plan();
    cancelledRoute.step();
    cancelledRoute.interrupt();
    require(cancelledRoute.report().phase == JourneyPhase::stopped
                && cancelledRoute.report().routes[0].status == SearchStatus::cancelled,
            "cancelling a route reports the terminal status of the active search");

    CoordinatedJourney stale(scene.scene, scene.profile, scene.settings, scene.memory);
    stale.plan();
    stale.step();
    require(stale.report().routes[0].status == SearchStatus::inProgress
                && stale.report().phase == JourneyPhase::planning,
            "first route is retained between steps");
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 2}, scene.memory);
    stale.step();
    require(stale.report().phase == JourneyPhase::failed
                && stale.report().execution.movement == MovementStatus::stale
                && stale.report().routes[0].status == SearchStatus::stale
                && stale.report().physicalWork == 0,
            "revision fences a live provider query before the next search slice");
}
}

int main(int argc, char** argv) {
    try {
        const std::string_view mode = argc == 2 ? argv[1] : "";
        if (mode == "crossing")
            crossing();
        else if (mode == "blocked")
            blocked();
        else if (mode == "interruption")
            interruption();
        else if (mode == "resources")
            resourcesAndRevision();
        else if (mode == "planning")
            planningSlices();
        else
            return 2;
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "coordinated Studio: %s\n", error.what());
        return 1;
    }
}
