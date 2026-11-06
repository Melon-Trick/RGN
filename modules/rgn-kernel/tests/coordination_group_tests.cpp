// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include "simulation/force_group.h"
#include "simulation/movement_descriptions.h"
#include "simulation/scene_world.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>
#include <string_view>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr double duration = 2, step = .125;
constexpr auto steps = static_cast<unsigned>(duration / step);
constexpr CoordinationLimits limits{3, 4, 65536, 12};
constexpr Vec3 half{.1, .1, .1};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
SceneWorld world(MovementBody body, bool ground) {
    SceneWorld scene(
        BoxBodyWorld{body, {1, 1}, ground ? Vec3{0, -10, 0} : Vec3{}, half, ground, 0, 20},
        ground ? std::vector<Platform>{{-4, 4, -4, 4}} : std::vector<Platform>{});
    scene.domain = Aabb::fromCorners({-4, -4, -4}, {4, 4, 4});
    return scene;
}
MovementState state(Vec3 p, bool ground) {
    return {p, {}, ground ? std::optional(MovementSupport{1}) : std::nullopt, 0};
}
ForceBodySettings settings(bool ground, double braking = 20) {
    return {2,
            1000,
            20,
            braking,
            1e-7,
            1e-7,
            1e-7,
            65536,
            ground ? ForceConstraint::support : ForceConstraint::freeSpace,
            1e-7};
}

struct Triangle {
    std::array<MovementState, 3> vertices;
    std::array<SceneWorld, 3> worlds;
    ForceGroup group;
    std::array<ForceHost, 3> actors;
    std::array<ForceHost*, 3> members{&actors[0], &actors[1], &actors[2]};
    std::shared_ptr<const MovementModel> model;
    WorkBudget work{1000000};
    WorkContext context{work, *std::pmr::new_delete_resource()};
    std::array<std::optional<MovementExecution>, 3> executions;
    std::array<std::optional<MovementCommand>, 3> commands;
    std::array<std::byte, 128 * 1024> scratch;
    std::uint64_t nomination{}, populationRevision{};

