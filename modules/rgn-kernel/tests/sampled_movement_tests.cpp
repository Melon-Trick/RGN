// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/sampled_movement.h>
#include <rgn/navigation/execution.h>
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

Aabb box(Vec3 low, Vec3 high) {
    return *Aabb::fromCorners(low, high);
}

constexpr SourceRevision source{41, 2}, modelRevision{42, 3}, owner{43, 4};
constexpr MovementBody body{5};
constexpr MovementState start{{}, {}, MovementSupport{9}, 12};
constexpr MovementState apex{{1, 1, 0}, {1, 1, 0}, {}, 13};
constexpr MovementState landing{{2, 0, 0}, {1, 0, 0}, MovementSupport{10}, 14};
constexpr MovementRequest request{start, landing, body, 2};
constexpr std::size_t bytes = 4096;

struct Host final : MovementWorld {
    SourceRevision version = source;
    std::optional<Aabb> obstacle;
    unsigned checks{};

    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return {0, -1, 0};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext&) override {
        ++checks;
        const auto swept = trajectory.bounds(0, trajectory.duration());
        require(candidate.request().body.value == body.value && swept.bounds,
                "host receives trace envelope");
        const auto low = swept.bounds->minimum(), high = swept.bounds->maximum();
        const auto bodySweep = box(low + Vec3{-.125, 0, -.125}, high + Vec3{.125, .25, .125});
        if (obstacle && bodySweep.overlaps(*obstacle))
            return {MovementStatus::refused,
                    MovementRefusal::collision,
                    MovementCoverage::wholeMovement,
                    version};
        return {MovementStatus::ready, {}, MovementCoverage::wholeMovement, version};
    }
};

struct Fixture {
    std::array<SampledMovementStep, 2> steps{
        {{apex, box({}, {1, 1, .25})}, {landing, box({1, 0, 0}, {2, 1, 0})}}};
    Host world;
    rgn_tests::TrackingResource memory;
    WorkBudget work{200};

    SampledMovementInput input() const {
        return {
            source, modelRevision, body, start, steps, MovementContact::takeoffAndLanding, 3, 4};
    }
    std::shared_ptr<const MovementModel> make() {
        auto result = makeSampledMovement(input(), bytes, work, memory);
        require(result.status == MovementStatus::ready && result.model, "trace construction");
        return std::move(result.model);
    }
    MovementPreparation prepare(const MovementModel& model, MovementRequest selected = request) {
        return prepareMovement(model, selected, world, {bytes, 0, 0}, work, memory);
    }
};

void coverage() {
    Fixture fixture;
    const auto model = fixture.make();
    fixture.steps[0].terminal.position.y = 0;
    const auto result = fixture.prepare(*model);
    require(result.candidate && result.candidate->program().cost == 3
                && result.candidate->program().priority == 4,
            "prepared candidate retains the host objective");
    WorkContext context{fixture.work, fixture.memory};
    const auto& candidate = *result.candidate;
    const auto atApex =
        sampleMovement(*model, candidate, 1, fixture.world, bytes, fixture.work, fixture.memory);
    require(atApex.status == MovementStatus::ready && atApex.sample.position == apex.position
                && atApex.sample.velocity == apex.velocity
                && atApex.sample.hostState == apex.hostState && atApex.sample.contact
                && !atApex.sample.contact->support,
            "sample keeps independent host state and survives input mutation");
    require(
        sampleMovement(*model, candidate, .5, fixture.world, bytes, fixture.work, fixture.memory)
                .status
            == MovementStatus::unsupported,
        "no invented fractional sample");
    const auto full = model->bounds(candidate, .25, 1.75, context);
    const auto second = model->bounds(candidate, 1.25, 2, context);
    const auto point = model->bounds(candidate, 1, 1, context);
    require(full.bounds && full.bounds->maximum() == Vec3{2, 1, .25} && second.bounds
                && second.bounds->minimum() == Vec3{1, 0, 0}
                && second.bounds->maximum() == Vec3{2, 1, 0} && point.bounds
                && point.bounds->minimum() == apex.position
                && point.bounds->maximum() == apex.position,
            "whole, partial and exact-knot bounds");
}

void refusals() {
    Fixture fixture;
    const auto model = fixture.make();
    fixture.world.obstacle = box({.5, .5, .3}, {.6, .6, .35});
    const auto refused = fixture.prepare(*model);
    require(!refused.candidate && refused.status == MovementStatus::refused
                && refused.refusal == MovementRefusal::collision,
            "body sweep includes the host's off-endpoint coverage");
    fixture.world.version.revision++;
    require(fixture.prepare(*model).status == MovementStatus::stale && fixture.world.checks == 1,
            "old trace cannot certify a new world");
    auto mismatched = request;
    mismatched.initial.velocity.x = .125;
    require(fixture.prepare(*model, mismatched).refusal == MovementRefusal::endpoint,
            "changed departure requires a new trace");
    mismatched = request;
    mismatched.body.value++;
    require(fixture.prepare(*model, mismatched).refusal == MovementRefusal::capability,
            "trace tied to the predicted body");
    auto invalid = fixture.input();
    invalid.contact = MovementContact::continuousSupport;
    require(makeSampledMovement(invalid, bytes, fixture.work, fixture.memory).status
                == MovementStatus::invalidInput,
            "continuous support forbids airborne knots");
    fixture.steps[0].sweep = box({}, {.5, .5, 0});
    require(makeSampledMovement(fixture.input(), bytes, fixture.work, fixture.memory).status
                == MovementStatus::invalidInput,
            "a sweep must cover both bounding observations");
}

