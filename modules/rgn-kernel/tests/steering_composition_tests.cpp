// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
constexpr auto quarterTurn = std::numbers::pi / 2;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
bool near(const std::optional<Vec3>& value, Vec3 expected) {
    return value && (*value - expected).length() < 1e-11;
}
void rejected(const SteeringEvaluation& result, SteeringStatus expected) {
    require(result.status == expected && !result.velocity && !result.angularVelocity,
            "typed failure without a partial preference");
}

struct Fixture {
    SteeringRegistry registry;
    rgn_tests::TrackingResource memory;
    WorkBudget work{100000};
    MovementState body{{}, {}, {}, 0};
    SteeringEpoch epoch{{1, 1}, 2};
    SteeringTargetMotion motion{{.5, 0, .25}, {1, 1}, {2, 1}, 2, 3};
    SteeringFacingObservation facing{{0, 0, 1}, {}, epoch};
    SteeringSettings settings{10,
                              100,
                              0,
                              1,
                              3,
                              0,
                              {},
                              {},
                              SteeringRangeSettings{6, 7, 8, 2},
                              SteeringTangentialSettings{2.5},
                              SteeringFacingSettings{2, 4, 100}};
    SteeringComposition intent{
        {{9, 0, 0}, &motion},
        steeringAlgorithms::maintainRange,
        steeringAlgorithms::strafe,
        Vec3{0, 1, 0},
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &facing, Vec3{0, 1, 0}}};

    SteeringEvaluation compose(double interval = .25) {
        return registry.compose(intent, body, interval, settings, work, memory, epoch);
    }
};

void conditionalOrder() {
    Fixture f;
    const std::array conditions{
        SteeringCondition{SteeringSupportCondition::present, 2},
        SteeringCondition{SteeringSupportCondition::present},
    };
    const std::array choices{
        f.intent,
        SteeringComposition{{{9, 0, 0}}, {}, {}, {}, {}, steeringAlgorithms::seek},
        SteeringComposition{{}, {}, {}, {}, {}, steeringAlgorithms::stop},
    };
    const SteeringSelection selection{conditions, choices, conditions.size()};
    f.body.support = MovementSupport{7};
    f.body.velocity = {2, 0, 0};
    auto selected =
        f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    const auto direct = f.compose();
    require(selected.branch == 0 && selected.evaluation.status == SteeringStatus::ready
                && selected.evaluation.velocity == direct.velocity
                && selected.evaluation.angularVelocity == direct.angularVelocity
                && selected.evaluation.epoch == direct.epoch
                && selected.evaluation.statistics.work == direct.statistics.work + conditions.size()
                && selected.evaluation.statistics.peakBytes == direct.statistics.peakBytes,
            "inclusive threshold selects first match with the shared budget");
    f.body.velocity = {3, 0, 0};
    selected = f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    require(selected.branch == 1 && selected.evaluation.status == SteeringStatus::ready
                && !selected.evaluation.angularVelocity,
            "second condition receives overspeed support");
    f.body.support.reset();
    selected = f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    require(selected.branch == 2 && near(selected.evaluation.velocity, {}),
            "no matching condition selects only the explicit fallback");
}