    explicit Triangle(bool ground = true,
                      CoordinationLimits grant = limits,
                      double firstBraking = 20)
        : vertices{state({0, ground ? 0. : 2., 0}, ground),
                   state({2, ground ? 0. : 2., 0}, ground),
                   state({1, ground ? 0. : 2., 2}, ground)},
          worlds{world({1}, ground), world({2}, ground), world({3}, ground)}, group(grant),
          actors{
              ForceHost(worlds[0],
                        worlds[0],
                        {1},
                        vertices[0],
                        settings(ground, firstBraking),
                        nullptr,
                        &group),
              ForceHost(worlds[1], worlds[1], {2}, vertices[1], settings(ground), nullptr, &group),
              ForceHost(worlds[2], worlds[2], {3}, vertices[2], settings(ground), nullptr, &group)},
          model(MovementBuilder(ground ? demo::walking({20, 40, 20, 10}, {1, 1, 0})
                                       : demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100))
                    .build({2, 1})
                    .model) {
        require(group.bind(members) && model, "explicit force group composition");
    }

    void nominate(std::array<std::size_t, 3> goals = {1, 2, 0}) {
        nominateStates({vertices[goals[0]], vertices[goals[1]], vertices[goals[2]]});
    }

    void nominateStates(const std::array<MovementState, 3>& goals) {
        ++nomination;
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto observed = actors[i].snapshot();
            auto prepared = prepareMovement(*model,
                                            {observed.state, goals[i], observed.body, duration},
                                            worlds[i],
                                            {65536, 1e-7, 1e-7},
                                            work,
                                            context.memory);
            require(prepared.candidate.has_value(), "individual physical candidate");
            executions[i].emplace(model,
                                  *prepared.candidate,
                                  worlds[i],
                                  MovementExecutionSettings{1e-6, 1e-6, 1e-6, step, 65536},
                                  SourceRevision{3 + nomination, i + 1},
                                  work,
                                  context.memory);
        }
        propose();
    }

    void propose() {
        for (std::size_t i = 0; i < actors.size(); ++i) {
            if (const auto& pending = executions[i]->pending();
                pending && pending->kind() == MovementCommandKind::interrupt) {
                commands[i] = *pending;
                continue;
            }
            commands[i] = executions[i]->propose(actors[i].snapshot(), step).command;
            require(commands[i].has_value(), "each existing owner stages one pending command");
        }
    }

    AvoidancePopulation population(std::optional<Vec3> external = {}, double coverage = 32) {
        std::vector<NeighborObservation> input;
        input.reserve(actors.size() + bool(external));
        const auto envelope = [](Vec3 center) {
            return *Aabb::fromCorners(center - half, center + half);
        };
        const auto time = actors.front().snapshot().time;
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto observed = actors[i].snapshot();
            input.push_back({observed,
                             envelope(observed.state.position),
                             NeighborKnowledge::linearVelocity,
                             {}});
        }
        if (external)
            input.push_back({{{4}, {1, 1}, 1, time, {*external, {}, {}, 0}, {}},
                             envelope(*external),
                             NeighborKnowledge::positionOnly,
                             {}});
        const auto neighbors = NeighborPopulationBuilder().observations(input).build(
            {{4, ++populationRevision},
             {5, 1},
             time,
             time,
             Aabb::fromCorners({-coverage, -coverage, -coverage}, {coverage, coverage, coverage})},
            {4, 2, 65536},
            work,
            context.memory);
        require(bool(neighbors.source), "complete current population");
        const auto result = AvoidancePopulation::prepare(
            neighbors.source, {duration, 5, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9}, work);
        require(result.population.has_value(), "checked group population");
        return *result.population;
    }

    static auto entries(const std::array<std::optional<MovementCommand>, 3>& batch) {
        return std::array{ForceGroupCommand{*batch[0], 0, 1e-6},
                          ForceGroupCommand{*batch[1], 1, 1e-6},
                          ForceGroupCommand{*batch[2], 2, 1e-6}};
    }
    auto entries() const {
        return entries(commands);
    }
    ExecutionProblem apply(const AvoidancePopulation* neighbors = nullptr) {
        return group.apply(entries(), scratch, work, neighbors);
    }
    ExecutionProblem continueAt(unsigned index) {
        return group.apply(
            entries(), scratch, work, nullptr, ForceGroupStep{index * step, (index + 1) * step});
    }
    void begin() {
        nominate();
        beginNominated();
    }
    void beginNominated() {
        const auto neighbors = population();
        require(apply(&neighbors).issue == ExecutionIssue::none, "joint departure");
        acknowledgeAll();
    }
    void advance() {
        propose();
        require(apply().issue == ExecutionIssue::none, "joint advance");
        acknowledgeAll();
    }
    ExecutionReceipt receipt(std::size_t i) {
        return actors[i].reconcile(commands[i]->execution(), commands[i]->sequence(), context);
    }
    void acknowledge(std::size_t i) {
        const auto result = receipt(i);
        require(result.status == ExecutionReceiptStatus::applied, "physical receipt cached");
        executions[i]->acknowledge(result);
    }
    void acknowledgeAll() {
        for (std::size_t i = 0; i < actors.size(); ++i)
            acknowledge(i);
    }
    bool untouched() const {
        for (const auto& actor : actors)
            if (actor.appliedCommands || actor.physicsSteps || actor.snapshot().owner)
                return false;
        return true;
    }
};

