// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "simulation/movement_descriptions.h"
#include "simulation/scene_world.h"
#include <array>
#include <cstdio>
#include <limits>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
constexpr MovementBody body{1};
constexpr SourceRevision worldRevision{21, 1};
constexpr double step = .125;
constexpr double positionTolerance = 1e-7;
constexpr std::size_t scratchBytes = 1 << 16;
constexpr PlayerBindings bindings{'Z', 'D', 'S', 'Q'};
constexpr PlayerInputSettings inputSettings{
    {0, 1, 0}, bindings, PlayerDirections::cardinalAndDiagonal, .01, 1e-12, 1e-12};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
bool near(Vec3 a, Vec3 b) {
    return (a - b).length() <= positionTolerance;
}
PlayerView view(const MovementObservation& observed, Vec3 forward) {
    return {observed.body, observed.source, observed.version, forward};
}

void directions() {
    PlanarPlayerInput input(inputSettings);
    const MovementObservation observed{body, worldRevision, 2, 0, {}, {}};
    input.publishView(view(observed, {4, 9, 0}));
    struct DirectionCase {
        Vec3 desired;
        PlayerKeys keys;
    };
    const std::array cases{
        DirectionCase{{1, 0, 0}, {'Z', {}}},
        DirectionCase{{0, 0, 1}, {{}, 'D'}},
        DirectionCase{{-1, 0, 0}, {'S', {}}},
        DirectionCase{{0, 0, -1}, {{}, 'Q'}},
        DirectionCase{{1, 0, 1}, {'Z', 'D'}},
        DirectionCase{{-1, 0, 1}, {'S', 'D'}},
        DirectionCase{{-1, 0, -1}, {'S', 'Q'}},
        DirectionCase{{1, 0, -1}, {'Z', 'Q'}},
    };
    for (const auto& [desired, keys] : cases) {
        const auto resolved = input.resolve(desired, observed);
        require(resolved.status == PlayerInputStatus::ready && resolved.keys == keys
                    && near(resolved.direction, *desired.unit()),
                "pitched view maps all eight directions without diagonal gain");
    }
    auto rotated = inputSettings;
    rotated.up = {0, 0, 10};
    rotated.bindings = {900, 77, 0, 54};
    rotated.directions = PlayerDirections::cardinal;
    PlanarPlayerInput other(rotated);
    other.publishView(view(observed, {0, 2, 3}));
    const auto tie = other.resolve({1, 1, 0}, observed);
    require(tie.status == PlayerInputStatus::ready && tie.keys == PlayerKeys{900, {}}
                && near(tie.direction, {0, 1, 0}),
            "cardinal-only ties favor forward with host tokens and declared plane");
    require(other.resolve({0, -1, 0}, observed).keys == PlayerKeys{0, {}},
            "an explicitly bound zero token remains distinct from no input");
}

void observations() {
    const MovementObservation observed{body, worldRevision, 7, 0, {}, {}};
    const Vec3 forward{1, 0, 0};
    PlanarPlayerInput input(inputSettings);
    const auto check = [&](PlayerInputStatus status, Vec3 desired) {
        const auto result = input.resolve(desired, observed);
        require(result.status == status && result.keys == PlayerKeys{}
                    && result.direction == Vec3{},
                "invalid or neutral input never selects keys");
    };
    check(PlayerInputStatus::staleView, forward);
    input.publishView(PlayerView{body, worldRevision, 6, forward});
    check(PlayerInputStatus::staleView, forward);
    input.publishView(PlayerView{body, {worldRevision.identity, 2}, observed.version, forward});
    check(PlayerInputStatus::staleView, forward);
    input.publishView(PlayerView{{2}, worldRevision, observed.version, forward});
    check(PlayerInputStatus::staleView, forward);
    input.publishView(view(observed, {0, 1, 0}));
    check(PlayerInputStatus::invalidView, forward);
    input.publishView(view(observed, {std::numeric_limits<double>::infinity(), 0, 0}));
    check(PlayerInputStatus::invalidView, forward);
    input.publishView(view(observed, forward));
    check(PlayerInputStatus::neutral, {});
    check(PlayerInputStatus::neutral, {0, 7, 0});
    check(PlayerInputStatus::invalidInput, {std::numeric_limits<double>::quiet_NaN(), 0, 0});

    auto invalid = inputSettings;
    invalid.bindings.left = invalid.bindings.forward;
    const auto refused = PlanarPlayerInput(invalid).resolve(forward, observed);
    require(refused.status == PlayerInputStatus::invalidSettings && refused.keys == PlayerKeys{},
            "ambiguous keys refuse the profile");
}

