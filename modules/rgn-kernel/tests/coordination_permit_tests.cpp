// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "simulation/force_permit_coordination.h"
#include "simulation/movement_descriptions.h"
#include "simulation/scene_world.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/path_following.h>
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr double tick = .125, tolerance = 1e-6;
constexpr Vec3 half{.1, .1, .1};
constexpr SourceRevision frame{32, 1};
const MovementChecks checks{65536, 1e-7, 1e-7};
const MovementExecutionSettings executionSettings{tolerance, tolerance, tolerance, tick, 65536};
const std::array<double, 3> weights{1, .5, 0};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct Actor {
    SceneWorld world;
    ForceHost host;
    std::optional<MovementExecution> execution;

    Actor(MovementBody body, double z, bool ground, ForcePermitCoordination& coordinator)
        : world(BoxBodyWorld{body, {1, 1}, ground ? Vec3{0, -10, 0} : Vec3{}, half, ground, 0, 20},
                ground ? std::vector<Platform>{{-20, 20, -20, 20}} : std::vector<Platform>{}),
          host(world,
               world,
               body,
               {{0, ground ? 0. : 2., z},
                {},
                ground ? std::optional(MovementSupport{1}) : std::nullopt,
                0},
               {2,
                1000,
                20,
                20,
                1e-7,
                1e-7,
                1e-7,
                65536,
                ground ? ForceConstraint::support : ForceConstraint::freeSpace,
                1e-7},
               &coordinator) {
        world.domain = Aabb::fromCorners({-20, -20, -20}, {20, 20, 20});
    }
};

struct Crossing {
    std::array<ForcePermitSlot, 2> slots{ForcePermitSlot(84), ForcePermitSlot(85)};
    ForcePermitCoordination coordinator{slots, 1, tolerance, tolerance};
    Actor leader, shortFollower, longFollower;
    std::array<Actor*, 2> followers{&shortFollower, &longFollower};
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkBudget work{1000000};
    WorkContext context{work, memory};
    std::array<std::shared_ptr<const MovementModel>, 1> models;
    std::shared_ptr<const SteeringRegistry> steering = std::make_shared<SteeringRegistry>();
    std::array<MovementPhasePeer, 2> proofs;
    std::array<std::optional<ForcePermitPeer>, 2> peers;
    std::array<std::optional<ForceStop>, 3> stops;
    std::array<std::array<const ForceStop*, 2>, 2> branchLists;
    std::array<std::optional<ForceStopWindow>, 2> windows;