void rotation() {
    for (const bool ground : {true, false}) {
        Triangle t(ground);
        t.nominate();
        const auto neighbors = t.population();
        require(t.actors[0].submit(*t.commands[0], t.context).status
                        == ExecutionReceiptStatus::unknown
                    && t.untouched(),
                "group-owned host cannot apply an individual departure");
        require(t.apply(&neighbors).issue == ExecutionIssue::none, "joint departure is admitted");
        t.acknowledgeAll();
        double gap = std::numeric_limits<double>::max();
        for (unsigned k = 0; k < steps; ++k) {
            t.propose();
            require(t.apply().issue == ExecutionIssue::none, "joint physical advance");
            t.acknowledgeAll();
            for (std::size_t i = 0; i < t.actors.size(); ++i) {
                const auto a = t.actors[i].snapshot();
                const auto b = t.actors[(i + 1) % t.actors.size()].snapshot();
                require(a.time == b.time, "all physical observations share the clock");
                gap = std::min(gap, (a.state.position - b.state.position).length());
            }
        }
        for (std::size_t i = 0; i < t.actors.size(); ++i) {
            const auto a = t.actors[i].snapshot();
            require(
                !a.owner && a.time == duration && t.actors[i].physicsSteps == steps
                    && (a.state.position - t.vertices[(i + 1) % t.actors.size()].position).length()
                           < 1e-6
                    && t.executions[i]->report().phase == ExecutionPhase::completed,
                "each owner observes its own arrival and release");
        }
        require(gap > .95, "observed rotation stays separated");
        std::printf("group %s gap=%.6f ticks=%u work=%llu\n",
                    ground ? "support" : "volume",
                    gap,
                    steps * 3,
                    static_cast<unsigned long long>(t.work.used()));
    }
}

void conflicts() {
    for (std::size_t first = 0; first < 3; ++first) {
        Triangle t;
        std::array<std::size_t, 3> goals{0, 1, 2};
        goals[first] = (first + 1) % goals.size();
        t.nominate(goals);
        const auto neighbors = t.population();
        const auto result = t.apply(&neighbors);
        require(result.movement == MovementStatus::unsupported
                    && result.refusal == MovementRefusal::coverage && t.untouched(),
                "no first departure is safe with both other bodies holding");
    }
    Triangle crossing;
    crossing.nominate({1, 0, 2});
    const auto peers = crossing.population();
    require(crossing.apply(&peers).refusal == MovementRefusal::coverage && crossing.untouched(),
            "interior collision refuses the entire batch before effect");
    Triangle outside;
    outside.nominate();
    const auto external = outside.population(Vec3{1, 0, 0});
    require(outside.apply(&external).refusal == MovementRefusal::coverage && outside.untouched(),
            "external occupation stays in the group proof");
}

void epochs() {
    for (bool starting : {true, false}) {
        Triangle t;
        t.nominate();
        const auto neighbors = t.population();
        if (!starting) {
            require(t.apply(&neighbors).issue == ExecutionIssue::none, "initial group adopted");
            t.acknowledgeAll();
            t.propose();
        }
        const auto first = t.actors[0].snapshot(), second = t.actors[1].snapshot();
        t.actors.back().impulse({.01, 0, 0});
        const auto failure = t.apply(starting ? &neighbors : nullptr);
        require(failure.issue == ExecutionIssue::staleObservation
                    && t.actors[0].snapshot().version == first.version
                    && t.actors[1].snapshot().version == second.version
                    && t.actors[0].snapshot().time == first.time && t.actors[0].physicsSteps == 0
                    && t.receipt(0).status == ExecutionReceiptStatus::unknown,
                "a late stale member publishes none of the staged states");
    }
}

void receipts() {
    Triangle t;
    t.nominate();
    const auto neighbors = t.population();
    require(t.apply(&neighbors).issue == ExecutionIssue::none, "group begins");
    t.acknowledgeAll();
    t.propose();
    require(t.apply().issue == ExecutionIssue::none, "group advances");
    t.acknowledge(0);
    t.acknowledge(1);
    t.executions[2]->acknowledge({t.commands[2]->execution(),
                                  t.commands[2]->sequence(),
                                  ExecutionReceiptStatus::unknown,
                                  {},
                                  {}});
    require(t.executions[2]->pending() && !t.executions[2]->engagement(),
            "receipt loss leaves that owner unresolved");
    const auto before = t.actors[2].snapshot();
    require(t.apply().issue == ExecutionIssue::none && t.actors[2].physicsSteps == 1
                && t.actors[2].snapshot().version == before.version,
            "repeated batch obtains cached effects without advancing the clock");
    t.acknowledge(2);
    require(t.executions[2]->engagement().has_value(), "owner reconciles its own physical receipt");
    t.propose();
    require(t.apply().issue == ExecutionIssue::none, "group resumes after full reconciliation");
    t.acknowledgeAll();
}