void conditionalValidity() {
    Fixture f;
    const std::array choices{f.intent, f.intent, f.intent};
    std::array conditions{
        SteeringCondition{SteeringSupportCondition::absent},
        SteeringCondition{SteeringSupportCondition::any, -1},
    };
    const SteeringSelection selection{conditions, choices, conditions.size()};
    auto result = f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    rejected(result.evaluation, SteeringStatus::invalidInput);
    require(!result.branch && result.evaluation.statistics.work == conditions.size(),
            "invalid suffix refuses even when an earlier condition matches");
    conditions.back().maximumSpeed = 0;
    result = f.registry.compose(
        {conditions, choices, 1}, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    rejected(result.evaluation, SteeringStatus::termLimit);
    require(!result.branch && result.evaluation.statistics.work == 0, "preflight condition count");
    WorkBudget tooSmall(1);
    result = f.registry.compose(selection, f.body, .25, f.settings, tooSmall, f.memory, f.epoch);
    rejected(result.evaluation, SteeringStatus::workLimit);
    require(!result.branch && tooSmall.exhausted(), "condition work uses the caller's grant");
    f.body.velocity.x = std::numeric_limits<double>::quiet_NaN();
    result = f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    rejected(result.evaluation, SteeringStatus::invalidInput);
    require(!result.branch && result.evaluation.statistics.work == 0,
            "invalid observation cannot select");
    f.body.velocity = {};
    result = f.registry.compose({conditions, std::span{choices}.first(2), 2},
                                f.body,
                                .25,
                                f.settings,
                                f.work,
                                f.memory,
                                f.epoch);
    rejected(result.evaluation, SteeringStatus::invalidInput);
    require(!result.branch, "selection requires an explicit fallback");
}

void conditionalRefusal() {
    Fixture f;
    const std::array conditions{SteeringCondition{SteeringSupportCondition::absent}};
    std::array choices{
        SteeringComposition{{}, {}, {}, {}, {}, "test.refuse"},
        SteeringComposition{{}, {}, {}, {}, {}, "test.fallback"},
    };
    int fallbackCalls = 0;
    require(f.registry.add("test.refuse",
                           [](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                               return SteeringVelocity{SteeringStatus::undefinedDirection, {}};
                           })
                && f.registry.add("test.fallback",
                                  [&](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                                      ++fallbackCalls;
                                      return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                                  }),
            "install conditional strategies");
    const SteeringSelection selection{conditions, choices, conditions.size()};
    auto result = f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    rejected(result.evaluation, SteeringStatus::undefinedDirection);
    require(result.branch == 0 && fallbackCalls == 0, "selected refusal never falls through");
    require(f.registry.add(
                "test.reenter",
                [&](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                    const auto reentered = f.registry.compose(
                        SteeringSelection{}, f.body, .25, f.settings, f.work, f.memory, f.epoch);
                    require(!reentered.branch, "reentry never selects a branch");
                    return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                }),
            "install reentry probe");
    choices.front().linear = "test.reenter";
    result = f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    rejected(result.evaluation, SteeringStatus::invalidInput);
    require(result.branch == 0 && fallbackCalls == 0, "ignored reentry invalidates the outer call");
}

constexpr std::array guardForest{
    SteeringGuardNode{SteeringGuardKind::all, 0, 4},
    SteeringGuardNode{SteeringGuardKind::predicate, 0, 2, {SteeringSupportCondition::present}},
    SteeringGuardNode{SteeringGuardKind::negate, 0, 4},
    SteeringGuardNode{SteeringGuardKind::predicate, 2, 4, {SteeringSupportCondition::any, 1}},
    SteeringGuardNode{SteeringGuardKind::any, 4, 7},
    SteeringGuardNode{SteeringGuardKind::predicate, 4, 6, {SteeringSupportCondition::absent}},
    SteeringGuardNode{SteeringGuardKind::predicate, 4, 7, {SteeringSupportCondition::any, 0}},
};

void guardOrder() {
    Fixture f;
    const SteeringGuardProgram program{guardForest, guardForest.size(), 3};
    const auto check = [&](std::optional<MovementSupport> support,
                           double speed,
                           std::size_t branch,
                           std::uint64_t visits) {
        f.body.support = support;
        f.body.velocity = {speed, 0, 0};
        WorkBudget exact(guardForest.size() + visits);
        const auto result = selectSteeringBranch(program, 2, 2, f.body, exact);
        require(result.status == SteeringStatus::ready && result.branch == branch
                    && exact.used() == guardForest.size() + visits,
                "first matching guard, skipped operands and fallback debit exact visits");
    };
    check(MovementSupport{7}, 2, 0, 4);
    check(std::nullopt, 4, 1, 4);
    check(MovementSupport{7}, 0, 1, 7);
    check(MovementSupport{7}, 1, 2, 7);
    const std::array choices{f.intent, f.intent, f.intent};
    const auto selection = SteeringSelection{{}, choices, 2, program};
    const auto result =
        f.registry.compose(selection, f.body, .25, f.settings, f.work, f.memory, f.epoch);
    require(result.branch == 2 && result.evaluation.status == SteeringStatus::ready
                && result.evaluation.velocity == f.compose().velocity,
            "guard result routes into the existing registry evaluation");
}

void guardValidity() {
    Fixture f;
    f.body.support = MovementSupport{7};
    f.body.velocity = {2, 0, 0};
    auto nodes = guardForest;
    const SteeringGuardProgram program{nodes, nodes.size(), 3};
    const auto invalid = [&](std::size_t roots = 2) {
        const auto selected = selectSteeringBranch(program, roots, 2, f.body, f.work);
        require(selected.status == SteeringStatus::invalidInput && !selected.branch,
                "malformed guard forest refuses before publishing any choice");
    };
    nodes.back().predicate.maximumSpeed = -1;
    invalid(); // Invalid suffix, although branch zero matches.
    nodes = guardForest;
    nodes.back().parent = 6;
    invalid(); // A fake root inside an operator is not a valid back link.
    nodes = guardForest;
    nodes[1].end = nodes.size() + 1;
    invalid(); // A forged extent never indexes outside the buffer.
    nodes = guardForest;
    nodes[2].end = 3;
    invalid(); // Empty unary operand.
    nodes = guardForest;
    nodes[4].predicate.maximumSpeed = 1;
    invalid(); // Logical operators cannot carry an extra predicate.
    nodes = guardForest;
    invalid(1);
    const std::array choices{f.intent, f.intent, f.intent};
    const std::array simple{SteeringCondition{SteeringSupportCondition::present}};
    require(
        selectSteeringBranch(SteeringSelection{simple, choices, 2, program}, f.body, f.work).status
            == SteeringStatus::invalidInput,
        "cannot supply both selection representations");
}

void guardResources() {
    Fixture f;
    const auto expect = [&](SteeringGuardProgram program,
                            std::size_t branches,
                            std::uint64_t limit,
                            SteeringStatus status,
                            std::uint64_t used) {
        WorkBudget work(limit);
        const auto result = selectSteeringBranch(program, 2, branches, f.body, work);
        require(result.status == status && !result.branch && work.used() == used,
                "guard resource bounds never select the fallback on exhaustion");
    };
    expect({guardForest, 7, 3}, 1, 100, SteeringStatus::termLimit, 0);
    expect({guardForest, 6, 3}, 2, 100, SteeringStatus::termLimit, 0);
    expect({guardForest, 7, 2}, 2, 100, SteeringStatus::termLimit, 7);
    expect({guardForest, 7, 3}, 2, 6, SteeringStatus::workLimit, 0);
    expect({guardForest, 7, 3}, 2, 10, SteeringStatus::workLimit, 10);

    constexpr std::size_t count = 8192;
    std::vector<SteeringGuardNode> deep(count);
    for (std::size_t index = 0; index < count; ++index)
        deep[index] = {SteeringGuardKind::negate, index ? index - 1 : 0, count};
    deep.back() = {
        SteeringGuardKind::predicate, count - 2, count, {SteeringSupportCondition::absent}};
    WorkBudget work(2 * count);
    const auto selected = selectSteeringBranch({deep, count, count}, 1, 1, f.body, work);
    require(selected.status == SteeringStatus::ready && selected.branch == 1
                && work.used() == 2 * count,
            "deep validated guard evaluates with no recursion or scratch");
}

void axes() {
    Fixture f;
    const auto facing = f.intent.facing;
    f.intent.facing.reset();
    f.intent.tangential.reset();
    auto result = f.compose();
    require(near(result.velocity, {1.5, 0, .25}) && !result.angularVelocity,
            "radial correction reuses the existing range and target drift");
    f.intent.radial.reset();
    f.intent.tangential = steeringAlgorithms::strafe;
    result = f.compose();
    require(near(result.velocity, {.5, 0, -2.25}) && !result.angularVelocity,
            "tangential-only control is relative to the moving target");
    f.settings.tangential->speed = -2.5;
    require(near(f.compose().velocity, {.5, 0, 2.75}), "signed speed reverses the tangent");
    f.intent.tangentNormal = Vec3{0, 0, 2};
    require(near(f.compose().velocity, {.5, -2.5, .25}), "arbitrary oriented plane");
    f.intent.tangential.reset();
    f.intent.facing = facing;
    result = f.compose();
    require(!result.velocity && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "planar facing leaves translation unselected");
    f.intent.facing->planeNormal.reset();
    f.intent.facing->target = SteeringTarget{{0, 5, 0}};
    require(near(f.compose().angularVelocity, {-quarterTurn / 2, 0, 0}),
            "spatial facing can select an independent elevated target");
}

void linearBase() {
    Fixture f;
    f.intent.linear = steeringAlgorithms::seek;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.radial.reset();
    f.intent.tangential.reset();
    const auto value = f.compose();
    require(near(value.velocity, {10, 0, 0})
                && near(value.angularVelocity, {0, quarterTurn / 2, 0}),
            "the linear preference composes with the independent angular axis");
}

void composition() {
    Fixture f;
    const Vec3 expected{1.5, 0, -2.25};
    auto value = f.compose();
    require(value.status == SteeringStatus::ready && near(value.velocity, expected)
                && near(value.angularVelocity, {0, quarterTurn / 2, 0}),
            "range, strafe and aim are simultaneous with exactly one target drift");
    f.settings.maximumSpeed = 1;
    f.settings.facing->maximumAngularSpeed = .5;
    value = f.compose();
    require(near(value.velocity, *expected.unit()) && near(value.angularVelocity, {0, .5, 0}),
            "one combined linear bound and independent angular speed bound");
    f.body.velocity = {10, 0, 0};
    f.facing.angularVelocity = {0, 10, 0};
    f.settings.maximumAcceleration = 2;
    f.settings.facing->maximumAngularAcceleration = 2;
    const auto delta = *expected.unit() - f.body.velocity;
    value = f.compose();
    require(near(value.velocity, f.body.velocity + *delta.unit() * .5)
                && near(value.angularVelocity, {0, 9.5, 0}),
            "both acceleration bounds take precedence over unreachable speed caps");
    f.intent.radial = steeringAlgorithms::maintainBand;
    f.intent.target.position = {7, 0, 0};
    f.body.velocity = {};
    f.settings.maximumAcceleration = 100;
    f.settings.maximumSpeed = 10;
    require(near(f.compose().velocity, {.5, 0, -2.25}),
            "inside the band only the tangent corrects");
}

void validity() {
    Fixture f;
    f.intent.radial = steeringAlgorithms::faceTarget;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    const std::array terms{SteeringTerm{steeringAlgorithms::strafe, {9, 0, 0}, 1}};
    rejected(f.registry.evaluate(terms, f.body, .25, f.settings, f.work, f.memory),
             SteeringStatus::incompatibleAxis);
    f.intent.radial = steeringAlgorithms::maintainRange;
    f.intent.tangentNormal.reset();
    rejected(f.compose(), SteeringStatus::missingPlane);
    f.intent.tangentNormal = Vec3{};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.tangentNormal = Vec3{0, 1, 0};
    f.intent.facing->observed = nullptr;
    rejected(f.compose(), SteeringStatus::missingFacingObservation);
    f.intent.facing->observed = &f.facing;
    ++f.facing.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    f.facing.epoch = f.epoch;
    --f.facing.epoch.time;
    rejected(f.compose(), SteeringStatus::staleFacing);
    f.facing.epoch = f.epoch;
    ++f.epoch.time;
    ++f.facing.epoch.time;
    f.motion.validUntil = 2;
    rejected(f.compose(), SteeringStatus::staleTarget);

    f.intent.target = {{1, 0, 0}};
    f.intent.radial.reset();
    f.intent.tangential.reset();
    f.facing.forward = {-1, 0, 0};
    require(near(f.compose().angularVelocity, {0, quarterTurn, 0}),
            "planar half-turn follows the explicit normal");
    f.intent.facing->planeNormal.reset();
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.facing->reversalAxis = Vec3{0, 2, 0};
    require(near(f.compose().angularVelocity, {0, quarterTurn, 0}),
            "spatial half-turn has a caller-provided axis");
    f.intent.facing->reversalAxis = Vec3{-1, 0, 0};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.facing->reversalAxis.reset();
    f.intent.target.position = {};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.facing.reset();
    f.intent.tangential = steeringAlgorithms::strafe;
    f.intent.target.position = {0, 2, 0};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.settings.tangential->speed = 0;
    require(near(f.compose().velocity, {}), "zero tangent has literal effect at a singularity");
}

void configuration() {
    Fixture f;
    f.settings.plane = SteeringPlaneSettings{4};
    const NavigationSettings common{std::string(searchAlgorithms::aStar),
                                    {64, 64, 65536},
                                    {65536, 1e-7, 1e-7},
                                    {4, 65536, 65536},
                                    {1e-6, 1e-6, 1e-6, .125, 65536},
                                    65536,
                                    {},
                                    f.settings};
    NavigationOverrides profile;
    profile.steering = f.settings;
    profile.steering->tangential->speed = -3;
    profile.steering->facing->maximumAngularSpeed = .25;
    profile.steering->plane->responseTime = 2;
    profile.steering->maximumTerms = 4;
    f.intent.normal =
        SteeringPlaneRequest{steeringAlgorithms::maintainPlane, {{}, {0, 1, 0}, 2, f.epoch}};
    auto resolver = NavigationConfigurationBuilder()
                        .common(common, {3, 1})
                        .profile(profile, {4, 1})
                        .requestPolicy({});
    const auto configured = resolver.resolve({5, 1}, 256);
    require(configured.configuration.has_value()
                && configured.configuration->origins().steering == ConfigurationOrigin::profile,
            "resolved multi-axis parameters preserve profile provenance");
    const auto before = f.body;
    const auto value =
        NavigationBuilder()
            .configuration(*configured.configuration)
            .composeSteering(f.registry, f.intent, f.body, .25, f.work, f.memory, f.epoch);
    require(near(value.velocity, {1.5, 1, 3.25}) && near(value.angularVelocity, {0, .25, 0})
                && value.configuration == SourceRevision{5, 1} && f.body == before,
            "high-level builder uses resolved bounds without effects");
    profile.steering->facing->maximumAngularAcceleration = -1;
    require(resolver.profile(profile, {4, 2}).resolve({5, 2}, 256).status
                == ConfigurationStatus::invalidSettings,
            "invalid angular limits are rejected by the configuration resolver");
    profile.steering->facing->maximumAngularAcceleration = 100;
    profile.steering->plane->responseTime = -1;
    require(resolver.profile(profile, {4, 3}).resolve({5, 3}, 256).status
                == ConfigurationStatus::invalidSettings,
            "invalid normal response is rejected by the configuration resolver");
}

void resources() {
    Fixture f;
    const auto ready = f.compose();
    require(ready.status == SteeringStatus::ready && ready.statistics.peakBytes == 0
                && ready.statistics.work > 0 && f.memory.allocations == 0,
            "built-in composition has constant scratch and no allocations");
    std::printf("steering axes work=%llu peak_bytes=%zu\n",
                static_cast<unsigned long long>(ready.statistics.work),
                ready.statistics.peakBytes);
    f.settings.maximumTerms = 2;
    rejected(f.compose(), SteeringStatus::termLimit);
    f.settings.maximumTerms = 3;
    WorkBudget tiny(ready.statistics.work - 1);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, tiny, f.memory, f.epoch),
             SteeringStatus::workLimit);
    require(f.registry.add(
                "test.allocate",
                [](const SteeringInput&, const SteeringSettings&, WorkContext& work) {
                    std::pmr::vector<int> bytes(&work.memory);
                    bytes.resize(16);
                    return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                },
                {},
                SteeringAxis::angular),
            "extensions select a typed angular role");
    f.intent.facing->strategy = "test.allocate";
    rejected(f.compose(), SteeringStatus::memoryLimit);
    struct RetiringScratch final : std::pmr::memory_resource {
        explicit RetiringScratch(Fixture& fixture) : fixture(fixture) {}
        Fixture& fixture;
        bool retired{};
        void* do_allocate(std::size_t bytes, std::size_t alignment) override {
            return fixture.memory.allocate(bytes, alignment);
        }
        void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
            retired = true;
            (void)fixture.compose();
            fixture.memory.deallocate(pointer, bytes, alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return this == &other;
        }
    } retirement(f);
    f.settings.maximumScratchBytes = 8192;
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, f.work, retirement, f.epoch),
             SteeringStatus::invalidInput);
    require(retirement.retired, "arena retirement exercised the guarded upstream callback");
    require(f.registry.add(
                "test.reenter",
                [&](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                    (void)f.compose();
                    return SteeringVelocity{SteeringStatus::ready, Vec3{}};
                },
                {},
                SteeringAxis::angular),
            "register the isolated reentry test");
    f.intent.facing->strategy = "test.reenter";
    rejected(f.compose(), SteeringStatus::invalidInput);
    require(f.memory.live == 0, "temporary callback state does not escape");
}

void selectVelocityFacing(Fixture& f) {
    f.intent.radial.reset();
    f.intent.tangential.reset();
    f.intent.target = {};
    f.intent.facing->strategy = steeringAlgorithms::faceVelocity;
}

void velocityHeading() {
    Fixture f;
    selectVelocityFacing(f);
    f.body.velocity = {3, 7, 0};
    f.body.position = {-1e308, 0, 0};
    f.intent.target.position = {1e308, 0, 0};
    auto value = f.compose();
    require(!value.velocity && near(value.angularVelocity, {0, quarterTurn / 2, 0}),
            "planar heading uses projected velocity, independent of the position offset");
    f.body.velocity = {std::numeric_limits<double>::denorm_min(), 0, 0};
    require(near(f.compose().angularVelocity, {0, quarterTurn / 2, 0}),
            "a nonzero representable speed has a direction without an implicit threshold");
    f.intent.facing->planeNormal.reset();
    f.body.velocity = {0, 1, 0};
    require(near(f.compose().angularVelocity, {-quarterTurn / 2, 0, 0}),
            "spatial heading follows a vertical velocity");
    f.body.velocity = {0, 0, -2};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.facing->reversalAxis = Vec3{1, 0, 0};
    require(near(f.compose().angularVelocity, {quarterTurn, 0, 0}),
            "reverse motion selects the signed spatial half-turn axis");
    f.intent.facing->reversalAxis.reset();
    f.intent.facing->planeNormal = Vec3{0, 1, 0};
    require(near(f.compose().angularVelocity, {0, quarterTurn, 0}),
            "the plane normal defines the signed half-turn");

    f.settings.facing->maximumAngularAcceleration = 2;
    f.facing.angularVelocity = {0, 1, 0};
    for (const auto velocity : {Vec3{}, Vec3{0, 2, 0}}) {
        f.body.velocity = velocity;
        const auto braking = f.compose();
        require(!braking.velocity && near(braking.angularVelocity, {0, .5, 0}),
                "zero and normal-only velocities brake rotation within the configured ramp");
    }
    f.facing.angularVelocity = {};
    f.body.velocity = {3, 0, 0};
    require(near(f.compose().angularVelocity, {0, .5, 0}), "fresh velocity resumes aiming");
}

