// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/coordinated_journey.h"
#include "navigation/coordinated_control.h"
#include <rgn/support/quota_resource.h>
#include <cmath>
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

void prepare(CoordinatedJourney& journey, bool reverse = false) {
    require(journey.plan(reverse), "an explicit plan request starts at a released boundary");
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

struct GroundScene {
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    PreviewDefinition definition = defaultCoordinatedGroundPreview();
    CoordinatedJourneySettings options = defaultGroundCoordinationSettings();
    JourneySettings profile = defaultCoordinatedGroundJourneySettings();
    PreviewScene scene{definition, {ground, volume}, {1, 1}, *std::pmr::new_delete_resource()};
    QuotaResource memory{8 * 1024 * 1024, *std::pmr::new_delete_resource()};
};

void groundCrossing(bool interrupt) {
    GroundScene fixture;
    CoordinatedJourney journey(fixture.scene, fixture.profile, fixture.options, fixture.memory);
    const auto initial = journey.observations();
    prepare(journey);
    auto report = journey.report();
    if (report.phase != JourneyPhase::ready)
        std::fprintf(
            stderr,
            "Ground plan phase=%u routes=%u/%u calendar=%u movement=%u refusal=%u work=%llu\n",
            static_cast<unsigned>(report.phase),
            static_cast<unsigned>(report.routes[0].status),
            static_cast<unsigned>(report.routes[1].status),
            static_cast<unsigned>(report.calendar.status),
            static_cast<unsigned>(report.execution.movement),
            static_cast<unsigned>(report.execution.refusal),
            static_cast<unsigned long long>(report.planningWork));
    require(report.phase == JourneyPhase::ready && report.calendar.status == SearchStatus::found
                && report.routes[0].status == SearchStatus::found
                && report.routes[1].status == SearchStatus::found && report.physicalWork == 0,
            "Ground routes and calendar prepare without issuing commands");
    for (std::size_t i = 0; i < initial.size(); ++i)
        require(initial[i].state.support == MovementSupport{1} && !initial[i].owner
                    && report.observations[i].state == initial[i].state,
                "planning preserves both initial supported states");

    bool sawHold = false;
    bool sawPendingStop = false;
    const auto& envelope = fixture.definition.body.envelope();
    const auto extent = envelope.maximum() - envelope.minimum();
    for (unsigned step = 0; step < 1000; ++step) {
        const auto before = report.observations;
        journey.step();
        report = journey.report();
        const auto& a = report.observations[0];
        const auto& b = report.observations[1];
        const auto delta = a.state.position - b.state.position;
        require(a.time == b.time && (std::abs(delta.x) > extent.x || std::abs(delta.z) > extent.z),
                "the observed body boxes stay synchronized and separated");
        for (std::size_t i = 0; i < before.size(); ++i) {
            const auto& body = report.observations[i];
            require(body.state.support == MovementSupport{1}
                        && body.state.position.y == fixture.definition.origin.y
                        && body.state.velocity.y == 0 && report.receipts[i],
                    "each observed command has a receipt and preserves the platform");
            const auto status = report.receipts[i]->status;
            if (report.phase == JourneyPhase::stopping
                && status == ExecutionReceiptStatus::unknown) {
                require(body.owner.has_value(), "an unsettled stop retains the authority");
                sawPendingStop = true;
            } else {
                require(status == ExecutionReceiptStatus::applied,
                        "each settled command has an applied receipt");
            }
        }
        if (report.movingMember && a.time > before[0].time) {
            const auto moving = *report.movingMember;
            const auto holding = 1 - moving;
            require(report.observations[holding].state == before[holding].state,
                    "the waiting body holds its supported pose");
            if (report.observations[moving].state.velocity != Vec3{}) {
                sawHold = true;
                require(a.owner && b.owner, "both active commands own their respective bodies");
                if (interrupt && report.phase == JourneyPhase::executing)
                    journey.interrupt();
            }
        }
        if (report.phase == JourneyPhase::arrived || report.phase == JourneyPhase::stopped
            || report.phase == JourneyPhase::failed)
            break;
    }
    require(sawHold && journey.released()
                && report.phase == (interrupt ? JourneyPhase::stopped : JourneyPhase::arrived),
            "the supported motion and hold settle and release both authorities");
    for (const auto& body : report.observations)
        require(!body.owner && body.state.velocity == Vec3{}, "both released bodies are at rest");
    if (interrupt)
        require(sawPendingStop && report.settledSlots == 1
                    && report.settledSlots + 1 < report.calendar.pathSize,
                "interruption stays pending until the current slot settles");
    else
        require(report.settledSlots + 1 == report.calendar.pathSize
                    && (report.observations[0].state.position - fixture.definition.origin
                        - fixture.definition.goal)
                               .length()
                           < fixture.profile.execution.positionTolerance
                    && (report.observations[1].state.position - fixture.definition.origin
                        - fixture.options.secondGoal)
                               .length()
                           < fixture.profile.execution.positionTolerance,
                "both physical arrivals are observed in the translated Ground scene");
    std::printf("Ground slots=%zu time=%.3f planning=%llu physical=%llu peak=%zu\n",
                report.settledSlots,
                report.observations[0].time,
                static_cast<unsigned long long>(report.planningWork),
                static_cast<unsigned long long>(report.physicalWork),
                fixture.memory.peak());
}

void groundRefusals() {
    GroundScene fixture;
    for (const bool noSupport : {false, true}) {
        auto options = fixture.options;
        if (noSupport)
            options.secondGoal.y += 1;
        else
            options.secondGoal = fixture.definition.goal;
        CoordinatedJourney journey(fixture.scene, fixture.profile, options, fixture.memory);
        const auto initial = journey.observations();
        prepare(journey);
        const auto report = journey.report();
        require(report.phase == JourneyPhase::failed && report.physicalWork == 0
                    && journey.released(),
                "a failed Ground admission has no effect");
        for (std::size_t i = 0; i < initial.size(); ++i)
            require(report.observations[i].version == initial[i].version
                        && report.observations[i].state == initial[i].state && !report.receipts[i],
                    "refusal leaves both bodies and their receipts untouched");
        if (noSupport)
            require(report.execution.refusal == MovementRefusal::support,
                    "an unsupported goal retains its physical refusal");
        else
            require(report.routes[0].status == SearchStatus::found
                        && report.routes[1].status == SearchStatus::found
                        && report.calendar.status == SearchStatus::noPath,
                    "two individually valid routes cannot share an occupied endpoint");
    }
}

void groundEdits() {
    GroundScene fixture;
    const SceneBuilders builders{fixture.ground, fixture.volume};
    CoordinatedControl control(
        fixture.scene, builders, fixture.profile, fixture.options, fixture.memory);
    const auto initial = control.view();
    require(initial.observation.state.position
                    == fixture.definition.spawn + fixture.definition.origin
                && initial.companion->state.position
                       == fixture.options.secondSpawn + fixture.definition.origin,
            "the view projects both Ground bodies into the world exactly once");
    auto unsupported = fixture.definition;
    unsupported.platforms.front() = *Aabb::fromCorners({0, -1, 0}, {9, -.5, 6});
    require(control.requestEdit(unsupported, control.settings()), "stage a Ground edit");
    control.frame(0);
    require(control.editReport().phase == EditPhase::refused
                && control.editReport().issue == EditIssue::bodyState
                && fixture.scene.revision() == SourceRevision{1, 1},
            "loss of the second body's support refuses publication");
    require(control.requestEdit(fixture.definition, control.settings()), "stage a supported edit");
    control.frame(0);
    const auto published = control.view();
    require(control.editReport().phase == EditPhase::published
                && fixture.scene.revision() == SourceRevision{1, 2}
                && published.observation.state == initial.observation.state
                && published.companion->state == initial.companion->state
                && published.observation.time == initial.observation.time
                && published.companion->time == initial.companion->time,
            "publication retains the physical poses, supports and common clock");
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
        if (!alternate) {
            prepare(journey, true);
            require(journey.report().phase == JourneyPhase::ready
                        && journey.report().observations[0].time == arrived.observations[0].time
                        && journey.prepared(0)->request().initial == arrived.observations[0].state,
                    "reverse plan starts from the actual arrival at the current clock");
            run(journey);
            const auto returned = journey.report();
            require(
                returned.phase == JourneyPhase::arrived
                    && returned.observations[0].time > arrived.observations[0].time
                    && (returned.observations[0].state.position - scene.definition.spawn).length()
                           < 1e-6
                    && (returned.observations[1].state.position - scene.settings.secondSpawn)
                               .length()
                           < 1e-6,
                "a round trip settles without resetting either body or clock");
        }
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
                && moving.observations[1].owner && moving.movingMember && moving.receipts[0]
                && moving.receipts[1]
                && moving.receipts[0]->status == ExecutionReceiptStatus::applied
                && moving.receipts[1]->status == ExecutionReceiptStatus::applied,
            "first slot physically starts with a motion and hold");
    const SceneBuilders builders{scene.ground, scene.volume};
    PreviewScene safeEdit(scene.definition, builders, {1, 2}, scene.memory);
    require(!journey.plan()
                && journey.replaceScene(std::move(safeEdit), scene.profile) == EditIssue::bodyState
                && scene.scene.revision() == SourceRevision{1, 1},
            "a live group cannot be replaced by another plan or scene");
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

    auto obstructed = scene.definition;
    const auto position = stopped.observations[1].state.position;
    const Vec3 half{.25, .25, .25};
    obstructed.obstacles.push_back(*Aabb::fromCorners(position - half, position + half));
    PreviewScene unsafeEdit(std::move(obstructed), builders, {1, 2}, scene.memory);
    require(journey.replaceScene(std::move(unsafeEdit), scene.profile) == EditIssue::collision
                && scene.scene.revision() == SourceRevision{1, 1}
                && journey.report().settledSlots == stopped.settledSlots,
            "a collision with the second observed body refuses the whole edit");
    auto noWork = scene.profile;
    noWork.physicalWork = 0;
    require(journey.replaceScene(std::move(safeEdit), noWork) == EditIssue::workLimit
                && scene.scene.revision() == SourceRevision{1, 1},
            "the edit cannot publish with an exhausted admission grant");
    require(journey.replaceScene(std::move(safeEdit), scene.profile) == EditIssue::none,
            "the safe scene publishes once the group is released");
    const auto edited = journey.report();
    require(edited.phase == JourneyPhase::idle && !journey.prepared(0) && !journey.prepared(1),
            "scene publication retires every old proposal");
    for (std::size_t i = 0; i < edited.observations.size(); ++i) {
        const auto& before = stopped.observations[i];
        const auto& after = edited.observations[i];
        require(after.body.value == before.body.value && after.state == before.state
                    && after.time == before.time && after.version == before.version + 1
                    && after.source == SourceRevision{1, 2},
                "both original hosts publish the new revision without a teleport or clock reset");
    }
    prepare(journey);
    run(journey);
    const auto resumed = journey.report();
    require(
        resumed.phase == JourneyPhase::arrived
            && resumed.observations[0].time > stopped.observations[0].time && resumed.receipts[0]
            && resumed.receipts[0]->execution.revision > stopped.receipts[0]->execution.revision,
        "an explicit replan after the edit resumes the same hosts with fresh command identities");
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

void windowControls() {
    Scene scene;
    auto authored = defaultCoordinatedPreview();
    authored.origin = {100, 200, 300};
    const SceneBuilders builders{scene.ground, scene.volume};
    scene.scene = PreviewScene(authored, builders, {1, 1}, scene.memory);
    const auto coordination = defaultCoordinationSettings();
    CoordinatedControl control(scene.scene, builders, scene.profile, coordination, scene.memory);
    const auto frame = scene.profile.physicalStep;
    require(control.request(JourneyAction::planForward) && !control.request(JourneyAction::play),
            "one inspector intent is queued per frame");
    control.frame(0);
    for (unsigned i = 0; i < 1000 && control.report().phase == JourneyPhase::planning; ++i)
        control.frame(0);
    require(
        control.report().phase == JourneyPhase::ready && control.view().companion
            && !control.view().prediction.empty() && !control.view().companionPrediction.empty()
            && control.view().observation.state.position == authored.spawn + authored.origin
            && control.view().companion->state.position
                   == coordination.secondSpawn + authored.origin,
        "the inspector borrows both proposed guides and both observed positions in display coordinates");
    require(control.request(JourneyAction::step), "step is available for a prepared group");
    control.frame(0);
    require(control.report().phase == JourneyPhase::executing && !control.report().playing
                && control.report().coordination->movingMember,
            "a single inspector step opens a slot without enabling playback");
    const auto paused = control.view().observation;
    control.frame(frame);
    require(control.view().observation.version == paused.version,
            "a paused frame does not advance physical time or receipts");

    authored.obstacles.clear();
    require(control.requestEdit(authored, control.settings()),
            "inspector can queue an edit in flight");
    control.frame(frame);
    require(control.editReport().phase == EditPhase::waitingForStop
                && control.editReport().revision == SourceRevision{1, 1},
            "the staged edit waits for physical release in the old scene");
    for (unsigned i = 0; i < 1000 && control.report().pending; ++i)
        control.frame(frame);
    const auto edited = control.view();
    require(control.editReport().phase == EditPhase::published
                && control.editReport().revision == SourceRevision{1, 2}
                && control.report().phase == JourneyPhase::idle && !edited.observation.owner
                && !edited.companion->owner && edited.observation.time > paused.time
                && edited.observation.time == edited.companion->time && edited.prediction.empty()
                && edited.companionPrediction.empty(),
            "publication preserves the stopped observations and clears both old guides");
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
        else if (mode == "controls")
            windowControls();
        else if (mode == "ground-crossing")
            groundCrossing(false);
        else if (mode == "ground-interruption")
            groundCrossing(true);
        else if (mode == "ground-refusals")
            groundRefusals();
        else if (mode == "ground-edits")
            groundEdits();
        else
            return 2;
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "coordinated Studio: %s\n", error.what());
        return 1;
    }
}