    explicit Crossing(bool ground)
        : leader({1}, 0, ground, coordinator), shortFollower({2}, -8, ground, coordinator),
          longFollower({3}, 8, ground, coordinator),
          models{MovementBuilder(ground ? demo::walking({20, 40, 20, 10}, {1, 1, 0})
                                        : demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100))
                     .build({2, 1})
                     .model} {
        require(bool(models[0]), "physical model");
        const auto before = leader.host.snapshot();
        auto goal = before.state;
        goal.position.x = 4;
        const auto prepared = prepareMovement(
            *models[0], {before.state, goal, before.body, 4}, leader.world, checks, work, memory);
        require(prepared.candidate.has_value(), "leader has a physically prepared nominal phase");
        leader.execution.emplace(models[0],
                                 *prepared.candidate,
                                 leader.world,
                                 executionSettings,
                                 SourceRevision{3, 1},
                                 work,
                                 memory);
        const auto begin = leader.execution->propose(before, tick);
        require(begin.command.has_value(), "leader begin");
        apply(leader, *begin.command);
    }

    static SourceRevision permit(std::size_t index) {
        return {84 + index, 1};
    }
    static double duration(std::size_t index) {
        return index + 1.;
    }

    void prepareWindows(bool shared) {
        const auto engagement = leader.execution->engagement();
        require(engagement.has_value(), "window needs applied leader receipt");
        const std::array offsets{.5, .75, 1.25};
        for (std::size_t i = 0; i < stops.size(); ++i) {
            stops[i] = leader.host.prepareStop(*engagement, {88, i + 1}, offsets[i], 2, context);
            require(stops[i].has_value(), "prepared brake through the longest dependency");
        }
        branchLists = {{{&*stops[0], &*stops[1]}, {&*stops[1], &*stops[2]}}};
        for (std::size_t i = 0; i < windows.size(); ++i) {
            const std::span<const ForceStop* const> branches(branchLists[i]);
            windows[i] =
                ForceStopWindow::build({89, i + 1}, shared ? branches : branches.first(1), work);
            require(windows[i].has_value(), "bounded ordered branches");
        }
    }

    MovementCommand offer(std::size_t index) {
        auto& actor = *followers[index];
        const auto observed = actor.host.snapshot();
        const auto engagement = leader.execution->engagement();
        require(engagement.has_value(), "current leader receipt for admission");
        auto goal = observed.state;
        goal.position.x = 2;
        const std::array phases{MovementPhase{models[0], {}, duration(index), goal}};
        auto sequence = MovementSequenceBuilder()
                            .phases(phases)
                            .checks(checks)
                            .limits({1, 65536, 65536})
                            .prepare({observed.state, goal, observed.body},
                                     actor.world,
                                     nullptr,
                                     {4, index + 1},
                                     work,
                                     memory);
        require(bool(sequence.sequence), "prepared follower guide");
        const PathFollowingSettings settings{std::string(steeringAlgorithms::seek),
                                             1,
                                             1000,
                                             8,
                                             8,
                                             32,
                                             8,
                                             128,
                                             65536,
                                             PathAvoidanceSettings{frame, tolerance, 4, 12}};
        const auto policy =
            PathFollowingBuilder()
                .steering(steering, {.5, 1, 0, 1, 1, 65536})
                .settings(settings)
                .permissions({{5, 1}, sequence.sequence->revision(), models, {}})
                .weights(weights)
                .checks(checks)
                .build(*sequence.sequence, actor.world, {6, index + 1}, 65536, work, memory);
        require(bool(policy.policy), "real continuous following policy");
        actor.execution.emplace(std::move(sequence.sequence),
                                actor.world,
                                nullptr,
                                executionSettings,
                                checks,
                                SourceRevision{3, index + 2},
                                work,
                                memory,
                                policy.policy);

        const auto envelope = [](const MovementObservation& observation) {
            return NeighborObservation{observation,
                                       *Aabb::fromCorners(observation.state.position - half,
                                                          observation.state.position + half),
                                       NeighborKnowledge::linearVelocity,
                                       {}};
        };
        const std::array inputs{envelope(observed),
                                envelope(engagement->observation()),
                                envelope(followers[1 - index]->host.snapshot())};
        const SourceRevision populationRevision{7, index + 1};
        const auto neighbors = NeighborPopulationBuilder().observations(inputs).build(
            {populationRevision,
             frame,
             observed.time,
             observed.time,
             Aabb::fromCorners({-30, -30, -30}, {30, 30, 30})},
            {3, 2, 65536},
            work,
            memory);
        require(bool(neighbors.source), "fresh snapshot includes both dependants");
        const auto population = AvoidancePopulation::prepare(
            neighbors.source, {2, 5, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9}, work);
        require(population.population.has_value(), "complete population");
        const auto* window = windows[index] ? &*windows[index] : nullptr;
        const std::array commitments{
            AvoidanceCommitment{1, *engagement, tolerance, nullptr, window}};
        const auto& anchor = engagement->observation();
        proofs[index] = {anchor.body,
                         *anchor.owner,
                         anchor.version,
                         engagement->receiptSequence(),
                         tolerance,
                         commitments[0].contingencyRevision()};
        peers[index].emplace(
            ForcePermitPeer{leader.host, *leader.execution, anchor.source, nullptr, window});
        const MovementPhasePermit offered{permit(index),
                                          populationRevision,
                                          frame,
                                          observed.body,
                                          observed.version,
                                          observed.time,
                                          duration(index),
                                          std::span(&proofs[index], 1)};
        require(coordinator.offer(offered, actor.host, std::span(&*peers[index], 1), work)
                    == MovementStatus::ready,
                "install caller-owned proof");
        const AvoidancePhaseInput input{*population.population, 0, commitments, &offered};
        const auto begin = actor.execution->propose(observed, tick, &input);
        require(begin.command.has_value(), "dependent trajectory passes the physical proof");
        return *begin.command;
    }

    void beginFollowers() {
        for (std::size_t i = 0; i < followers.size(); ++i)
            apply(*followers[i], offer(i));
    }
    void apply(Actor& actor, const MovementCommand& command) {
        const auto receipt = actor.host.submit(command, context);
        require(receipt.status == ExecutionReceiptStatus::applied, "command physically applied");
        actor.execution->acknowledge(receipt);
    }
    void advance(Actor& actor) {
        const auto proposed = actor.execution->propose(actor.host.snapshot(), tick);
        require(proposed.command.has_value(), "current owner proposes advance");
        apply(actor, *proposed.command);
    }
    void advanceFollowers() {
        for (auto* follower : followers)
            if (follower->execution->report().phase == ExecutionPhase::active)
                advance(*follower);
    }
    MovementCommand interruptLeader() {
        leader.execution->requestInterruption();
        const auto command = leader.execution->propose(leader.host.snapshot(), tick);
        require(command.command.has_value(), "leader requests a physical stop");
        const auto receipt = leader.host.submit(*command.command, context);
        require(receipt.status == ExecutionReceiptStatus::unknown,
                "stop must remain pending under protection");
        leader.execution->acknowledge(receipt);
        return *command.command;
    }
};

