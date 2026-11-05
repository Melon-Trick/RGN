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
ForceBodySettings settings(bool ground) {
    return {2,
            1000,
            20,
            20,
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

    explicit Triangle(bool ground = true, CoordinationLimits grant = limits)
        : vertices{state({0, ground ? 0. : 2., 0}, ground),
                   state({2, ground ? 0. : 2., 0}, ground),
                   state({1, ground ? 0. : 2., 2}, ground)},
          worlds{world({1}, ground), world({2}, ground), world({3}, ground)}, group(grant),
          actors{
              ForceHost(worlds[0], worlds[0], {1}, vertices[0], settings(ground), nullptr, &group),
              ForceHost(worlds[1], worlds[1], {2}, vertices[1], settings(ground), nullptr, &group),
              ForceHost(worlds[2], worlds[2], {3}, vertices[2], settings(ground), nullptr, &group)},
          model(MovementBuilder(ground ? demo::walking({20, 40, 20, 10}, {1, 1, 0})
                                       : demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100))
                    .build({2, 1})
                    .model) {
        require(group.bind(members) && model, "explicit force group composition");
    }

    void nominate(std::array<std::size_t, 3> goals = {1, 2, 0}) {
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto observed = actors[i].snapshot();
            auto prepared =
                prepareMovement(*model,
                                {observed.state, vertices[goals[i]], observed.body, duration},
                                worlds[i],
                                {65536, 1e-7, 1e-7},
                                work,
                                context.memory);
            require(prepared.candidate.has_value(), "individual physical candidate");
            executions[i].emplace(model,
                                  *prepared.candidate,
                                  worlds[i],
                                  MovementExecutionSettings{1e-6, 1e-6, 1e-6, step, 65536},
                                  SourceRevision{3, i + 1},
                                  work,
                                  context.memory);
        }
        propose();
    }

    void propose() {
        for (std::size_t i = 0; i < actors.size(); ++i) {
            commands[i] = executions[i]->propose(actors[i].snapshot(), step).command;
            require(commands[i].has_value(), "each existing owner stages one pending command");
        }
    }

    AvoidancePopulation population(std::optional<Vec3> external = {}) {
        std::vector<NeighborObservation> input;
        input.reserve(actors.size() + bool(external));
        const auto envelope = [](Vec3 center) {
            return *Aabb::fromCorners(center - half, center + half);
        };
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto observed = actors[i].snapshot();
            input.push_back({observed,
                             envelope(observed.state.position),
                             NeighborKnowledge::linearVelocity,
                             {}});
        }
        if (external)
            input.push_back({{{4}, {1, 1}, 1, 0, {*external, {}, {}, 0}, {}},
                             envelope(*external),
                             NeighborKnowledge::positionOnly,
                             {}});
        const auto neighbors = NeighborPopulationBuilder().observations(input).build(
            {{4, 1}, {5, 1}, 0, 0, Aabb::fromCorners({-32, -32, -32}, {32, 32, 32})},
            {4, 2, 65536},
            work,
            context.memory);
        require(bool(neighbors.source), "complete current population");
        const auto result = AvoidancePopulation::prepare(
            neighbors.source, {duration, 5, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9}, work);
        require(result.population.has_value(), "checked group population");
        return *result.population;
    }

    auto entries() const {
        return std::array{ForceGroupCommand{*commands[0], 0, 1e-6},
                          ForceGroupCommand{*commands[1], 1, 1e-6},
                          ForceGroupCommand{*commands[2], 2, 1e-6}};
    }
    ExecutionProblem apply(const AvoidancePopulation* neighbors = nullptr) {
        return group.apply(entries(), scratch, work, neighbors);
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
        else
            return 2;
        std::printf("group %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "group: %s\n", error.what());
        return 1;
    }
}