void velocityValidity() {
    Fixture f;
    selectVelocityFacing(f);
    f.body.velocity = {1, 0, 0};
    f.facing.epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleFacing);
    f.facing.epoch = f.epoch;
    ++f.facing.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    f.facing.epoch = f.epoch;
    f.facing.forward = {};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.facing.forward = {0, 0, 1};
    rejected(f.compose(4), SteeringStatus::incompatibleInterval);
    WorkBudget insufficient(2);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto result = f.compose();
    require(result.status == SteeringStatus::ready && result.statistics.work == 3
                && result.statistics.peakBytes == 0,
            "one angular strategy consumes three credits and zero scratch");
    require(f.registry.contains(steeringAlgorithms::faceVelocity, SteeringAxis::angular)
                && !f.registry.contains(steeringAlgorithms::faceVelocity, SteeringAxis::linear),
            "velocity facing is an angular strategy");
}

void lookAheadHeading() {
    Fixture f;
    selectVelocityFacing(f);
    f.intent.facing->strategy = steeringAlgorithms::lookAhead;
    f.settings.prediction = SteeringPredictionSettings{.5};
    f.body.velocity = {-1, 0, 0};
    SteeringDisplacementPrediction forecast{{.1, 3, 0}, .375, f.epoch};
    f.intent.facing->prediction = &forecast;
    const auto predicted = f.compose();
    require(!predicted.velocity && near(predicted.angularVelocity, {0, quarterTurn / 2, 0}),
            "predicted turn can oppose the current projected velocity");
    f.intent.facing->strategy = steeringAlgorithms::faceVelocity;
    require(near(f.compose().angularVelocity, {0, -quarterTurn / 2, 0}),
            "observed velocity selects the other direction");
    f.intent.facing->strategy = steeringAlgorithms::lookAhead;
    f.intent.facing->planeNormal.reset();
    forecast.displacement = {0, 2, 0};
    require(near(f.compose().angularVelocity, {-quarterTurn / 2, 0, 0}),
            "spatial forecast follows a vertical displacement");
    f.intent.facing->planeNormal = Vec3{0, 1, 0};
    f.settings.facing->maximumAngularAcceleration = 2;
    f.facing.angularVelocity = {0, 1, 0};
    for (const auto displacement : {Vec3{0, 2, 0}, Vec3{}}) {
        forecast.displacement = displacement;
        const auto braked = f.compose();
        require(!braked.velocity && near(braked.angularVelocity, {0, .5, 0}),
                "forecast without a direction brakes at the configured acceleration");
    }
}

void lookAheadValidity() {
    Fixture f;
    selectVelocityFacing(f);
    f.intent.facing->strategy = steeringAlgorithms::lookAhead;
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.prediction = SteeringPredictionSettings{.5};
    rejected(f.compose(), SteeringStatus::missingDisplacementPrediction);
    SteeringDisplacementPrediction forecast{{1, 0, 0}, .5, f.epoch};
    f.intent.facing->prediction = &forecast;
    forecast.epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleDisplacementPrediction);
    forecast.epoch = f.epoch;
    ++forecast.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    forecast.epoch = f.epoch;
    forecast.horizon = 0;
    rejected(f.compose(), SteeringStatus::invalidInput);
    forecast.horizon = .75;
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    forecast.horizon = .5;
    forecast.displacement.x = std::numeric_limits<double>::infinity();
    rejected(f.compose(), SteeringStatus::invalidInput);
    forecast.displacement = {1, 0, 0};
    WorkBudget insufficient(2);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto result = f.compose();
    require(result.status == SteeringStatus::ready && result.statistics.work == 3
                && result.statistics.peakBytes == 0,
            "forecast at the limit needs only the normal three registry credits");
}

void selectAttitude(Fixture& f, const SteeringFacingObservation& target) {
    f.intent = {
        {{}}, {}, {}, {}, SteeringFacingRequest{steeringAlgorithms::matchAttitude, &f.facing}};
    f.intent.facing->attitudeTarget = &target;
    f.facing = {{1, 0, 0}, {}, f.epoch, Vec3{0, 0, 1}};
}

void relativePose() {
    Fixture f;
    const SteeringFrameObservation reference{
        {4, 5, 6}, {0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0, 0, .5}, f.epoch, {2, 1}};
    auto resolved =
        resolveSteeringPose(reference, {{2, 0, 0}, {1, 0, 0}, {0, -1, 0}}, f.epoch, f.work);
    require(resolved.status == SteeringStatus::ready && resolved.target,
            "resolve offset and local roll in the same frame");
    auto& target = *resolved.target;
    require(target.translation.position == Vec3{4, 7, 6}
                && target.translation.motion->velocity == Vec3{}
                && target.attitude.forward == Vec3{0, 1, 0}
                && target.attitude.upHint == Vec3{1, 0, 0},
            "compose translation, lever-arm velocity and complete orientation");
    selectAttitude(f, target.attitude);
    f.facing.forward = {0, 1, 0};
    require(near(f.compose().angularVelocity, {0, quarterTurn / 2, .5}),
            "a pure roll error is visible even with matching headings");
    f.facing.upHint = target.attitude.upHint;
    require(near(f.compose().angularVelocity, {0, 0, .5}),
            "aligned attitudes still follow the reference angular velocity");

    f.facing = {{1, 0, 0}, {}, f.epoch, Vec3{0, 0, 1}};
    target.attitude = {{-1, 0, 0}, {}, f.epoch, Vec3{0, 0, 1}};
    require(near(f.compose().angularVelocity, {0, 0, quarterTurn}),
            "an exact half turn has a deterministic nonzero axis");
    target.attitude = {{1, 0, 0}, {}, f.epoch, Vec3{0, 0, -1}};
    require(near(f.compose().angularVelocity, {quarterTurn, 0, 0}),
            "a half turn around the forward axis preserves the roll correction");
    target.attitude = {{0, 1, 0}, {}, f.epoch, Vec3{1, 0, 0}};
    const auto diagonal = std::numbers::pi / (3 * std::sqrt(3.));
    require(near(f.compose().angularVelocity, {diagonal, diagonal, diagonal}),
            "an oblique axis uses the shortest rotation in world coordinates");
    const auto angle = std::numbers::pi - 1e-8;
    target.attitude.forward = {std::cos(angle), -std::sin(angle), 0};
    target.attitude.upHint = Vec3{0, 0, 1};
    require(near(f.compose().angularVelocity, {0, 0, -angle / 2}),
            "a near half turn keeps its shortest direction");
    f.settings.facing->maximumAngularAcceleration = 1;
    require(near(f.compose().angularVelocity, {0, 0, -.25}),
            "attitude uses the same angular acceleration limiter");
}

void selectPlane(Fixture& f, Vec3 origin, Vec3 normal, double distance) {
    f.intent = {};
    f.settings.plane = SteeringPlaneSettings{2};
    f.intent.normal = SteeringPlaneRequest{steeringAlgorithms::maintainPlane,
                                           {origin, normal, distance, f.epoch}};
}

void planeDistance() {
    Fixture f;
    const Vec3 origin{10, 20, 30};
    const Vec3 axis{0, .6, .8};
    selectPlane(f, origin, {0, 3, 4}, 2);
    f.body.velocity = {1, 0, 0};
    f.body.position = origin + Vec3{8, 0, 0} + axis * 4;
    require(near(f.compose().velocity, f.body.velocity - axis),
            "above the consigne on an oblique translated plane, keep the tangent");
    f.body.position = origin + Vec3{-3, 0, 0};
    require(near(f.compose().velocity, f.body.velocity + axis), "correct from the other side");
    f.intent.normal->target.normal = {0, -3, -4};
    f.intent.normal->target.signedDistance = -2;
    require(near(f.compose().velocity, f.body.velocity + axis),
            "reversing both signs keeps the physical target");
    f.body.position = origin + axis * 2;
    f.body.velocity = Vec3{1, 0, 0} + axis;
    require(near(f.compose().velocity, {1, 0, 0}), "at the consigne, brake the normal speed");
    f.settings.maximumAcceleration = 1;
    require(near(f.compose().velocity, Vec3{1, 0, 0} + axis * .75),
            "normal braking obeys the shared acceleration limit");
}

void planeComposition() {
    Fixture f;
    selectPlane(f, {}, {0, 1, 0}, 2);
    f.intent.target = {{3, 4, 0}};
    f.intent.linear = steeringAlgorithms::seek;
    f.intent.tangential = steeringAlgorithms::strafe;
    f.intent.tangentNormal = Vec3{0, 1, 0};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    rejected(f.compose(), SteeringStatus::termLimit);
    f.settings.maximumTerms = 4;
    const auto combined = f.compose();
    require(near(combined.velocity, {6, 1, -2.5})
                && near(combined.angularVelocity, {0, quarterTurn / 2, 0}),
            "normal replaces the linear normal component, leaving the other axes");
    f.settings.maximumSpeed = 2;
    const Vec3 desired{1.2, 1, -2.5};
    require(near(f.compose().velocity, *desired.unit() * 2),
            "speed limit applies once to the combined velocity");
    f.intent.normal->strategy = steeringAlgorithms::seek;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
}

void planeValidity() {
    Fixture f;
    selectPlane(f, {}, {0, 1, 0}, 1);
    auto& target = f.intent.normal->target;
    require(f.registry.contains(steeringAlgorithms::maintainPlane, SteeringAxis::normal),
            "maintain-plane is registered on the normal axis");
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, f.work, f.memory),
             SteeringStatus::invalidInput);
    target.normal = {};
    rejected(f.compose(), SteeringStatus::invalidInput);
    target.normal = {0, 1, 0};
    target.signedDistance = std::numeric_limits<double>::infinity();
    rejected(f.compose(), SteeringStatus::invalidInput);
    target.signedDistance = 1;
    ++target.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    target.epoch = f.epoch;
    target.epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    target.epoch = f.epoch;
    f.settings.plane.reset();
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.plane = SteeringPlaneSettings{0};
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.plane = SteeringPlaneSettings{.125};
    rejected(f.compose(), SteeringStatus::incompatibleInterval);
    f.settings.plane = SteeringPlaneSettings{2};
    WorkBudget insufficient(2);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto value = f.compose();
    require(value.status == SteeringStatus::ready && value.statistics.work == 3
                && value.statistics.peakBytes == 0,
            "one normal term uses only registry credits and no scratch allocation");
    target.origin.y = -std::numeric_limits<double>::max();
    f.body.position.y = std::numeric_limits<double>::max();
    rejected(f.compose(), SteeringStatus::numericRange);
}