void windows(bool shared) {
    for (bool ground : {true, false}) {
        Crossing crossing(ground);
        crossing.prepareWindows(shared);
        crossing.beginFollowers();
        for (unsigned i = 0; i < 3; ++i) {
            crossing.advance(crossing.leader);
            crossing.advanceFollowers();
        }
        const auto command = crossing.interruptLeader();
        for (unsigned i = 3; i < 16; ++i) {
            crossing.leader.host.safetyTick(tick, crossing.context);
            const auto observed = crossing.leader.host.snapshot();
            require(crossing.leader.host
                            .reconcile(command.execution(), command.sequence(), crossing.context)
                            .status
                        == ExecutionReceiptStatus::unknown,
                    "neither the brake nor the hold settles the stop before release");
            if (shared && observed.time > .75) {
                const auto bound =
                    crossing.stops[1]->bounds(observed.time, observed.time, crossing.context);
                require(bound.bounds
                            && bound.bounds->classify(observed.state.position)
                                   != PointRelation::outside
                            && observed.state.velocity == Vec3{},
                        "the common later brake remains selected through both deadlines");
            } else {
                require(observed.state.velocity.length() > 0,
                        "nominal motion persists outside the common branch");
            }
            crossing.advanceFollowers();
            if (i == 7)
                require(crossing.slots[0].state() == CoordinationPermitState::idle
                            && crossing.slots[1].state() == CoordinationPermitState::committed
                            && crossing.coordinator.protectUntil(observed) == 2,
                        "the short permit releases while the long one still protects the leader");
        }
        require(!crossing.coordinator.protectUntil(crossing.leader.host.snapshot())
                    && crossing.shortFollower.execution->report().phase == ExecutionPhase::completed
                    && crossing.longFollower.execution->report().phase == ExecutionPhase::completed,
                "both observed endpoint releases complete independently");
        for (unsigned i = 0; i < 8 && crossing.leader.host.stopping(); ++i)
            crossing.leader.host.safetyTick(tick, crossing.context);
        const auto receipt = crossing.leader.host.reconcile(
            command.execution(), command.sequence(), crossing.context);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "the original stop settles once");
        crossing.leader.execution->acknowledge(receipt);
        require(crossing.leader.execution->report().phase == ExecutionPhase::interrupted,
                "physical rest reaches its original owner");
    }
}

void receipts() {
    Crossing crossing(true);
    const auto first = crossing.offer(0);
    auto& dependent = crossing.shortFollower;
    const auto actual = dependent.host.submit(first, crossing.context);
    require(actual.status == ExecutionReceiptStatus::applied, "first begin applied");
    dependent.execution->acknowledge(
        {first.execution(), first.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    crossing.apply(crossing.longFollower, crossing.offer(1));
    require(crossing.coordinator.revoke(crossing.permit(0)) == MovementStatus::ready
                && crossing.slots[0].state() == CoordinationPermitState::retiring
                && crossing.slots[1].state() == CoordinationPermitState::committed
                && crossing.coordinator.protectUntil(crossing.leader.host.snapshot()) == 2,
            "revocation leaves both applied protections in force");
    const auto repeated = dependent.host.submit(first, crossing.context);
    require(repeated.status == ExecutionReceiptStatus::applied
                && dependent.host.appliedCommands == 1,
            "reconciliation returns the original effect");
    dependent.execution->acknowledge(repeated);
    for (unsigned i = 0; i < 16; ++i) {
        crossing.advance(crossing.leader);
        crossing.advanceFollowers();
        if (i == 7)
            require(crossing.slots[0].state() == CoordinationPermitState::idle
                        && crossing.slots[1].state() == CoordinationPermitState::committed,
                    "the revoked permit settles only its own endpoint");
    }
    require(crossing.slots[1].state() == CoordinationPermitState::idle,
            "last endpoint releases protection");
}

void clocksAndQuota() {
    Crossing crossing(true);
    crossing.beginFollowers();
    crossing.advance(crossing.leader);
    crossing.advance(crossing.shortFollower);
    const auto observed = crossing.leader.host.snapshot();
    const auto next = crossing.leader.execution->propose(observed, tick);
    require(next.command.has_value(), "leader can propose the next advance");
    require(crossing.coordinator
                        .advance(*next.command, observed, observed.time + tick, crossing.context)
                        .movement
                    == MovementStatus::stale
                && crossing.leader.host.snapshot().version == observed.version,
            "the late dependent gates the next leader effect");
    crossing.advance(crossing.longFollower);
    WorkBudget shortWork(1);
    WorkContext capped{shortWork, crossing.memory};
    require(
        crossing.coordinator.advance(*next.command, observed, observed.time + tick, capped).movement
                == MovementStatus::workLimit
            && shortWork.exhausted(),
        "a quota cannot skip the later active slot");
    crossing.apply(crossing.leader, *next.command);
    crossing.advanceFollowers();
    require(crossing.leader.host.snapshot().time == 2 * tick,
            "the proved step runs once all checks fit");
}
} // namespace

int main(int argc, char** argv) {
    try {
        const std::string_view mode = argc == 2 ? argv[1] : "";
        if (mode == "shared-window")
            windows(true);
        else if (mode == "incompatible-windows")
            windows(false);
        else if (mode == "receipts")
            receipts();
        else if (mode == "clocks-quota")
            clocksAndQuota();
        else
            return 2;
        std::printf("permit coordination %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "permit coordination: %s\n", error.what());
        return 1;
    }
}