void resources() {
    Triangle t;
    t.nominate();
    const auto neighbors = t.population();
    WorkBudget empty(0);
    require(t.group.apply(t.entries(), t.scratch, empty, &neighbors).movement
                    == MovementStatus::workLimit
                && t.untouched(),
            "zero credits prevent any effect");
    require(t.group.apply(t.entries(), {}, t.work, &neighbors).movement
                    == MovementStatus::memoryLimit
                && t.untouched(),
            "the staging buffer has no heap fallback");
    auto grant = limits;
    grant.maximumScratchBytes = 0;
    Triangle capped(true, grant);
    capped.nominate();
    const auto population = capped.population();
    require(capped.apply(&population).movement == MovementStatus::memoryLimit && capped.untouched(),
            "the continuous proof has an independent byte ceiling");
}

void abandonment() {
    Triangle t;
    t.nominate({1, 0, 2});
    const auto incompatible = t.population();
    require(t.apply(&incompatible).refusal == MovementRefusal::coverage && t.untouched(),
            "a rejected departure remains pending without effect");
    const auto rejected = t.commands;
    t.actors.back().impulse({}); // Advance the observation version before settlement.
    require(t.group.abandon(t.entries(), t.scratch, t.work).issue == ExecutionIssue::none
                && t.untouched(),
            "abandonment resolves a stale attempt before effect");
    for (std::size_t i = 0; i < t.actors.size(); ++i) {
        const auto receipt = t.receipt(i);
        require(receipt.status == ExecutionReceiptStatus::declined && receipt.observation
                    && receipt.observation->state == t.vertices[i] && receipt.observation->time == 0
                    && receipt.observation->version > t.commands[i]->before().version,
                "declined receipt carries the real observation without moving");
        require(t.executions[i]->acknowledge(receipt).event == ExecutionEvent::declined
                    && !t.executions[i]->pending(),
                "the individual owner resolves the declined command");
    }
    const auto after = t.actors.front().snapshot();
    require(t.group.abandon(t.entries(), {}, t.work).issue == ExecutionIssue::none
                && t.actors.front().snapshot().version == after.version
                && t.apply(&incompatible).issue == ExecutionIssue::staleObservation,
            "duplicate abandonment is idempotent and the old start cannot take effect");

    t.nominate();
    const auto fresh = t.population();
    const auto applied = t.commands;
    require(t.apply(&fresh).issue == ExecutionIssue::none, "fresh attempt can start after refusal");
    t.acknowledgeAll();
    for (unsigned i = 0; i < steps; ++i)
        t.advance();
    require(t.group.abandon(Triangle::entries(applied), t.scratch, t.work).issue
                    == ExecutionIssue::staleObservation
                && t.group.abandon(Triangle::entries(rejected), t.scratch, t.work).issue
                       == ExecutionIssue::staleObservation,
            "a replaced receipt does not allow old departures to be falsely declined");
}