void selectDrive(Fixture& f, std::string_view key, SteeringDriveTarget target) {
    f.intent = {};
    f.intent.drive = SteeringDriveRequest{key, target, f.epoch};
}

void driveInput() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::moveDirection, SteeringDirectionTarget{{-3, 4, 0}, 5});
    f.body.position = {4, -8, 16};
    require(near(f.compose().velocity, {-3, 4, 0}),
            "direction magnitude and body position are irrelevant");
    auto& direction = std::get<SteeringDirectionTarget>(f.intent.drive->target).direction;
    direction = direction * 2;
    require(near(f.compose().velocity, {-3, 4, 0}), "rescaling a direction preserves its speed");
    selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{-3, 4, 0}});
    require(near(f.compose().velocity, {-3, 4, 0}), "the explicit velocity retains all components");
    f.settings.maximumSpeed = 2.5;
    require(near(f.compose().velocity, {-1.5, 2, 0}), "profile speed bounds the direct setpoint");
    f.body.velocity = {2, 0, 0};
    f.settings.maximumAcceleration = 4;
    selectDrive(f, steeringAlgorithms::moveDirection, SteeringDirectionTarget{{}, 0});
    require(near(f.compose().velocity, {1, 0, 0}), "zero speed asks for bounded braking");
    selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{}});
    require(near(f.compose().velocity, {1, 0, 0}),
            "zero velocity asks for the same bounded braking");
}

void driveComposition() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{2, 3, 0}});
    f.intent.target = {{4, 0, 0}};
    f.intent.tangential = steeringAlgorithms::strafe;
    f.intent.tangentNormal = Vec3{0, 1, 0};
    f.intent.normal =
        SteeringPlaneRequest{steeringAlgorithms::maintainPlane, {{}, {0, 1, 0}, 2, f.epoch}};
    f.settings.plane = SteeringPlaneSettings{2};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    rejected(f.compose(), SteeringStatus::termLimit);
    f.settings.maximumTerms = 4;
    const auto composed = f.compose();
    require(near(composed.velocity, {2, 1, -2.5})
                && near(composed.angularVelocity, {0, quarterTurn / 2, 0}),
            "direct translation composes with the normal, tangent and facing");
    require(f.registry.add(
                "test.double-drive",
                [](const SteeringInput& input, const SteeringSettings&, WorkContext&) {
                    if (const auto* target = std::get_if<SteeringVelocityTarget>(input.drive))
                        return SteeringVelocity{SteeringStatus::ready, target->velocity * 2};
                    return SteeringVelocity{SteeringStatus::invalidInput, {}};
                },
                {},
                SteeringAxis::drive),
            "an extension can substitute a direct strategy");
    f.intent.drive->strategy = "test.double-drive";
    require(near(f.compose().velocity, {4, 1, -2.5}), "the replacement uses the same composition");
}

void driveValidity() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::moveDirection, SteeringDirectionTarget{{}, 1});
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.drive->target = SteeringDirectionTarget{{1, 0, 0}, -1};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->target = SteeringVelocityTarget{{1, 0, 0}};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->strategy = steeringAlgorithms::moveVelocity;
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, f.work, f.memory),
             SteeringStatus::invalidInput);
    ++f.intent.drive->epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    f.intent.drive->epoch = f.epoch;
    f.intent.drive->epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.intent.drive->epoch = f.epoch;
    f.intent.drive->target =
        SteeringVelocityTarget{{std::numeric_limits<double>::infinity(), 0, 0}};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->target = SteeringVelocityTarget{{1, 0, 0}};
    f.intent.linear = steeringAlgorithms::seek;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.linear.reset();
    f.intent.drive->strategy = steeringAlgorithms::seek;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    f.intent.drive->strategy = steeringAlgorithms::moveVelocity;
    WorkBudget insufficient(2);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto result = f.compose();
    require(result.status == SteeringStatus::ready && result.statistics.work == 3
                && result.statistics.peakBytes == 0,
            "direct setpoint adds no allocation to the registry");
}

void accelerationInput() {
    Fixture f;
    f.body.velocity = {1, -2, 3};
    selectDrive(f, steeringAlgorithms::matchAcceleration, SteeringAccelerationTarget{{2, 4, -2}});
    require(near(f.compose(.5).velocity, {2, 0, 2})
                && near(f.compose(.25).velocity, {1.5, -1, 2.5}),
            "signed acceleration integrates from the observed speed over the supplied interval");
    selectDrive(
        f, steeringAlgorithms::accelerate, SteeringDirectedAccelerationTarget{{-3, 4, 0}, 5});
    require(near(f.compose(.5).velocity, {-.5, 0, 3}),
            "directed acceleration normalizes the axis before integration");
    f.intent.drive->target = SteeringDirectedAccelerationTarget{{}, 0};
    require(near(f.compose().velocity, f.body.velocity),
            "zero directed acceleration retains speed");
    selectDrive(f, steeringAlgorithms::matchAcceleration, SteeringAccelerationTarget{{}});
    require(near(f.compose().velocity, f.body.velocity), "zero vector acceleration retains speed");
    f.settings.maximumSpeed = 1;
    require(near(f.compose().velocity, *f.body.velocity.unit()),
            "zero acceleration still respects the profile speed ceiling");
}

void accelerationComposition() {
    Fixture f;
    f.body.velocity = {1, 1, 0};
    selectDrive(f, steeringAlgorithms::matchAcceleration, SteeringAccelerationTarget{{4, 8, 0}});
    f.intent.target = {{4, 0, 0}};
    f.intent.tangential = steeringAlgorithms::strafe;
    f.intent.tangentNormal = Vec3{0, 1, 0};
    f.intent.normal =
        SteeringPlaneRequest{steeringAlgorithms::maintainPlane, {{}, {0, 1, 0}, 2, f.epoch}};
    f.settings.plane = SteeringPlaneSettings{2};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    f.settings.maximumTerms = 4;
    const Vec3 desired{2, 1, -2.5};
    const auto result = f.compose();
    require(near(result.velocity, desired) && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "the integrated base shares composition with tangent, normal and orientation");
    f.settings.maximumAcceleration = 4;
    require(near(f.compose().velocity, f.body.velocity + *(desired - f.body.velocity).unit()),
            "the acceleration budget bounds the composed velocity change");
    f.settings.maximumAcceleration = 100;
    f.settings.maximumSpeed = 2;
    require(near(f.compose().velocity, *desired.unit() * 2),
            "the speed ceiling applies to the composed preference");
}

void accelerationValidity() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::accelerate, SteeringDirectedAccelerationTarget{{}, 1});
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.drive->target = SteeringDirectedAccelerationTarget{{1, 0, 0}, -1};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->target = SteeringAccelerationTarget{{1, 0, 0}};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->strategy = steeringAlgorithms::matchAcceleration;
    f.intent.drive->epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.intent.drive->epoch = f.epoch;
    f.intent.drive->target =
        SteeringAccelerationTarget{{std::numeric_limits<double>::infinity(), 0, 0}};
    rejected(f.compose(), SteeringStatus::invalidInput);
    const auto largest = std::numeric_limits<double>::max();
    f.intent.drive->target = SteeringAccelerationTarget{{largest, 0, 0}};
    rejected(f.compose(2), SteeringStatus::numericRange);
    const auto settings = f.settings;
    f.body.velocity = {-largest, 0, 0};
    f.settings.maximumSpeed = 0;
    f.settings.maximumAcceleration = largest / 2;
    require(near(f.compose(2).velocity, {}), "a finite fused sum survives the overflowing product");
    f.settings.maximumAcceleration = 1;
    rejected(f.compose(4), SteeringStatus::numericRange);
    f.body.velocity = {};
    f.settings = settings;
    f.intent.drive->target = SteeringAccelerationTarget{{1, 0, 0}};
    WorkBudget insufficient(2);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto result = f.compose();
    require(result.status == SteeringStatus::ready && result.statistics.work == 3
                && result.statistics.peakBytes == 0,
            "integrating an acceleration uses the ordinary registry credits and no scratch");
}

void brakeInput() {
    Fixture f;
    f.body.velocity = {3, 4, 0};
    selectDrive(f, steeringAlgorithms::brake, SteeringBrakeTarget{4});
    require(near(f.compose(.5).velocity, {1.8, 2.4, 0}),
            "the requested rate reduces speed while preserving its direction");
    require(near(f.compose(2).velocity, {}), "a long interval saturates at rest");
    f.intent.drive->target = SteeringBrakeTarget{std::numeric_limits<double>::max()};
    require(near(f.compose(2).velocity, {}), "an overflowing reduction still saturates at rest");
    f.intent.drive->target = SteeringBrakeTarget{0};
    require(near(f.compose().velocity, f.body.velocity), "zero requested braking keeps the base");
    f.body.velocity = {-3, -4, 0};
    f.intent.drive->target = SteeringBrakeTarget{4};
    require(near(f.compose(.5).velocity, {-1.8, -2.4, 0}),
            "braking also preserves a negative direction");
    f.body.velocity = {};
    require(near(f.compose().velocity, {}), "a resting body remains at rest");
    f.body.velocity = {3, 4, 0};
    f.intent.drive.reset();
    f.intent.linear = steeringAlgorithms::stop;
    require(near(f.compose(.5).velocity, {}),
            "stop requests zero without a separate deceleration rate");
}

void brakeComposition() {
    Fixture f;
    f.body.velocity = {4, 0, 0};
    selectDrive(f, steeringAlgorithms::brake, SteeringBrakeTarget{8});
    f.settings.maximumAcceleration = 4;
    require(near(f.compose().velocity, {3, 0, 0}), "the profile bounds the change due to braking");
    f.settings.maximumAcceleration = 100;
    f.settings.maximumSpeed = 1;
    f.intent.drive->target = SteeringBrakeTarget{0};
    require(near(f.compose().velocity, {1, 0, 0}),
            "the speed ceiling also applies to zero braking");
    f.settings.maximumSpeed = 10;
    f.settings.maximumTerms = 4;
    f.settings.plane = SteeringPlaneSettings{2};
    f.intent.drive->target = SteeringBrakeTarget{4};
    f.intent.target = {{4, 0, 0}};
    f.intent.tangential = steeringAlgorithms::strafe;
    f.intent.tangentNormal = Vec3{0, 1, 0};
    f.intent.normal =
        SteeringPlaneRequest{steeringAlgorithms::maintainPlane, {{}, {0, 1, 0}, 2, f.epoch}};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    const auto result = f.compose();
    require(near(result.velocity, {3, 1, -2.5})
                && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "braking supplies the base while the other axes keep their roles");
}

void brakeValidity() {
    Fixture f;
    f.body.velocity = {2, 0, 0};
    selectDrive(f, steeringAlgorithms::brake, SteeringBrakeTarget{-1});
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->target = SteeringBrakeTarget{std::numeric_limits<double>::infinity()};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->target = SteeringVelocityTarget{{}};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->target = SteeringBrakeTarget{2};
    f.intent.drive->epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.intent.drive->epoch = f.epoch;
    WorkBudget insufficient(2);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto result = f.compose();
    require(result.status == SteeringStatus::ready && result.statistics.work == 3
                && result.statistics.peakBytes == 0,
            "the brake uses the ordinary registry credits and no scratch allocation");
}