struct Fixture {
    SceneWorld world{BoxBodyWorld(body, worldRevision, {0, -8, 0}, {.25, .25, .25}, false, 0, 18),
                     {{-4, 8, -4, 4}}};
    const MovementState initial{{0, 0, 0}, {}, MovementSupport{1}, 0};
    const MovementState terminal{{2, 0, 0}, {}, MovementSupport{1}, 0};
    PlanarPlayerInput input;
    ForceHost host{world,
                   world,
                   body,
                   initial,
                   {1, 20, 0, 4, 0, 0, 0, scratchBytes, ForceConstraint::support, 0},
                   nullptr,
                   nullptr,
                   nullptr,
                   {},
                   &input};
    WorkBudget navigation{100000}, physics{100000};
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkContext physical{physics, memory};
    std::optional<MovementExecution> execution;

    explicit Fixture(PlayerInputSettings settings = inputSettings) : input(settings) {}

    MovementCommand propose() {
        const auto proposal = execution->propose(host.observe(body, physical), step);
        require(proposal.command.has_value(), "owner proposed a command");
        return *proposal.command;
    }
    ExecutionReceipt submit(const MovementCommand& command) {
        const auto receipt = host.submit(command, physical);
        execution->acknowledge(receipt);
        return receipt;
    }
    void begin() {
        const auto model =
            MovementBuilder(demonstration::walking({4, 8, 20, 4}, {1, 0, 0})).build({22, 1}).model;
        require(bool(model), "build host movement description");
        const auto prepared = prepareMovement(*model,
                                              {initial, terminal, body, 2},
                                              world,
                                              {scratchBytes, positionTolerance, positionTolerance},
                                              navigation,
                                              memory);
        require(prepared.candidate.has_value(), "prepare support trajectory");
        execution.emplace(
            model,
            *prepared.candidate,
            world,
            MovementExecutionSettings{
                positionTolerance, positionTolerance, positionTolerance, step, scratchBytes},
            SourceRevision{23, 1},
            navigation,
            memory);
        require(submit(propose()).status == ExecutionReceiptStatus::applied
                    && host.snapshot().owner,
                "existing owner begins control without applying keys");
    }
};

void observedArrival() {
    Fixture fixture;
    fixture.begin();
    struct ViewCase {
        Vec3 forward;
        PlayerKeys expected;
    };
    const std::array views{ViewCase{{1, 0, 0}, {'Z', {}}},
                           ViewCase{{0, 1, 1}, {{}, 'Q'}},
                           ViewCase{{1, 1, -1}, {'Z', 'D'}},
                           ViewCase{{-1, 0, 0}, {'S', {}}}};
    for (std::size_t tick = 0; tick < 16; ++tick) {
        const auto before = fixture.host.snapshot();
        const auto& selected = views[tick % views.size()];
        fixture.input.publishView(view(before, selected.forward));
        const auto command = fixture.propose();
        const auto receipt = fixture.submit(command);
        require(receipt.status == ExecutionReceiptStatus::applied && receipt.observation
                    && fixture.host.playerKeys() == selected.expected
                    && receipt.observation->state.position.x > before.state.position.x
                    && receipt.observation->state.position.y == 0
                    && receipt.observation->state.position.z == 0,
                "decoded keys changed with view and moved the body along the requested axis");
        const auto version = fixture.host.snapshot().version;
        const auto duplicate = fixture.host.submit(command, fixture.physical);
        require(duplicate.observation && duplicate.observation->version == version
                    && fixture.host.snapshot().version == version,
                "repeating a command reuses the receipt without applying another interval");
    }
    const auto actual = fixture.host.snapshot();
    require(fixture.execution->report().phase == ExecutionPhase::completed && !actual.owner
                && near(actual.state.position, fixture.terminal.position)
                && near(actual.state.velocity, {}) && fixture.host.physicsSteps == 16,
            "observed completion and release use the existing authority");
}