void deferredStop() {
    constexpr unsigned cancelAt = 4;
    for (const bool ground : {true, false}) {
        Triangle t(ground);
        t.begin();
        for (unsigned i = 0; i < cancelAt; ++i)
            t.advance();
        const auto requested = t.actors.front().snapshot();
        require(requested.state.velocity.length() > 0, "interruption requested while moving");
        t.executions[0]->requestInterruption();
        double minimum = std::numeric_limits<double>::max();
        for (unsigned i = cancelAt; i < steps; ++i) {
            t.propose();
            require(t.commands[0]->kind() == MovementCommandKind::interrupt
                        && t.commands[1]->kind() == MovementCommandKind::advance
                        && t.continueAt(i).issue == ExecutionIssue::none,
                    "the pending interrupt progresses with other owners' advances");
            for (std::size_t j = 0; j < t.actors.size(); ++j) {
                const auto a = t.actors[j].snapshot(),
                           b = t.actors[(j + 1) % t.actors.size()].snapshot();
                require(a.time == b.time && a.time == (i + 1) * step,
                        "the interrupted body preserves the common clock");
                minimum = std::min(minimum, (a.state.position - b.state.position).length());
            }
            const auto stopped = t.receipt(0);
            if (i + 1 == steps) {
                require(stopped.status == ExecutionReceiptStatus::applied && stopped.observation
                            && stopped.observation->state.velocity == Vec3{}
                            && !stopped.observation->owner,
                        "the stop receipt appears at physical rest");
            } else {
                require(stopped.status == ExecutionReceiptStatus::unknown && stopped.observation
                            && stopped.observation->owner,
                        "an in-flight continuation cannot acknowledge physical stopping");
            }
            t.executions[0]->acknowledge(stopped);
            t.acknowledge(1);
            t.acknowledge(2);
        }
        const auto settled = t.actors.front().snapshot();
        require(settled.time == duration && settled.state == t.vertices[1]
                    && settled.state.position != requested.state.position && minimum > .95
                    && t.executions[0]->report().phase == ExecutionPhase::interrupted
                    && t.executions[1]->report().phase == ExecutionPhase::completed
                    && t.executions[2]->report().phase == ExecutionPhase::completed,
                "the stopped and uninterrupted owners settle the same physical phase");
        std::printf("group stop %s protection=%.6f gap=%.6f ticks=%llu work=%llu\n",
                    ground ? "support" : "volume",
                    settled.time - requested.time,
                    minimum,
                    static_cast<unsigned long long>(t.actors[0].physicsSteps
                                                    + t.actors[1].physicsSteps
                                                    + t.actors[2].physicsSteps),
                    static_cast<unsigned long long>(t.work.used()));
    }
}

void allStop() {
    Triangle t;
    t.begin();
    t.advance();
    for (auto& execution : t.executions)
        execution->requestInterruption();
    t.propose();
    require(t.continueAt(1).issue == ExecutionIssue::none,
            "an explicit interval advances all stops");
    const auto version = t.actors.front().snapshot().version;
    bool refusedSolo = false;
    try {
        t.actors.front().safetyTick(step, t.context);
    } catch (const std::runtime_error&) {
        refusedSolo = true;
    }
    require(refusedSolo && t.actors.front().snapshot().version == version,
            "individual safety ticks cannot bypass the group proof");
    require(t.continueAt(1).issue == ExecutionIssue::none
                && t.actors.front().snapshot().version == version
                && t.actors.front().physicsSteps == 2
                && t.receipt(0).status == ExecutionReceiptStatus::unknown,
            "replaying an all-stop interval does not advance the group");
    for (unsigned i = 2; i < steps; ++i)
        require(t.continueAt(i).issue == ExecutionIssue::none,
                "the same interrupt commands can protect distinct ticks");
    require(t.continueAt(steps - 1).issue == ExecutionIssue::none, "terminal retry is idempotent");
    t.acknowledgeAll();
    for (std::size_t i = 0; i < t.actors.size(); ++i)
        require(t.actors[i].physicsSteps == steps && !t.actors[i].snapshot().owner
                    && t.executions[i]->report().phase == ExecutionPhase::interrupted,
                "every interrupted owner reconciles its own final receipt");
}