void coastComposition() {
    Fixture f;
    f.body.velocity = {2, 0, 0};
    selectDrive(f, steeringAlgorithms::coast, SteeringCoastTarget{});
    const auto passive = f.compose();
    require(passive.status == SteeringStatus::ready && passive.passiveTranslation
                && !passive.velocity && !passive.angularVelocity && passive.statistics.work == 2
                && passive.statistics.peakBytes == 0,
            "coasting selects passive translation without inventing a velocity");
    f.intent.target = {{4, 0, 0}};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    const auto oriented = f.compose();
    require(oriented.passiveTranslation && !oriented.velocity
                && near(oriented.angularVelocity, {0, quarterTurn / 2, 0}),
            "an independent angular preference can accompany passive translation");
    unsigned validations{}, calculations{};
    require(f.registry.add(
                "test.correct-translation",
                [&](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                    ++calculations;
                    return SteeringVelocity{SteeringStatus::ready, Vec3{0, 0, -1}};
                },
                [&](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                    ++validations;
                    return SteeringStatus::ready;
                },
                SteeringAxis::tangential),
            "register a correction with an observable validation callback");
    f.intent.tangential = "test.correct-translation";
    f.intent.tangentNormal = Vec3{0, 1, 0};
    const auto conflicting = f.compose();
    rejected(conflicting, SteeringStatus::incompatibleAxis);
    require(!conflicting.passiveTranslation && !validations && !calculations,
            "a known passive drive refuses a correction before either callback");
    require(f.registry.add(
                "test.adaptive-drive",
                [](const SteeringInput& input, const SteeringSettings&, WorkContext&) {
                    if (std::get_if<SteeringCoastTarget>(input.drive))
                        return SteeringVelocity{SteeringStatus::ready, {}, true};
                    return SteeringVelocity{SteeringStatus::ready, Vec3{2, 0, 0}};
                },
                {},
                SteeringAxis::drive),
            "register a drive that can choose a passive or active output");
    f.intent.drive->strategy = "test.adaptive-drive";
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    require(validations == 1 && calculations == 0,
            "a context-dependent passive result still prevents correction calculation");
    f.intent.drive->target = SteeringVelocityTarget{{2, 0, 0}};
    require(near(f.compose().velocity, {2, 0, -1}) && validations == 2 && calculations == 1,
            "the same extension in its active mode accepts the correction");
    f.intent.drive->strategy = steeringAlgorithms::coast;
    f.intent.drive->target = SteeringCoastTarget{};
    f.intent.tangential.reset();
    f.intent.normal =
        SteeringPlaneRequest{steeringAlgorithms::maintainPlane, {{}, {0, 1, 0}, 2, f.epoch}};
    f.settings.plane = SteeringPlaneSettings{2};
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    f.intent.normal.reset();
    f.intent.facing.reset();
    f.intent.drive->target = SteeringVelocityTarget{{}};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.drive->target = SteeringCoastTarget{};
    f.intent.drive->epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.intent.drive->epoch = f.epoch;
    WorkBudget insufficient(1);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
}

void speedLimitComposition() {
    Fixture f;
    const auto original = f.compose();
    f.intent.terminalSpeedLimit = 2;
    const auto capped = f.compose();
    require(capped.status == SteeringStatus::ready && capped.velocity
                && std::abs(capped.velocity->length() - 2) < 1e-10 && capped.terminalSpeedLimit == 2
                && capped.angularVelocity == original.angularVelocity
                && capped.statistics.work == original.statistics.work + 1,
            "a contextual cap limits composed translation without changing rotation");
    f.intent.terminalSpeedLimit = 20;
    require(f.compose().terminalSpeedLimit == f.settings.maximumSpeed,
            "an intent cannot increase the profile speed");
    selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{8, 0, 0}});
    f.intent.terminalSpeedLimit = 0;
    require(f.compose().velocity == Vec3{}, "zero cap requests rest when reachable");
    f.body.velocity = {4, 0, 0};
    f.settings.maximumAcceleration = 4;
    const auto overspeed = f.compose();
    require(overspeed.velocity == Vec3{3, 0, 0} && overspeed.terminalSpeedLimit == 0,
            "evaluation reports the reachable preference and the requested cap separately");
    for (const auto invalid :
         {-1., std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
        f.intent.terminalSpeedLimit = invalid;
        const auto result = f.compose();
        rejected(result, SteeringStatus::invalidInput);
        require(!result.terminalSpeedLimit, "invalid input exports no bound");
    }
    f.intent = {};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    f.intent.terminalSpeedLimit = 2;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
}

void normalVelocityComposition() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{3, 8, 0}});
    f.intent.target = {{3, 0, 0}};
    f.intent.tangential = steeringAlgorithms::strafe;
    f.intent.tangentNormal = Vec3{0, 1, 0};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    f.intent.normalVelocity = SteeringNormalVelocityTarget{{0, 3, 0}, 12, f.epoch};
    f.settings.tangential = SteeringTangentialSettings{4};
    rejected(f.compose(), SteeringStatus::termLimit);
    f.settings.maximumTerms = 4;
    f.settings.maximumSpeed = 20;
    f.intent.terminalSpeedLimit = 6.5;
    const auto combined = f.compose();
    require(near(combined.velocity, {1.5, 6, -2}) && combined.terminalSpeedLimit == 6.5
                && near(combined.angularVelocity, {0, quarterTurn / 2, 0}),
            "replace the normal rate and keep the tangent and independent facing before the cap");
    f.intent = {};
    f.body.velocity = {2, 0, 0};
    f.intent.normalVelocity = SteeringNormalVelocityTarget{{0, -3, -4}, -5, f.epoch};
    require(
        near(f.compose().velocity, {2, 3, 4}),
        "reversing the axis and rate uses the same direction and preserves the observed tangent");
    f.intent.normalVelocity->signedSpeed = 0;
    f.body.velocity = {2, 3, 4};
    f.settings.maximumAcceleration = 4;
    require(near(f.compose().velocity, {2, 2.4, 3.2}),
            "zero requests normal braking under the shared acceleration limit");
}

void normalVelocityValidity() {
    Fixture f;
    f.intent = {};
    f.intent.normalVelocity = SteeringNormalVelocityTarget{{0, 1, 0}, 2, f.epoch};
    auto& target = *f.intent.normalVelocity;
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, f.work, f.memory),
             SteeringStatus::invalidInput);
    target.normal = {};
    rejected(f.compose(), SteeringStatus::invalidInput);
    target.normal = {0, 1, 0};
    target.signedSpeed = std::numeric_limits<double>::infinity();
    rejected(f.compose(), SteeringStatus::invalidInput);
    target.signedSpeed = 2;
    ++target.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    target.epoch = f.epoch;
    target.epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    target.epoch = f.epoch;
    f.intent.normal =
        SteeringPlaneRequest{steeringAlgorithms::maintainPlane, {{}, {0, 1, 0}, 2, f.epoch}};
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    f.intent.normal.reset();
    f.intent.drive =
        SteeringDriveRequest{steeringAlgorithms::coast, SteeringCoastTarget{}, f.epoch};
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    f.intent.drive.reset();
    WorkBudget insufficient(1);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto value = f.compose();
    require(near(value.velocity, {0, 2, 0}) && value.statistics.work == 2
                && value.statistics.peakBytes == 0,
            "a direct normal rate needs two credits and no allocation");
}

void relativePoseValidity() {
    Fixture f;
    const SteeringFrameObservation reference{{}, {1, 0, 0}, {0, 0, 1}, {}, {}, f.epoch, {2, 1}};
    const SteeringLocalPose local{{}, {1, 0, 0}, {0, 0, 1}};
    WorkBudget empty(0);
    require(resolveSteeringPose(reference, local, f.epoch, empty).status
                == SteeringStatus::workLimit,
            "pose resolution charges work");
    require(resolveSteeringPose(reference, {{}, {1, 0, 0}, {1, 0, 0}}, f.epoch, f.work).status
                == SteeringStatus::invalidInput,
            "local collinear axes cannot specify a pose");
    auto target = resolveSteeringPose(reference, local, f.epoch, f.work).target->attitude;
    selectAttitude(f, target);
    f.facing.upHint.reset();
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.facing.upHint = f.facing.forward;
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.facing.upHint = Vec3{0, 0, 1};
    target.epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    target.epoch = f.epoch;
    ++target.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    target.epoch = f.epoch;
    f.intent.facing->planeNormal = Vec3{0, 0, 1};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.facing->planeNormal.reset();
    WorkBudget insufficient(2);
    rejected(f.registry.compose(f.intent, f.body, .25, f.settings, insufficient, f.memory, f.epoch),
             SteeringStatus::workLimit);
    const auto value = f.compose();
    require(value.status == SteeringStatus::ready && value.statistics.work == 3
                && value.statistics.peakBytes == 0,
            "matching attitude needs only the ordinary registry credits");
}
void attitudeTargets() {
    Fixture f;
    f.facing.upHint = Vec3{0, 1, 0};
    SteeringFacingObservation desired{{1, 0, 0}, {}, f.epoch, Vec3{0, 1, 0}};
    f.intent = {};
    f.intent.facing = SteeringFacingRequest{steeringAlgorithms::alignOrientation, &f.facing};
    f.intent.facing->attitudeTarget = &desired;
    const auto aligned = f.compose();
    require(!aligned.velocity && near(aligned.angularVelocity, {0, quarterTurn / 2, 0}),
            "fixed attitude uses the complete basis and no translation");
    desired.angularVelocity = {.25, .5, 0};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.facing->strategy = steeringAlgorithms::matchAttitude;
    require(near(f.compose().angularVelocity, {.25, .5 + quarterTurn / 2, 0}),
            "matching adds the target's observed world-space rate");
    desired.epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    desired.epoch = f.epoch;
    desired.epoch.frame = {7, 1};
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    desired = {{0, 0, -1}, {}, f.epoch, Vec3{0, 1, 0}};
    f.intent.facing->strategy = steeringAlgorithms::alignOrientation;
    require(near(f.compose().angularVelocity, {0, std::numbers::pi / 2, 0}),
            "a full basis selects a deterministic half-turn axis");
    desired.upHint = desired.forward;
    rejected(f.compose(), SteeringStatus::undefinedDirection);
}