ExecutionUpdate receipt(MovementExecution& execution,
                        const ExecutionProposal& proposal,
                        const MovementObservation& observed,
                        MovementCommandKind kind) {
    require(proposal.command && proposal.command->kind() == kind, "expected physical command");
    return execution.acknowledge(
        {owner, proposal.command->sequence(), ExecutionReceiptStatus::applied, {}, observed});
}

void authority() {
    for (const double step : {1., .5, 2.}) {
        Fixture fixture;
        const auto model = fixture.make();
        const std::array phases{MovementPhase{model, {}, request.duration, landing}};
        auto prepared = MovementSequenceBuilder()
                            .phases(phases)
                            .checks({bytes, 0, 0})
                            .limits({1, bytes, bytes})
                            .prepare({start, landing, body},
                                     fixture.world,
                                     nullptr,
                                     {44, 1},
                                     fixture.work,
                                     fixture.memory);
        require(prepared.status == MovementStatus::ready && prepared.sequence,
                "prepare through the sequence builder");
        const auto candidate = prepared.sequence->phases().front().candidate;
        MovementExecution execution(std::move(prepared.sequence),
                                    fixture.world,
                                    nullptr,
                                    {0, 0, 0, 2, bytes},
                                    {bytes, 0, 0},
                                    owner,
                                    fixture.work,
                                    fixture.memory);
        const MovementObservation free{body, source, 1, 0, start, {}},
            held{body, source, 2, 0, start, owner};
        require(receipt(execution, execution.propose(free, step), held, MovementCommandKind::begin)
                        .event
                    == ExecutionEvent::began,
                "one owner begins");
        const auto advance = execution.propose(held, step);
        if (step == .5) {
            require(!advance.command
                        && advance.update.report.problem.movement == MovementStatus::unsupported
                        && advance.update.report.phase == ExecutionPhase::needsInterruption,
                    "fractional commands refused before publication");
            continue;
        }
        const MovementObservation settled{body, source, 4, 2, landing, {}};
        if (step == 2) {
            require(advance.command && advance.command->begin() == 0 && advance.command->end() == 2
                        && advance.command->final() && !execution.propose(held, step).command
                        && !execution.arrival(),
                    "host can integrate a whole phase under one outstanding command");
            require(receipt(execution, advance, settled, MovementCommandKind::advance).event
                        == ExecutionEvent::completed,
                    "a batched phase requires a matching terminal observation");
            continue;
        }
        const MovementObservation airborne{body, source, 3, 1, apex, owner};
        require(receipt(execution, advance, airborne, MovementCommandKind::advance).event
                    == ExecutionEvent::advanced,
                "airborne tick is observed");
        auto falseSupport = airborne;
        falseSupport.state.support = MovementSupport{9};
        const auto final = execution.propose(airborne, step);
        require(final.command && final.command->begin() == 1 && final.command->end() == 2
                    && final.command->final(),
                "exactly one tick remains before release");
        require(receipt(execution, final, settled, MovementCommandKind::advance).event
                    == ExecutionEvent::completed,
                "observed reception releases authority");

        MovementExecution disagreement(model,
                                       candidate,
                                       fixture.world,
                                       {0, 0, 0, 1, bytes},
                                       owner,
                                       fixture.work,
                                       fixture.memory);
        receipt(disagreement, disagreement.propose(free, 1), held, MovementCommandKind::begin);
        require(receipt(disagreement,
                        disagreement.propose(held, 1),
                        falseSupport,
                        MovementCommandKind::advance)
                        .report.problem.issue
                    == ExecutionIssue::deviation,
                "same pose and velocity on the wrong contact does not prove an airborne effect");
    }
}

void resources() {
    Fixture fixture;
    WorkBudget shortWork(1);
    const auto input = fixture.input();
    require(makeSampledMovement(input, bytes, shortWork, fixture.memory).status
                    == MovementStatus::workLimit
                && fixture.memory.live == 0,
            "insufficient work allocates no trace");
    require(
        makeSampledMovement(input, sizeof(SampledMovementStep), fixture.work, fixture.memory).status
                == MovementStatus::memoryLimit
            && fixture.memory.live == 0,
        "short byte budget leaves no allocations");
    require(
        makeSampledMovement(input, 2 * sizeof(SampledMovementStep), fixture.work, fixture.memory)
                    .status
                == MovementStatus::memoryLimit
            && fixture.memory.live == 0,
        "quota includes model and array");
    fixture.memory.refuse = true;
    require(makeSampledMovement(input, bytes, fixture.work, fixture.memory).status
                == MovementStatus::allocationFailure,
            "upstream failure is distinct from quota");
    fixture.memory.refuse = false;
    auto model = fixture.make();
    const auto live = fixture.memory.live;
    std::weak_ptr<const MovementModel> weak = model;
    model.reset();
    require(weak.expired() && fixture.memory.live > 0 && fixture.memory.live < live,
            "trace frees its payload and leaves the weak allocation valid");
    weak.reset();
    require(fixture.memory.live == 0, "trace and all allocation owners are released");
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    try {
        const std::string_view category = argv[1];
        if (category == "coverage")
            coverage();
        else if (category == "refusals")
            refusals();
        else if (category == "authority")
            authority();
        else if (category == "resources")
            resources();
        else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