void stopEpochs() {
    Triangle t;
    t.begin();
    t.advance();
    t.executions[0]->requestInterruption();
    t.propose();
    require(t.continueAt(1).issue == ExecutionIssue::none, "first protected stop tick applied");
    t.acknowledge(1);
    t.acknowledge(2);
    t.propose();
    const auto before = t.actors.front().snapshot();
    t.worlds.back().physics.version = {1, 2};
    require(t.continueAt(2).issue == ExecutionIssue::staleObservation
                && t.actors.front().snapshot().version == before.version
                && t.actors.front().snapshot().state == before.state
                && t.actors.front().snapshot().time == before.time
                && t.actors[1].snapshot().time == before.time
                && t.receipt(0).status == ExecutionReceiptStatus::unknown
                && t.receipt(1).status == ExecutionReceiptStatus::unknown,
            "a changed late member prevents any new effects or applied receipts");
}

void stopResources() {
    Triangle t;
    t.nominate();
    const auto initial = t.actors.front().snapshot();
    require(t.group.abandon(t.entries(), {}, t.work).movement == MovementStatus::memoryLimit
                && t.actors.front().snapshot().version == initial.version
                && t.receipt(0).status == ExecutionReceiptStatus::unknown,
            "abandonment cannot publish a partial result when scratch is exhausted");
    const auto neighbors = t.population();
    require(t.apply(&neighbors).issue == ExecutionIssue::none,
            "original attempt remains retryable");
    t.acknowledgeAll();
    t.advance();
    t.executions[0]->requestInterruption();
    t.propose();
    const auto before = t.actors.front().snapshot();
    WorkBudget shortStep(16);
    require(
        t.group.apply(t.entries(), t.scratch, shortStep, nullptr, ForceGroupStep{step, 2 * step})
                    .movement
                == MovementStatus::workLimit
            && t.actors.front().snapshot().version == before.version
            && t.actors.front().snapshot().time == before.time && !t.actors.front().stopping(),
        "exhausted staging credits publish neither a stop intent nor a physical step");
    require(t.continueAt(1).issue == ExecutionIssue::none && t.actors.front().stopping(),
            "a new explicit attempt can publish the protected continuation");
}

constexpr double brakeWindow = .5;

std::array<MovementEngagement, 3> interruptGroup(Triangle& t) {
    std::array engagements{*t.executions[0]->engagement(),
                           *t.executions[1]->engagement(),
                           *t.executions[2]->engagement()};
    for (auto& execution : t.executions)
        execution->requestInterruption();
    t.propose();
    return engagements;
}

std::array<MovementEngagement, 3> proposeBraking(Triangle& t) {
    t.begin();
    for (unsigned i = 0; i < 4; ++i)
        t.advance();
    return interruptGroup(t);
}

bool noBrakeEffects(Triangle& t, std::span<const MovementEngagement> engagements) {
    for (std::size_t i = 0; i < t.actors.size(); ++i) {
        const auto now = t.actors[i].snapshot();
        const auto& before = engagements[i].observation();
        if (now.time != before.time || now.version != before.version || now.state != before.state
            || now.owner != before.owner || t.actors[i].stopping()
            || t.receipt(i).status != ExecutionReceiptStatus::unknown)
            return false;
    }
    return true;
}