void angularRateTarget() {
    Fixture f;
    f.settings.facing = SteeringFacingSettings{.125, 2, 1};
    f.facing.forward = {};
    f.facing.angularVelocity = {0, 1, 0};
    SteeringAngularVelocityTarget rate{{0, 4, 0}, f.epoch};
    f.intent = {};
    f.intent.facing = SteeringFacingRequest{steeringAlgorithms::matchAngularVelocity, &f.facing};
    rejected(f.compose(.5), SteeringStatus::missingTargetMotion);
    f.intent.facing->angularVelocityTarget = &rate;
    const auto result = f.compose(.5);
    require(!result.velocity && near(result.angularVelocity, {0, 1.5, 0}),
            "the rate alone uses acceleration limits without the attitude response interval");
    require(near(f.compose(2).angularVelocity, {0, 2, 0}),
            "the existing angular speed cap still applies");
    rate.velocity = {};
    f.intent.drive = SteeringDriveRequest{
        steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{1, 0, 0}}, f.epoch};
    const auto zero = f.compose(.5);
    require(near(zero.velocity, {1, 0, 0}) && near(zero.angularVelocity, {0, .5, 0}),
            "literal zero rate brakes rotation while independent translation advances");
    rate.epoch.time -= .25;
    rejected(f.compose(.5), SteeringStatus::staleTarget);
    rate.epoch = f.epoch;
    f.intent.facing->planeNormal = Vec3{0, 1, 0};
    rejected(f.compose(.5), SteeringStatus::incompatibleAxis);
    f.intent.facing->planeNormal.reset();
    f.intent.facing->strategy = steeringAlgorithms::faceVelocity;
    rejected(f.compose(.5), SteeringStatus::incompatibleAxis);
}

void facingRecipes() {
    Fixture f;
    f.settings.arrivalRadius = .5;
    f.settings.slowingRadius = 2;
    f.settings.flee = FleeSettings{3};
    f.motion.velocity = {};
    f.intent = {};
    f.intent.target = {{1, 0, 0}, &f.motion};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    f.intent.linear = steeringAlgorithms::arrive;
    auto result = f.compose();
    require(near(result.velocity, {10. / 3, 0, 0})
                && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "approach slows radially while the body turns toward the same sample");
    f.intent.target.position.x = f.settings.arrivalRadius;
    require(near(f.compose().velocity, {}), "approach stops inside its configured radius");

    f.intent.linear = steeringAlgorithms::flee;
    result = f.compose();
    require(near(result.velocity, {-10, 0, 0})
                && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "retreat reverses the radial preference without reversing the look target");
    f.intent.target.position.x = f.settings.flee->safeDistance;
    result = f.compose();
    require(near(result.velocity, {}) && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "retreat stops at the configured range while facing continues");

    f.intent.linear.reset();
    f.intent.drive = SteeringDriveRequest{
        steeringAlgorithms::moveDirection, SteeringDirectionTarget{{0, 1, 0}, 2}, f.epoch};
    result = f.compose();
    require(near(result.velocity, {0, 2, 0})
                && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "keep-facing leaves the requested direction independent of the gaze");
    f.intent.drive->target = SteeringDirectionTarget{f.facing.forward * -1, 2};
    result = f.compose();
    require(near(result.velocity, {0, 0, -2})
                && near(result.angularVelocity, {0, quarterTurn / 2, 0}),
            "backpedal uses the body heading rather than the radial retreat direction");
}

void facingRecipeValidity() {
    Fixture f;
    f.intent = {};
    f.intent.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.facing, Vec3{0, 1, 0}};
    f.intent.drive = SteeringDriveRequest{steeringAlgorithms::moveDirection,
                                          SteeringDirectionTarget{f.facing.forward * -1, 2},
                                          f.epoch};
    f.intent.facing->target = SteeringTarget{{1, 0, 0}, &f.motion};
    f.motion.sampledAt = 0;
    f.motion.validUntil = 1;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.motion.validUntil = f.epoch.time;
    ++f.motion.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);

    f.intent.facing->target = SteeringTarget{f.body.position};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.facing->target->position = {0, 1, 0};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.facing->target->position = {1, 0, 0};
    f.intent.drive->epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
}

void selectOrbit(Fixture& f) {
    f.intent = {};
    f.intent.linear = steeringAlgorithms::orbit;
    f.intent.linearPlaneNormal = Vec3{0, 2, 0};
    f.settings.range = SteeringRangeSettings{0, 4, 8, 2};
    f.settings.plane = SteeringPlaneSettings{1};
    f.settings.tangential = SteeringTangentialSettings{3};
    f.body.position = {6, 2, 0};
}

void orbitGeometry() {
    Fixture f;
    selectOrbit(f);
    const auto initialWork = f.work.used();
    const auto value = f.compose();
    require(near(value.velocity, {-1, -2, 3}) && !value.angularVelocity
                && f.work.used() - initialWork == 3 && f.memory.peak == 0,
            "project the radius independently of height within one linear evaluation");
    f.settings.tangential->speed = -3;
    require(near(f.compose().velocity, {-1, -2, -3}), "signed speed reverses only the tangent");
    f.settings.tangential->speed = 0;
    require(near(f.compose().velocity, {-1, -2, 0}), "zero speed retains both corrections");

    f.settings.tangential->speed = 3;
    f.intent.linearPlaneNormal = Vec3{0, 3, 4};
    f.body.position = {6, 1.2, 1.6};
    require(near(f.compose().velocity, {-1, -3.6, .2}),
            "a tilted plane preserves the projected radius and tangent");
    f.motion.velocity = {1, .5, 2};
    f.motion.sampledAt = 1;
    f.intent.target.motion = &f.motion;
    f.body.position = f.body.position + f.motion.velocity;
    require(near(f.compose().velocity, {0, -3.1, 2.2}),
            "an older valid observation advances the center and adds its world velocity once");

    f.settings.maximumSpeed = 1;
    const auto expected = Vec3{0, -3.1, 2.2}.unit();
    require(near(f.compose().velocity, *expected), "orbit uses the common translation bound");
}

void orbitValidity() {
    Fixture f;
    selectOrbit(f);
    f.intent.linearPlaneNormal.reset();
    rejected(f.compose(), SteeringStatus::missingPlane);
    f.intent.linearPlaneNormal = Vec3{};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.linearPlaneNormal = Vec3{0, 3, 4};
    f.body.position = {0, 6, 8};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.body.position = {};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.body.position = {5, 0, 0};
    f.settings.range->preferredDistance = 0;
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.range->preferredDistance = 4;
    f.settings.plane.reset();
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.plane = SteeringPlaneSettings{.125};
    rejected(f.compose(), SteeringStatus::incompatibleInterval);
    f.settings.plane = SteeringPlaneSettings{1};
    rejected(f.compose(4), SteeringStatus::incompatibleInterval);
    f.intent.target.motion = &f.motion;
    f.motion.sampledAt = f.motion.validUntil = 1;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.motion.validUntil = f.epoch.time;
    ++f.motion.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    f.intent.target.motion = nullptr;
    f.intent.linear.reset();
    f.intent.radial = steeringAlgorithms::maintainRange;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);

    f.intent.linear = steeringAlgorithms::orbit;
    f.intent.radial.reset();
    constexpr auto maximum = std::numeric_limits<double>::max();
    f.body.position = {maximum, maximum, 0};
    rejected(f.compose(), SteeringStatus::numericRange);
}

void spiralSchedule() {
    Fixture f;
    selectOrbit(f);
    f.intent.radiusProgram = SteeringRadiusProgram{f.epoch, 4, 4, 6};
    f.body.position = {4, 0, 0};
    require(near(f.compose(.5).velocity, {1, 0, 3}), "expansion adds outward velocity on radius");

    f.epoch.time = 2.75;
    f.body.position.x = 5;
    require(near(f.compose(.5).velocity, {.875, 0, 3}),
            "the current radius feedback corrects an outward lead");
    f.epoch.time = 3.75;
    f.body.position.x = 5.75;
    require(near(f.compose(.5).velocity, {.5, 0, 3}) && near(f.compose(.25).velocity, {1, 0, 3}),
            "the mean radial speed integrates only the active fraction of the phase");
    f.epoch.time = 4;
    f.body.position.x = 6;
    require(near(f.compose(.25).velocity, {0, 0, 3}),
            "the terminal radius holds with no expansion");
    f.epoch.time = 8;
    f.body.position.x = 6.5;
    require(near(f.compose().velocity, {-.25, 0, 3}), "feedback stays active at the limit");

    f.epoch.time = 3.75;
    f.intent.radiusProgram->initialRadius = 6;
    f.intent.radiusProgram->finalRadius = 4;
    f.body.position.x = 4.25;
    require(near(f.compose(.5).velocity, {-.5, 0, 3}),
            "the same schedule contracts without reversing the tangent");

    f.epoch.time = 0;
    f.intent.radiusProgram =
        SteeringRadiusProgram{f.epoch, std::numeric_limits<double>::denorm_min(), 4, 6};
    f.body.position.x = 4;
    require(near(f.compose(.5).velocity, {4, 0, 3}),
            "a representable mean survives an overflowing instantaneous rate");
}

void spiralValidity() {
    Fixture f;
    selectOrbit(f);
    f.intent.radiusProgram = SteeringRadiusProgram{f.epoch, 4, 4, 6};
    f.epoch.time = 1;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.epoch.time = 2;
    ++f.intent.radiusProgram->begin.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    f.intent.radiusProgram->begin = f.epoch;
    f.intent.radiusProgram->endTime = f.epoch.time;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.radiusProgram->endTime = 4;
    f.intent.radiusProgram->finalRadius = 9;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.radiusProgram->finalRadius = 0;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.radiusProgram->finalRadius = std::numeric_limits<double>::quiet_NaN();
    rejected(f.compose(), SteeringStatus::invalidInput);

    constexpr auto maximum = std::numeric_limits<double>::max();
    f.intent.radiusProgram->begin.time = -maximum;
    f.intent.radiusProgram->endTime = maximum;
    f.intent.radiusProgram->finalRadius = 6;
    rejected(f.compose(), SteeringStatus::numericRange);
    f.intent.radiusProgram->begin.time = f.epoch.time;
    f.intent.radiusProgram->endTime = 4;
    f.intent.linear.reset();
    f.intent.linearPlaneNormal.reset();
    f.intent.radial = steeringAlgorithms::maintainRange;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
}

void selectEllipse(Fixture& f) {
    selectOrbit(f);
    f.intent.linear = steeringAlgorithms::ellipticOrbit;
    f.intent.ellipse = SteeringEllipse{{2, 3, 0}, 8, 2};
}

void ellipseGeometry() {
    Fixture f;
    selectEllipse(f);
    const Vec3 onCurve{4.8, 0, 1.6};
    const auto inward = *Vec3{-.075, 0, -.4}.unit();
    const auto tangent = cross(Vec3{0, 1, 0}, inward);
    for (const double scale : {.5, 1., 1.5}) {
        f.body.position = onCurve * scale;
        const auto error = dot(onCurve - f.body.position, inward);
        require(near(f.compose().velocity, inward * (error / 2) + tangent * 3),
                "the oblique normal measures signed length and the tangent stays orthogonal");
    }
    f.settings.tangential->speed = -3;
    f.body.position = {9, 0, 0};
    require(near(f.compose().velocity, {-.5, 0, -3}), "first axis with reverse circulation");
    f.body.position = {0, 0, 1};
    require(near(f.compose().velocity, {3, 0, .5}), "second axis from inside the ellipse");
    f.body.position = {8, 0, 1e-9};
    require(near(f.compose().velocity, {6e-9, 0, -3}),
            "the tangent varies continuously near the first axis");

    f.intent.ellipse->firstRadius = f.intent.ellipse->secondRadius = 4;
    f.body.position = {5, 2, 1};
    f.intent.target.motion = &f.motion;
    const auto ellipse = f.compose();
    f.intent.ellipse.reset();
    f.intent.linear = steeringAlgorithms::orbit;
    const auto circle = f.compose();
    require(ellipse.velocity && ellipse.velocity == circle.velocity,
            "equal semiaxes reuse the circular field with the same drift and height correction");
}