void refusals() {
    for (const bool stale : {false, true}) {
        Fixture fixture;
        fixture.begin();
        fixture.input.publishView(view(fixture.host.snapshot(), {1, 0, 0}));
        require(fixture.submit(fixture.propose()).status == ExecutionReceiptStatus::applied,
                "first interval acquires forward motion");
        const auto before = fixture.host.snapshot();
        if (!stale)
            fixture.input.publishView(view(before, {3, 0, -1}));
        const auto refused = fixture.submit(fixture.propose());
        const auto after = fixture.host.snapshot();
        const auto issue =
            stale ? ExecutionIssue::staleObservation : ExecutionIssue::movementFailure;
        require(
            refused.status == ExecutionReceiptStatus::declined && refused.problem.issue == issue
                && (stale || refused.problem.refusal == MovementRefusal::capability)
                && after.state == before.state && after.version == before.version
                && after.time == before.time && after.owner == before.owner
                && fixture.host.playerKeys() == PlayerKeys{},
            "stale camera or unrepresentable quantization clears input without physical effect");
        fixture.execution->requestInterruption();
        const auto stop = fixture.propose();
        require(stop.kind() == MovementCommandKind::interrupt
                    && fixture.submit(stop).status == ExecutionReceiptStatus::unknown,
                "existing owner retains authority through the physical stop");
        for (unsigned tick = 0; tick < 16 && fixture.host.stopping(); ++tick)
            fixture.host.safetyTick(step, fixture.physical);
        const auto receipt =
            fixture.host.reconcile(stop.execution(), stop.sequence(), fixture.physical);
        fixture.execution->acknowledge(receipt);
        const auto stopped = fixture.host.snapshot();
        require(receipt.status == ExecutionReceiptStatus::applied && !stopped.owner
                    && stopped.state.position.x > before.state.position.x
                    && stopped.state.velocity == Vec3{}
                    && fixture.host.playerKeys() == PlayerKeys{},
                "stop is physically observed and releases ownership without needing fresh view");
    }
}

void actualTrajectory() {
    auto settings = inputSettings;
    settings.maximumAxisError = .3;
    for (const bool obstacle : {false, true}) {
        Fixture fixture(settings);
        // Outside the planned straight sweep, inside the sweep induced by Z.
        if (obstacle)
            fixture.world.physics.obstacles.push_back(
                *Aabb::fromCorners({-.2, -.2, .251}, {.3, .2, .4}));
        fixture.begin();
        const auto before = fixture.host.snapshot();
        fixture.input.publishView(view(before, {4, 0, 1}));
        const auto receipt = fixture.submit(fixture.propose());
        const auto actual = fixture.host.snapshot();
        if (obstacle) {
            require(receipt.status == ExecutionReceiptStatus::declined
                        && receipt.problem.refusal == MovementRefusal::collision
                        && actual.state == before.state && actual.time == before.time
                        && actual.version == before.version && fixture.host.physicsSteps == 0
                        && fixture.host.playerKeys() == PlayerKeys{},
                    "continuous validation refuses the actual key-driven sweep before effects");
        } else {
            require(receipt.status == ExecutionReceiptStatus::applied && receipt.observation
                        && receipt.observation->state == actual.state && actual.state.position.z > 0
                        && actual.state.velocity.z > 0
                        && fixture.host.playerKeys() == PlayerKeys{'Z', {}}
                        && fixture.execution->report().problem.issue == ExecutionIssue::deviation
                        && fixture.execution->report().phase == ExecutionPhase::needsInterruption,
                    "keys drive the body and the existing owner detects deviation from its guide");
        }
    }
}
} // namespace

int main(int argc, char** argv) {
    try {
        const std::string_view category = argc == 2 ? argv[1] : "";
        if (category == "directions")
            directions();
        else if (category == "observations")
            observations();
        else if (category == "arrival")
            observedArrival();
        else if (category == "refusals")
            refusals();
        else if (category == "trajectory")
            actualTrajectory();
        else
            return 1;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