void earlyBrake() {
    for (const bool ground : {true, false}) {
        Triangle t(ground);
        const auto engagements = proposeBraking(t);
        const auto population = t.population();
        const auto used = t.work.used();
        require(
            t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, t.work)
                    .issue
                == ExecutionIssue::none,
            "joint braking and hold are published");
        for (std::size_t i = 0; i < t.actors.size(); ++i) {
            const auto stopped = t.actors[i].snapshot();
            const auto& before = engagements[i].observation();
            require(stopped.time == before.time + brakeWindow && stopped.time < duration
                        && stopped.state.velocity == Vec3{} && !stopped.owner
                        && stopped.state.position != before.state.position
                        && stopped.state.position != t.vertices[(i + 1) % t.actors.size()].position
                        && bool(stopped.state.support) == ground && t.actors[i].physicsSteps == 5,
                    "the moving body physically stops before its destination and holds");
        }
        std::printf("early group brake %s from=%.3f to=%.3f work=%llu\n",
                    ground ? "support" : "volume",
                    engagements.front().observation().time,
                    t.actors.front().snapshot().time,
                    static_cast<unsigned long long>(t.work.used() - used));
        const auto actual = t.receipt(2);
        t.executions[2]->acknowledge(
            {actual.execution, actual.sequence, ExecutionReceiptStatus::unknown, {}, {}});
        t.acknowledge(0);
        t.acknowledge(1);
        require(t.executions[2]->pending()
                    && t.executions[2]->report().phase == ExecutionPhase::awaitingReceipt,
                "an unresolved interruption cannot report physical release");
        require(
            t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, t.work)
                        .issue
                    == ExecutionIssue::none
                && t.actors[2].physicsSteps == 5,
            "replaying the group stop never repeats its physical effect");
        t.acknowledge(2);
        for (const auto& execution : t.executions)
            require(execution->report().phase == ExecutionPhase::interrupted
                        && !execution->pending(),
                    "each owner reconciles its actual terminal receipt");
    }
}

void brakeRefusals() {
    Triangle t;
    const auto engagements = proposeBraking(t);
    const auto open = t.population();
    const auto result =
        t.group.stopEarly(t.entries(), engagements, open, .03125, t.scratch, t.work);
    require(result.movement == MovementStatus::refused
                && result.refusal == MovementRefusal::duration && noBrakeEffects(t, engagements),
            "too little time to brake is refused before any physical effect");
    const auto intruder = t.population(t.actors[0].snapshot().state.position + Vec3{0, 0, -.75});
    const auto blocked =
        t.group.stopEarly(t.entries(), engagements, intruder, brakeWindow, t.scratch, t.work);
    require(blocked.movement == MovementStatus::unsupported
                && blocked.refusal == MovementRefusal::coverage && noBrakeEffects(t, engagements),
            "an external actor may reach the braking or hold window");
    const auto partial = t.population({}, 3);
    const auto missing =
        t.group.stopEarly(t.entries(), engagements, partial, brakeWindow, t.scratch, t.work);
    require(missing.movement == MovementStatus::unsupported
                && missing.refusal == MovementRefusal::coverage && noBrakeEffects(t, engagements),
            "the proof cannot claim a stop with incomplete external coverage");
    require(t.group.stopEarly(t.entries(), engagements, open, brakeWindow, t.scratch, t.work).issue
                == ExecutionIssue::none,
            "explicit retry with sufficient coverage can settle the same pending intents");
}

void brakeSeparation() {
    constexpr double holdUntil = .984375;
    for (const bool compatible : {false, true}) {
        Triangle t(true, limits, compatible ? 20. : 2.8);
        t.nominateStates({state({3.45, 0, 0}, true), state({3.87, 0, 0}, true), t.vertices[2]});
        t.beginNominated();
        for (unsigned i = 0; i < steps / 2; ++i)
            t.advance();
        const auto engagements = interruptGroup(t);
        const auto population = t.population();
        require(t.actors[2].snapshot().state == t.vertices[2],
                "the third engaged body is already at rest");
        const auto result =
            t.group.stopEarly(t.entries(), engagements, population, holdUntil, t.scratch, t.work);
        if (compatible) {
            require(result.issue == ExecutionIssue::none
                        && t.actors[2].snapshot().state == t.vertices[2]
                        && t.actors[2].snapshot().time == duration / 2 + holdUntil,
                    "the already stationary body holds through the common deadline");
            t.acknowledgeAll();
        } else {
            require(result.movement == MovementStatus::unsupported
                        && result.refusal == MovementRefusal::coverage
                        && noBrakeEffects(t, engagements),
                    "a slower follower cannot brake through a group member's hold");
        }
    }
}