void ellipseValidity() {
    Fixture f;
    selectEllipse(f);
    f.intent.ellipse.reset();
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.ellipse = SteeringEllipse{{0, 4, 0}, 8, 2};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.intent.ellipse->firstAxis = {1, 0, 0};
    f.intent.ellipse->secondRadius = 0;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.ellipse->secondRadius = 9;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.ellipse->secondRadius = 2;
    f.intent.radiusProgram = SteeringRadiusProgram{f.epoch, 4, 4, 6};
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    f.intent.radiusProgram.reset();
    f.body.position = {0, 2, 0};
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.body.position = {5, 0, 0};
    f.intent.linear = steeringAlgorithms::orbit;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    f.intent.linear.reset();
    f.intent.linearPlaneNormal.reset();
    f.intent.radial = steeringAlgorithms::maintainRange;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
}

void movingOrbitGeometry() {
    Fixture f;
    selectOrbit(f);
    SteeringFrameObservation frame{{6, 4, 2}, {1, 0, 0}, {0, 1, 0}, {}, {}, f.epoch, {7, 1}};
    f.intent.orbitFrame = &frame;
    f.intent.linearPlaneNormal = Vec3{0, 0, 1};
    f.body.position = frame.origin + Vec3{4, 0, 0};
    const auto initialWork = f.work.used();
    require(near(f.compose().velocity, {0, 0, 3}) && f.work.used() - initialWork == 4
                && f.memory.peak == 0,
            "a static frame converts its local normal within the same linear budget");
    const Vec3 translation{.25, .5, .75};
    frame.linearVelocity = translation;
    require(near(f.compose().velocity, translation + Vec3{0, 0, 3}),
            "the origin velocity is added once");
    frame.linearVelocity = {};
    frame.angularVelocity = {0, .5, 0};
    require(near(f.compose().velocity, {0, 0, 1}),
            "rotation can oppose relative circulation without changing the selected sense");
    frame.linearVelocity = translation;
    require(near(f.compose().velocity, translation + Vec3{0, 0, 1}),
            "the two transport components add independently");

    frame.angularVelocity = {0, 0, .5};
    f.body.position = frame.origin + Vec3{4, 2, 0};
    require(near(f.compose().velocity, translation + Vec3{-1, 0, 3}),
            "rotation acts at the observed body offset, including height");

    f.intent.linear = steeringAlgorithms::ellipticOrbit;
    f.intent.ellipse = SteeringEllipse{{1, 0, 0}, 8, 2};
    frame.forward = {0, 0, 1};
    frame.angularVelocity = {0, .25, 0};
    f.body.position = frame.origin + Vec3{0, 0, 8};
    require(near(f.compose().velocity, translation + Vec3{-1, 0, 0}),
            "the ellipse uses the local major axis and transport of the same frame");
    f.settings.maximumSpeed = .5;
    const auto expected = (translation + Vec3{-1, 0, 0}).unit();
    require(near(f.compose().velocity, *expected * .5),
            "transport and local steering share the velocity bound");
}

void movingOrbitValidity() {
    Fixture f;
    selectOrbit(f);
    SteeringFrameObservation frame{{}, {1, 0, 0}, {0, 1, 0}, {}, {}, f.epoch, {7, 1}};
    f.intent.orbitFrame = &frame;
    f.intent.linearPlaneNormal = Vec3{0, 0, 1};
    f.intent.target.position = {1, 0, 0};
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
    f.intent.target = {};
    frame.epoch.time -= .25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    frame.epoch = f.epoch;
    ++frame.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
    frame.epoch = f.epoch;
    frame.upHint = frame.forward;
    rejected(f.compose(), SteeringStatus::invalidInput);
    frame.upHint = {0, 1, 0};
    frame.revision = {};
    rejected(f.compose(), SteeringStatus::invalidInput);
    frame.revision = {7, 1};
    frame.angularVelocity = {0, std::numeric_limits<double>::max(), 0};
    rejected(f.compose(), SteeringStatus::numericRange);
    frame.angularVelocity = {};
    f.intent.linear.reset();
    f.intent.linearPlaneNormal.reset();
    f.intent.radial = steeringAlgorithms::maintainRange;
    rejected(f.compose(), SteeringStatus::incompatibleAxis);
}

void interceptionGeometry() {
    Fixture f;
    const auto predict = [&](SteeringTarget target, double speed, double horizon) {
        return predictSteeringInterception({}, target, f.epoch, speed, horizon, f.work);
    };
    auto result = predict({{3, 0, 0}}, 3, 1);
    require(result.interception && result.interception->position == Vec3{3, 0, 0}
                && result.interception->duration == 1,
            "the stationary target is reached at the horizon boundary");
    f.motion.velocity = {0, 4, 0};
    f.motion.sampledAt = 1;
    result = predict({{3, -4, 0}, &f.motion}, 5, 2);
    require(result.interception && (result.interception->position - Vec3{3, 4, 0}).length() < 1e-12
                && std::abs(result.interception->duration - 1) < 1e-12,
            "a crossing prediction includes the observation age once");
    f.motion.sampledAt = f.epoch.time;
    f.motion.velocity = {-3, 0, 0};
    result = predict({{8, 0, 0}, &f.motion}, 1, 3);
    require(result.interception && result.interception->position == Vec3{2, 0, 0}
                && result.interception->duration == 2,
            "select the earlier of two meeting times for a fast approaching target");
    f.motion.velocity = {-1, 1, 0};
    result = predict({{1, 0, 0}, &f.motion}, 1, 1);
    require(result.interception && result.interception->duration == 1
                && result.interception->position == Vec3{0, 1, 0},
            "a tangency remains a single reachable instant");
    f.motion.velocity = {-3, -4, 0};
    result = predict({{3, 4, 0}, &f.motion}, 0, 1);
    require(result.interception && result.interception->duration == 1
                && result.interception->position == Vec3{},
            "a moving target can cross a stationary observer");

    f.motion.velocity = {std::nextafter(1., 0.), 0, 0};
    const auto limit = 1 / (1 - f.motion.velocity.x);
    result = predict({{1, 0, 0}, &f.motion}, 1, limit);
    require(result.interception && result.interception->duration == limit,
            "nearly equal receding speed retains a small positive closing speed");
    constexpr auto maximum = std::numeric_limits<double>::max();
    f.motion.velocity = {-maximum, 0, 0};
    result = predict({{1, 0, 0}, &f.motion}, maximum, 1);
    require(result.interception && result.interception->duration > 0
                && std::abs(result.interception->position.x - .5) < 1e-12,
            "the world closing speed can overflow while the encounter remains representable");
}

void interceptionValidity() {
    Fixture f;
    f.settings.maximumSpeed = 5;
    f.settings.prediction = SteeringPredictionSettings{1};
    f.intent = {};
    f.intent.linear = steeringAlgorithms::intercept;
    f.intent.target = {{3, 0, 0}, &f.motion};
    f.motion.velocity = {5, 0, 0};
    rejected(f.compose(), SteeringStatus::noInterception);
    f.motion.velocity = {0, 5.5, 0};
    rejected(f.compose(), SteeringStatus::noInterception);
    f.motion.velocity = {0, 4, 0};
    f.settings.prediction->maximumPredictionTime = .5;
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    f.settings.prediction->maximumPredictionTime = 2;
    require(near(f.compose().velocity, {3, 4, 0}),
            "the registered strategy steers toward the same predicted point");
    f.motion.timeModel = SteeringTargetTimeModel::instantaneous;
    f.motion.validUntil = f.motion.sampledAt;
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    f.intent.target.position = f.body.position;
    require(near(f.compose().velocity, {}), "instantaneous coincidence needs no forecast");
    ++f.epoch.time;
    rejected(f.compose(), SteeringStatus::staleTarget);
    auto result = predictSteeringInterception({}, f.intent.target, f.epoch, 5, 2, f.work);
    require(result.status == SteeringStatus::staleTarget && !result.interception,
            "the public query applies the same target lifetime checks");
    WorkBudget empty(0);
    result = predictSteeringInterception({}, {{3, 0, 0}}, {}, 3, 2, empty);
    require(result.status == SteeringStatus::workLimit && !result.interception,
            "direct prediction consumes its granted work");
}

void leadGeometry() {
    Fixture f;
    f.motion.sampledAt = 1.5;
    f.motion.velocity = {2, 0, -1};
    const SteeringTarget target{{1, 2, 3}, &f.motion};
    SteeringLeadPrediction lead{{}, .5, 2.5};
    SteeringPredictionSettings limits{1, 4};
    const auto predict = [&] { return predictSteeringLead(target, f.epoch, lead, limits, f.work); };
    auto result = predict();
    require(result.prediction && result.prediction->position == Vec3{3, 2, 2}
                && result.prediction->velocity == f.motion.velocity
                && result.prediction->anticipation == .5,
            "zero acceleration and an older observation reduce to linear propagation");
    lead.acceleration = {0, 4, 0};
    result = predict();
    require(result.prediction && result.prediction->position == Vec3{3, 4, 2}
                && result.prediction->velocity == Vec3{2, 4, -1},
            "transverse acceleration changes the position and terminal velocity");
    lead.acceleration = {-4, 0, 0};
    result = predict();
    require(result.prediction && result.prediction->position == Vec3{1, 2, 2}
                && result.prediction->velocity == Vec3{-2, 0, -1},
            "opposing acceleration can reverse velocity by the model boundary");

    f.motion.sampledAt = f.epoch.time = 0;
    f.motion.velocity = {};
    lead = {{2e-200, 0, 0}, 1e200, 1e200};
    limits.maximumPredictionTime = 1e200;
    result = predict();
    require(result.prediction && std::abs(result.prediction->position.x / 1e200 - 1) < 1e-12
                && (result.prediction->velocity - Vec3{2, 0, 0}).length() < 1e-12,
            "a finite prediction does not require representing squared duration");
    lead.acceleration = {1, 0, 0};
    result = predict();
    require(result.status == SteeringStatus::numericRange && !result.prediction,
            "a genuinely overflowing position yields a numerical refusal");
}

void leadValidity() {
    Fixture f;
    f.settings.maximumSpeed = 5;
    f.settings.prediction = SteeringPredictionSettings{1, 4};
    f.intent = {};
    f.intent.linear = steeringAlgorithms::leadTarget;
    f.intent.target = {{2, 0, 0}, &f.motion};
    f.motion.velocity = {1, 2, 0};
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.intent.lead = SteeringLeadPrediction{{0, 4, 0}, 1, 3};
    require(near(f.compose().velocity, {3, 4, 0}),
            "the strategy uses the predicted position through common velocity regulation");
    f.settings.prediction->maximumTargetAcceleration = 3;
    rejected(f.compose(), SteeringStatus::invalidInput);
    f.settings.prediction->maximumTargetAcceleration.reset();
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.prediction->maximumTargetAcceleration = 4;
    f.motion.sampledAt = 1.5;
    f.intent.lead->anticipation = .75;
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    f.intent.lead->anticipation = .5;
    f.intent.lead->modelUntil = 2.25;
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    f.epoch.time = 2.5;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.intent.lead->modelUntil = 3;
    f.motion.sampledAt = f.motion.validUntil = f.epoch.time;
    f.motion.timeModel = SteeringTargetTimeModel::instantaneous;
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    f.intent.lead->anticipation = 0;
    require(near(f.compose().velocity, {5, 0, 0}), "an instantaneous target permits zero lead");
    ++f.epoch.frame.revision;
    const auto result = predictSteeringLead(
        f.intent.target, f.epoch, *f.intent.lead, *f.settings.prediction, f.work);
    require(result.status == SteeringStatus::incompatibleFrame && !result.prediction,
            "the direct query shares the registry's frame checks");
}

void rendezvousGeometry() {
    Fixture f;
    f.intent = {};
    f.intent.linear = steeringAlgorithms::rendezvous;
    f.settings.rendezvousResponseTime = 1;
    f.motion.velocity = {2, 0, 0};
    f.intent.target = {{}, &f.motion};
    require(near(f.compose().velocity, {2, 0, 0}), "coincident positions still match velocity");
    f.body.velocity = f.motion.velocity;
    f.intent.lead = SteeringLeadPrediction{{}, .5, 3};
    f.settings.prediction = SteeringPredictionSettings{1, 4};
    require(near(f.compose().velocity, f.body.velocity), "co-motion has no pursuit bias");
    f.intent.target.position = {1, 0, 0};
    f.body.velocity = {4, 0, 0};
    require(near(f.compose().velocity, {2, 0, 0}), "body motion closes the projected gap");
    f.intent.lead->acceleration = {0, 4, 0};
    require(near(f.compose().velocity, {2, 2.5, 0}),
            "accelerated target contributes both terminal velocity and predicted displacement");
    f.settings.maximumAcceleration = 1;
    const auto bounded = f.compose();
    require(bounded.velocity
                && std::abs((*bounded.velocity - f.body.velocity).length() - .25) < 1e-11,
            "the preference cannot bypass the profile acceleration limit");
}

void rendezvousValidity() {
    Fixture f;
    f.intent = {};
    f.intent.linear = steeringAlgorithms::rendezvous;
    f.intent.target = {{1, 0, 0}, &f.motion};
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.rendezvousResponseTime = 0;
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.rendezvousResponseTime = .125;
    rejected(f.compose(), SteeringStatus::incompatibleInterval);
    f.settings.rendezvousResponseTime = .5;
    f.intent.target.motion = nullptr;
    rejected(f.compose(), SteeringStatus::missingTargetMotion);
    f.intent.target.motion = &f.motion;
    f.intent.lead = SteeringLeadPrediction{{}, .5, 3};
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.prediction = SteeringPredictionSettings{2, 4};
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    f.intent.lead->anticipation = .25;
    f.intent.lead->modelUntil = 2.125;
    rejected(f.compose(), SteeringStatus::predictionHorizonExceeded);
    f.epoch.time = 2.25;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.intent.lead.reset();
    f.intent.terminalSpeedLimit = .25;
    const auto capped = f.compose();
    require(capped.velocity && std::abs(capped.velocity->length() - .25) < 1e-11,
            "a request may cap the rendezvous below the target speed");
    ++f.epoch.frame.revision;
    rejected(f.compose(), SteeringStatus::incompatibleFrame);
}

void springDynamics() {
    for (double step : {.125, .5}) {
        Fixture f;
        f.intent = {};
        f.intent.linear = steeringAlgorithms::spring;
        f.settings.spring = SteeringSpringSettings{4, 4, .5};
        f.settings.maximumSpeed = 100;
        f.settings.maximumAcceleration = 1000;
        const Vec3 axis{.6, .8, 0};
        f.intent.target = {axis * 3, &f.motion};
        f.motion.velocity = axis * .5;
        for (unsigned index = 0; index < 120; ++index) {
            f.motion.sampledAt = f.epoch.time;
            f.motion.validUntil = f.epoch.time;
            const auto result = f.compose(step);
            require(result.status == SteeringStatus::ready && result.velocity
                        && result.statistics.peakBytes == 0,
                    "damped response takes no scratch");
            const auto next = *result.velocity;
            const auto nextPosition = f.body.position + (f.body.velocity + next) * (.5 * step);
            const auto nextTarget = f.intent.target.position + f.motion.velocity * step;
            // Verify the implicit force balance directly at the observed endpoint.
            const auto residual =
                (next - f.body.velocity) / step
                - ((nextTarget - nextPosition) * 4 - (next - f.motion.velocity) * 4);
            require(residual.length() < 1e-11, "the endpoint satisfies spring and damping forces");
            f.body.position = nextPosition;
            f.body.velocity = next;
            f.intent.target.position = nextTarget;
            f.epoch.time += step;
        }
        require((f.intent.target.position - f.body.position).length() < 1e-5
                    && (f.body.velocity - f.motion.velocity).length() < 1e-5,
                "the observed ramps converge to co-motion at both intervals");
    }
    Fixture f;
    f.intent = {};
    f.intent.radial = steeringAlgorithms::elasticFollow;
    f.intent.tangential = steeringAlgorithms::strafe;
    f.intent.tangentNormal = Vec3{0, 1, 0};
    f.intent.target = {{3, 0, 0}, &f.motion};
    f.motion.velocity = {.5, 0, .25};
    f.body.velocity = {.5, 0, 2};
    f.settings.spring = SteeringSpringSettings{4, 4, .5, 2};
    const double preferred = .5 + 1 / 2.125;
    require(near(f.compose().velocity, {preferred, 0, -2.25}),
            "radial response leaves the requested tangent and target drift intact");
    f.intent.tangential.reset();
    f.intent.target.position = {1, 0, 0};
    require(near(f.compose().velocity, {.5 - 1 / 2.125, 0, .25}),
            "the preferred distance also repels from inside");
    f.intent.target.position = {2, 0, 0};
    f.body.velocity = {2, 0, 0};
    require(near(f.compose().velocity, {.5 + 1.5 * .875 / 2.125, 0, .25}),
            "damping brakes relative velocity even at the preferred distance");
}

void springValidity() {
    Fixture f;
    f.intent = {};
    f.intent.linear = steeringAlgorithms::spring;
    f.intent.target = {{1, 0, 0}, &f.motion};
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.spring = SteeringSpringSettings{4, 4, .5};
    rejected(f.compose(1), SteeringStatus::incompatibleInterval);
    f.intent.target.motion = nullptr;
    rejected(f.compose(), SteeringStatus::missingTargetMotion);
    f.intent.target.motion = &f.motion;
    f.epoch.time = 4;
    rejected(f.compose(), SteeringStatus::staleTarget);
    f.epoch.time = 2;
    f.settings.spring->stiffness = std::numeric_limits<double>::infinity();
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.spring->stiffness = 4;
    f.settings.maximumAcceleration = .5;
    const auto bounded = f.compose();
    require(bounded.velocity && std::abs(bounded.velocity->length() - .125) < 1e-11,
            "spring remains inside the common acceleration cap");
    f.settings.maximumAcceleration = 100;
    f.intent.target.position = {};
    f.body.velocity = f.motion.velocity;
    require(near(f.compose().velocity, f.motion.velocity),
            "point spring has a coincident equilibrium");
    f.intent.linear.reset();
    f.intent.radial = steeringAlgorithms::elasticFollow;
    rejected(f.compose(), SteeringStatus::invalidSettings);
    f.settings.spring->preferredDistance = 1;
    rejected(f.compose(), SteeringStatus::undefinedDirection);
    f.settings.spring->preferredDistance = 0;
    require(near(f.compose().velocity, f.motion.velocity),
            "zero radius preserves target drift at coincidence");
}
} // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    try {
        if (mode == "axes")
            axes();
        else if (mode == "composition")
            composition();
        else if (mode == "validity")
            validity();
        else if (mode == "configuration")
            configuration();
        else if (mode == "conditional-order")
            conditionalOrder();
        else if (mode == "conditional-validity")
            conditionalValidity();
        else if (mode == "conditional-refusal")
            conditionalRefusal();
        else if (mode == "guard-order")
            guardOrder();
        else if (mode == "guard-validity")
            guardValidity();
        else if (mode == "guard-resources")
            guardResources();
        else if (mode == "resources")
            resources();
        else if (mode == "velocity-heading")
            velocityHeading();
        else if (mode == "velocity-validity")
            velocityValidity();
        else if (mode == "look-ahead-heading")
            lookAheadHeading();
        else if (mode == "look-ahead-validity")
            lookAheadValidity();
        else if (mode == "relative-pose")
            relativePose();
        else if (mode == "relative-pose-validity")
            relativePoseValidity();
        else if (mode == "attitude-targets")
            attitudeTargets();
        else if (mode == "angular-rate-target")
            angularRateTarget();
        else if (mode == "facing-recipes")
            facingRecipes();
        else if (mode == "facing-recipe-validity")
            facingRecipeValidity();
        else if (mode == "orbit-geometry")
            orbitGeometry();
        else if (mode == "orbit-validity")
            orbitValidity();
        else if (mode == "spiral-schedule")
            spiralSchedule();
        else if (mode == "spiral-validity")
            spiralValidity();
        else if (mode == "ellipse-geometry")
            ellipseGeometry();
        else if (mode == "ellipse-validity")
            ellipseValidity();
        else if (mode == "moving-orbit-geometry")
            movingOrbitGeometry();
        else if (mode == "moving-orbit-validity")
            movingOrbitValidity();
        else if (mode == "interception-geometry")
            interceptionGeometry();
        else if (mode == "interception-validity")
            interceptionValidity();
        else if (mode == "lead-geometry")
            leadGeometry();
        else if (mode == "lead-validity")
            leadValidity();
        else if (mode == "rendezvous-geometry")
            rendezvousGeometry();
        else if (mode == "rendezvous-validity")
            rendezvousValidity();
        else if (mode == "spring-dynamics")
            springDynamics();
        else if (mode == "spring-validity")
            springValidity();
        else if (mode == "linear-base")
            linearBase();
        else if (mode == "plane-distance")
            planeDistance();
        else if (mode == "plane-composition")
            planeComposition();
        else if (mode == "plane-validity")
            planeValidity();
        else if (mode == "drive-input")
            driveInput();
        else if (mode == "drive-composition")
            driveComposition();
        else if (mode == "drive-validity")
            driveValidity();
        else if (mode == "acceleration-input")
            accelerationInput();
        else if (mode == "acceleration-composition")
            accelerationComposition();
        else if (mode == "acceleration-validity")
            accelerationValidity();
        else if (mode == "brake-input")
            brakeInput();
        else if (mode == "brake-composition")
            brakeComposition();
        else if (mode == "brake-validity")
            brakeValidity();
        else if (mode == "coast-composition")
            coastComposition();
        else if (mode == "speed-limit-composition")
            speedLimitComposition();
        else if (mode == "normal-velocity-composition")
            normalVelocityComposition();
        else if (mode == "normal-velocity-validity")
            normalVelocityValidity();
        else
            return 2;
        std::printf("steering composition %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "steering composition: %s\n", e.what());
        return 1;
    }
}