class RevisionDuringProof final : public NeighborSource {
public:
    RevisionDuringProof(const NeighborSource& source, SceneWorld& world)
        : source_(source), world_(world) {}
    const NeighborDescription& description() const noexcept override {
        return source_.description();
    }
    std::span<const NeighborObservation> observations() const noexcept override {
        return source_.observations();
    }
    NeighborBuildStatistics statistics() const noexcept override {
        return source_.statistics();
    }
    NeighborQueryResult query(const NeighborQuery& query,
                              std::span<std::size_t> output,
                              WorkBudget& work) const noexcept override {
        world_.physics.version = {1, 2};
        return source_.query(query, output, work);
    }

private:
    const NeighborSource& source_;
    SceneWorld& world_;
};

void brakeEpochs() {
    Triangle t;
    t.begin();
    const auto old = t.population();
    for (unsigned i = 0; i < 4; ++i)
        t.advance();
    const auto engagements = interruptGroup(t);
    require(
        t.group.stopEarly(t.entries(), engagements, old, brakeWindow, t.scratch, t.work).movement
                == MovementStatus::stale
            && noBrakeEffects(t, engagements),
        "a previous population clock cannot authorize a new branch");
    const auto fresh = t.population();
    const auto mutating = AvoidancePopulation::prepare(
        std::make_shared<RevisionDuringProof>(*fresh.source(), t.worlds.back()),
        fresh.settings(),
        t.work);
    require(mutating.population.has_value(), "proof callback uses valid immutable observations");
    require(
        t.group.stopEarly(
                   t.entries(), engagements, *mutating.population, brakeWindow, t.scratch, t.work)
                    .issue
                == ExecutionIssue::staleObservation
            && t.worlds.back().revision() == SourceRevision{1, 2} && noBrakeEffects(t, engagements),
        "a late source revision prevents publishing any staged effects");
}

void brakeResources() {
    Triangle reference;
    const auto initial = proposeBraking(reference);
    const auto baseline = reference.population();
    const auto used = reference.work.used();
    require(reference.group
                    .stopEarly(reference.entries(),
                               initial,
                               baseline,
                               brakeWindow,
                               reference.scratch,
                               reference.work)
                    .issue
                == ExecutionIssue::none,
            "measure an accepted brake under the common work context");
    const auto exact = reference.work.used() - used;
    Triangle t;
    const auto engagements = proposeBraking(t);
    const auto population = t.population();
    require(
        t.group.stopEarly(t.entries(), engagements, population, brakeWindow, {}, t.work).movement
                == MovementStatus::memoryLimit
            && noBrakeEffects(t, engagements),
        "no retained allocation or effect on exhausted staging scratch");
    WorkBudget shortWork(exact - 1);
    require(
        t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, shortWork)
                    .movement
                == MovementStatus::workLimit
            && noBrakeEffects(t, engagements),
        "the final publication guard uses the original work grant");
    WorkBudget enough(exact);
    require(t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, enough)
                        .issue
                    == ExecutionIssue::none
                && enough.used() == exact,
            "an explicit retry reuses the scratch and succeeds with the exact grant");
}
} // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    try {
        if (mode == "rotation")
            rotation();
        else if (mode == "conflicts")
            conflicts();
        else if (mode == "epochs")
            epochs();
        else if (mode == "receipts")
            receipts();
        else if (mode == "resources")
            resources();
        else if (mode == "abandon")
            abandonment();
        else if (mode == "deferred-stop")
            deferredStop();
        else if (mode == "all-stop")
            allStop();
        else if (mode == "stop-epochs")
            stopEpochs();
        else if (mode == "stop-resources")
            stopResources();
        else if (mode == "early-brake")
            earlyBrake();
        else if (mode == "brake-refusals")
            brakeRefusals();
        else if (mode == "brake-separation")
            brakeSeparation();
        else if (mode == "brake-epochs")
            brakeEpochs();
        else if (mode == "brake-resources")
            brakeResources();
        else
            return 2;
        std::printf("group %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "group: %s\n", error.what());
        return 1;
    }
}
