// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "simulation/force_host.h"
#include "simulation/movement_descriptions.h"
#include "navigation/journey.h"
#include <rgn/movement/movement_builder.h>
#include <array>
#include <charconv>
#include <cstdio>
#include <functional>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio;
using namespace rgn::studio::simulation;
constexpr std::uint64_t credits = 1000000;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Memory final : std::pmr::memory_resource {
    std::size_t live{}, peak{};
    bool refuse{};
    void* do_allocate(std::size_t n, std::size_t a) override {
        if (refuse)
            throw std::bad_alloc();
        auto p = std::pmr::new_delete_resource()->allocate(n, a);
        live += n;
        peak = std::max(peak, live);
        return p;
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        std::pmr::new_delete_resource()->deallocate(p, n, a);
        live -= n;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
struct Contacts final : GroundContacts {
    double plane() const noexcept override {
        return -100;
    }
    std::optional<MovementSupport> contact(Vec3, Vec3) const override {
        return {};
    }
    bool covers(const Aabb&) const override {
        return false;
    }
};
struct World final : BoxBodyWorld {
    World(Vec3 gravity) : BoxBodyWorld({1}, {110, 1}, gravity, {.2, .2, .2}, false, -100, 24) {}
    std::function<std::optional<MovementBodyCheck>(MovementTrajectory&, WorkContext&)> hook;
    std::uint64_t actualCalls{};
    MovementBodyCheck
    validateActual(MovementBody body, MovementTrajectory& path, WorkContext& c) override {
        ++actualCalls;
        if (hook)
            if (auto result = hook(path, c))
                return *result;
        return BoxBodyWorld::validateActual(body, path, c);
    }
};
ForceBodySettings settings(double force = 1000,
                           double braking = 4,
                           ForceConstraint mode = ForceConstraint::freeSpace) {
    return {2, force, 20, braking, 1e-7, 1e-7, 1e-7, 1 << 16, mode, 1e-7};
}
struct Fixture {
    Memory memory;
    World world;
    Contacts contacts;
    MovementState initial;
    ForceBodySettings config;
    ForceHost host;
    std::shared_ptr<const MovementModel> model;
    WorkBudget navigation{credits}, physics{credits};
    WorkContext physical{physics, memory};
    std::optional<MovementExecution> execution;
    std::optional<MovementCommand> stop;
    Fixture(Vec3 velocity = {2, 1, -1},
            Vec3 gravity = {0, -10, 0},
            ForceBodySettings config = settings())
        : world(gravity), initial{{0, 5, 0}, velocity, {}, 0}, config(config),
          host(world, contacts, {1}, initial, config),
          model(MovementBuilder(demonstration::flying({100, 100, 100, 10}, {1, 0, 0}, 100))
                    .build({111, 1})
                    .model) {}
    ExecutionReceipt begin(bool arrival = false) {
        const MovementState terminal{initial.position
                                         + (arrival ? Vec3{8, 2, 2} : initial.velocity * 2),
                                     arrival ? Vec3{} : initial.velocity,
                                     {},
                                     0};
        auto prepared = prepareMovement(
            *model, {initial, terminal, {1}, 2}, world, {1 << 16, 1e-7, 1e-7}, navigation, memory);
        require(prepared.candidate.has_value(), "host fixture candidate");
        execution.emplace(model,
                          *prepared.candidate,
                          world,
                          MovementExecutionSettings{1e-6, 1e-6, 1e-6, .125, 1 << 16},
                          SourceRevision{112, 1},
                          navigation,
                          memory);
        const auto p = execution->propose(host.observe({1}, physical), .125);
        require(bool(p.command), "host begin intent");
        const auto receipt = host.submit(*p.command, physical);
        execution->acknowledge(receipt);
        return receipt;
    }
    void requestStop() {
        execution->requestInterruption();
        const auto before = host.snapshot();
        const auto p = execution->propose(before, .125);
        require(p.command && p.command->kind() == MovementCommandKind::interrupt,
                "same protocol stop intent");
        stop = p.command;
        const auto receipt = host.submit(*stop, physical);
        execution->acknowledge(receipt);
        require(receipt.status == ExecutionReceiptStatus::unknown
                    && host.snapshot().state == before.state && host.snapshot().owner,
                "intent is not instant stopping");
    }
    void finishStop(double step = .125) {
        for (unsigned i = 0; i < 10000 && host.stopping(); ++i) {
            host.safetyTick(step, physical);
            require(host.appliedForce().length() <= config.maximumForce,
                    "actual free actuator bound");
            execution->acknowledge(host.reconcile(stop->execution(), stop->sequence(), physical));
        }
        require(execution->report().phase == ExecutionPhase::interrupted && !host.snapshot().owner
                    && host.snapshot().state.velocity == Vec3{},
                "observed finite airborne release");
    }
};
void stopping() {
    for (Vec3 velocity : std::array{Vec3{2, 0, 0}, Vec3{3, 4, 0}, Vec3{1, 2, 3}, Vec3{-2, -3, 1}}) {
        Fixture f(velocity);
        require(f.begin().status == ExecutionReceiptStatus::applied, "free body admitted");
        f.requestStop();
        const auto before = f.host.snapshot();
        f.finishStop();
        const auto after = f.host.snapshot();
        const auto time = velocity.length() / f.config.brakingAcceleration;
        require(std::abs(after.time - before.time - time) <= 1e-7
                    && (after.state.position - (before.state.position + velocity * (time * .5)))
                               .length()
                           <= 1e-7,
                "Newton stopping event and independent position integral");
        require(!after.state.support && after.state.position != before.state.position,
                "airborne braking is finite displacement");
        require(f.world.actualCalls == f.host.physicsSteps + 1,
                "one complete preflight plus validation of every physical step");
        require(f.host.appliedForce() == f.world.gravity() * (-f.config.mass),
                "holding force already selected at interruption release");
    }
}
void maintenance() {
    for (double clock : {22., 1e6, std::ldexp(1., 40)}) {
        Fixture f({}, {0, -10, 0});
        f.host.idleTick(clock, f.physical);
        const Vec3 residual{0, -std::ldexp(1., -49), std::ldexp(1., -51)};
        f.host.impulse(residual);
        const auto before = f.host.snapshot();
        const auto quantum = std::nextafter(clock, std::numeric_limits<double>::infinity()) - clock;
        require(before.time + residual.length() / f.config.brakingAcceleration == before.time,
                "fixture braking duration is absorbed by the current clock");
        const auto checks = f.world.actualCalls;
        const auto steps = f.host.physicsSteps;
        const auto commands = f.host.appliedCommands;
        f.host.idleTick(.05, f.physical);
        const auto after = f.host.snapshot();
        require(after.time == before.time + quantum && after.state.velocity == Vec3{}
                    && !after.owner && f.host.physicsSteps == steps + 1
                    && f.world.actualCalls == checks + 2 && f.host.appliedCommands == commands
                    && f.host.appliedForce().length() <= f.config.maximumForce,
                "tiny residual uses a real validated bounded-force interval without navigation");
        f.host.idleTick(.05, f.physical);
        require(f.host.snapshot().time > after.time && f.host.snapshot().state == after.state,
                "physical gravity hold continues after representable braking");
    }
    {
        Fixture f({}, {});
        f.host.idleTick(std::ldexp(1., 52), f.physical);
        f.host.impulse({1e-15, 0, 0});
        const auto before = f.host.snapshot();
        bool refused = false;
        try {
            f.host.idleTick(.05, f.physical);
        } catch (const std::runtime_error&) {
            refused = true;
        }
        require(refused && f.host.physicsProblem().movement == MovementStatus::numericRange
                    && f.host.snapshot().state == before.state
                    && f.host.snapshot().time == before.time,
                "clock quantum beyond requested step refuses without growing the tick");
    }
    {
        ForceMotion constant{{1e12, -1e12, 7}, {}, {}, {}, 0};
        const auto box = constant.bounds(-10, 1e6);
        require(box && box->minimum() == constant.position && box->maximum() == constant.position
                    && constant.sample(1e6).position == constant.position,
                "exact whole-interval stationary bound");
        require(!constant.bounds(1, 0)
                    && !constant.bounds(0, std::numeric_limits<double>::infinity()),
                "invalid stationary intervals still refused");
        constant.velocity = {1e-12, 0, 0};
        require(!constant.stationary(), "no near-zero approximation or tolerance shortcut");
    }
    for (Vec3 gravity : std::array{Vec3{0, -10, 0}, Vec3{2, -6, 3}, Vec3{}}) {
        Fixture f({3, 4, 0}, gravity);
        require(f.begin().status == ExecutionReceiptStatus::applied, "free fixture begin");
        f.requestStop();
        f.finishStop();
        f.execution.reset();
        f.model.reset();
        const auto settled = f.host.snapshot();
        for (unsigned i = 0; i < 40; ++i)
            f.host.idleTick(.125, f.physical);
        const auto held = f.host.snapshot();
        require(held.time > settled.time && held.state == settled.state && !held.owner,
                "time advances with force-supported stable pose, no candidate retained");
        require(f.host.appliedForce() == gravity * (-f.config.mass),
                "holding force balances actual gravity");
    }
    Fixture arrival({}, {0, -10, 0});
    require(arrival.begin(true).status == ExecutionReceiptStatus::applied, "arrival admitted");
    for (unsigned tick = 0;
         tick < 100 && arrival.execution->report().phase != ExecutionPhase::completed;
         ++tick) {
        auto p = arrival.execution->propose(arrival.host.observe({1}, arrival.physical), .125);
        require(bool(p.command), "arrival command");
        arrival.execution->acknowledge(arrival.host.submit(*p.command, arrival.physical));
    }
    require(arrival.execution->report().phase == ExecutionPhase::completed,
            "actual airborne arrival");
    const auto state = arrival.host.snapshot().state;
    require(arrival.host.appliedForce() == arrival.world.gravity() * (-arrival.config.mass),
            "holding force already selected at normal authority release");
    for (unsigned i = 0; i < 40; ++i)
        arrival.host.idleTick(.125, arrival.physical);
    require(arrival.host.snapshot().state == state && !arrival.host.snapshot().owner,
            "arrival remains stable under gravity");
}
void capabilities() {
    require(defaultJourneySettings().physics.constraint == ForceConstraint::support
                && defaultJourneySettings().physics.valid(),
            "owned Ground configuration declares its capability");
    {
        Fixture f({0, -2, 0}, {0, -10, 0}, settings(30, 20));
        require(f.begin().status == ExecutionReceiptStatus::applied,
                "marginal hover force admitted");
        f.requestStop();
        const auto before = f.host.snapshot();
        f.finishStop(.05);
        const auto after = f.host.snapshot();
        require(after.time - before.time > .39 && after.time - before.time < .41,
                "force-limited braking uses feasible acceleration, not requested twenty");
    }
    {
        Fixture f({2, 0, 0}, {0, -10, 0}, settings(30, 20));
        require(f.begin().status == ExecutionReceiptStatus::applied, "transverse actuator case");
        f.requestStop();
        f.finishStop(.05);
        require(std::abs(f.host.snapshot().time - 2 / std::sqrt(125.)) < 1e-7,
                "transverse gravity shares the force ball");
    }
    {
        Fixture f({0, 2, 0}, {0, -10, 0}, settings(30, 40));
        require(f.begin().status == ExecutionReceiptStatus::applied,
                "gravity-assisted actuator case");
        f.requestStop();
        f.finishStop(.05);
        require(std::abs(f.host.snapshot().time - .08) < 1e-7, "gravity-assisted force limit");
    }
    {
        Fixture f({2, 0, 0}, {0, -10, 0}, settings(19));
        const auto receipt = f.begin();
        require(receipt.status == ExecutionReceiptStatus::declined
                    && receipt.problem.refusal == MovementRefusal::capability
                    && !f.host.snapshot().owner,
                "cannot hold gravity without sufficient force");
    }
    {
        Fixture f({2, 0, 0}, {0, -10, 0}, settings(1000, 4, ForceConstraint::support));
        const auto receipt = f.begin();
        require(receipt.status == ExecutionReceiptStatus::declined && !f.host.snapshot().owner,
                "support actuator cannot claim unsupported free endpoint");
    }
    auto bad = settings();
    bad.settlingSpeedTolerance = -1;
    require(!bad.valid(), "invalid event tolerance");
    bad = settings();
    bad.constraint = static_cast<ForceConstraint>(99);
    require(!bad.valid(), "invalid constraint capability");
}
template <class Callback>
void refused(Callback configure, MovementStatus expected) {
    Fixture f({4, 0, 0});
    require(f.begin().status == ExecutionReceiptStatus::applied, "refusal fixture begin");
    f.requestStop();
    configure(f);
    const auto before = f.host.snapshot();
    bool failed = false;
    try {
        f.host.safetyTick(.125, f.physical);
    } catch (const std::exception&) {
        failed = true;
    }
    require(failed && f.host.snapshot().state == before.state
                && f.host.snapshot().time == before.time && f.host.snapshot().owner
                && f.host.stopping(),
            "refused tick keeps actual state/authority, no fake stop");
    require(f.host.physicsProblem().movement == expected, "typed physical refusal");
}
void validity() {
    refused(
        [](auto& f) {
            f.world.obstacles = {*Aabb::fromCorners({1, 4, -1}, {2, 6, 1})};
            ++f.world.version.revision;
        },
        MovementStatus::refused);
    refused(
        [](auto& f) {
            f.world.hook = [&f](auto&, auto&) -> std::optional<MovementBodyCheck> {
                auto answer = f.world.answer(MovementStatus::ready);
                answer.coverage = MovementCoverage::endpoints;
                return answer;
            };
        },
        MovementStatus::unsupported);
    refused(
        [](auto& f) {
            f.world.hook = [&f](auto&, auto&) -> std::optional<MovementBodyCheck> {
                ++f.world.version.revision;
                return {};
            };
        },
        MovementStatus::stale);
    {
        Fixture f({3, 0, 0});
        require(f.begin().status == ExecutionReceiptStatus::applied, "revision fixture");
        f.requestStop();
        f.host.safetyTick(.125, f.physical);
        f.host.impulse({0, 1, 0});
        f.world.field = {2, -8, 0};
        ++f.world.version.revision;
        f.finishStop();
        const auto before = f.host.snapshot();
        f.host.idleTick(.125, f.physical);
        require(f.host.snapshot().state == before.state,
                "perturbation/world change recomputes from actual body");
    }
    {
        Fixture f;
        require(f.begin().status == ExecutionReceiptStatus::applied, "idle collision fixture");
        f.requestStop();
        f.finishStop();
        const auto before = f.host.snapshot();
        f.world.obstacles = {*Aabb::fromCorners(before.state.position - Vec3{1, 1, 1},
                                                before.state.position + Vec3{1, 1, 1})};
        ++f.world.version.revision;
        bool failed = false;
        try {
            f.host.idleTick(.125, f.physical);
        } catch (const std::exception&) {
            failed = true;
        }
        require(failed && f.host.physicsProblem().refusal == MovementRefusal::collision
                    && f.host.snapshot().time == before.time,
                "edited obstacle never gets a false stable idle tick");
    }
    {
        Fixture f;
        require(f.begin().status == ExecutionReceiptStatus::applied, "repair fixture");
        f.requestStop();
        f.world.hook = [&f](auto&, auto&) -> std::optional<MovementBodyCheck> {
            auto answer = f.world.answer(MovementStatus::ready);
            answer.coverage = MovementCoverage::endpoints;
            return answer;
        };
        bool failed = false;
        try {
            f.host.safetyTick(.125, f.physical);
        } catch (const std::exception&) {
            failed = true;
        }
        require(failed, "partial coverage refused before explicit repair");
        f.world.hook = {};
        f.finishStop();
        require(f.host.physicsProblem().issue == ExecutionIssue::none,
                "a later explicit successful physical tick clears the prior diagnostic");
    }
}
void resources() {
    refused(
        [](auto& f) {
            require(f.physics.consume(f.physics.limit() - f.physics.used()),
                    "consume physical grant");
        },
        MovementStatus::workLimit);
    refused(
        [](auto& f) {
            // The stopping sweep reaches x=2. The midpoint x=1.5 is clear,
            // so this proof needs a subdivision and its bounded scratch.
            f.world.obstacles = {*Aabb::fromCorners({1.85, 4, -1}, {2, 6, 1})};
            ++f.world.version.revision;
            f.memory.refuse = true;
        },
        MovementStatus::allocationFailure);
    refused(
        [](auto& f) {
            f.world.hook = [&f](auto&, auto& c) -> std::optional<MovementBodyCheck> {
                static_cast<void>(c.work.consume(c.work.limit()));
                return f.world.answer(MovementStatus::ready);
            };
        },
        MovementStatus::workLimit);
    Fixture f;
    require(f.begin().status == ExecutionReceiptStatus::applied, "resource fixture");
    require(f.navigation.consume(f.navigation.limit() - f.navigation.used()),
            "consume navigation grant");
    f.requestStop();
    const auto used = f.navigation.used();
    const auto applications = f.host.appliedCommands;
    f.host.submit(*f.stop, f.physical);
    require(f.host.appliedCommands == applications, "duplicate stop never reapplies");
    f.finishStop();
    require(f.navigation.used() == used && f.memory.live == 0,
            "physical stop needs no navigation renewal or retained workspace");
    const auto before = f.physics.used();
    for (unsigned i = 0; i < 8; ++i)
        f.host.idleTick(.125, f.physical);
    std::printf(
        "free control stop_time=%.17g physics_steps=%llu idle_work=%llu host_bytes=%zu scratch_peak=%zu\n",
        f.host.snapshot().time,
        static_cast<unsigned long long>(f.host.physicsSteps),
        static_cast<unsigned long long>(f.physics.used() - before),
        sizeof(ForceHost),
        f.memory.peak);
}
void compoundBody() {
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    const std::array parts{box({-.25, -.25, -.25}, {.25, .25, .25}),
                           box({-.25, -.25, 1.25}, {.25, .25, 1.75})};
    const BodyBoxes compound(parts, sizeof(parts));
    const auto copy = compound;
    require(copy.parts().data() == compound.parts().data()
                && compound.retainedBytes() == sizeof(parts)
                && compound.envelope().maximum() == parts.back().maximum(),
            "bounded, shared local shapes and merged domain envelope");
    bool storageRefused = false;
    try {
        static_cast<void>(BodyBoxes(parts, sizeof(parts) - 1));
    } catch (const std::length_error&) {
        storageRefused = true;
    }
    require(storageRefused, "compound shape checks the storage quota");
    BoxBodyWorld world({1}, {114, 1}, {}, Vec3{.25, .25, .25}, false, 0, 0);
    const ForceMotion motion{{}, {2, 0, 0}, {}, {}};
    ForceTrajectory path(motion, 0, 2);
    const auto model =
        MovementBuilder(demonstration::flying({8, 8, 8, 8}, {1, 0, 0}, 8)).build({115, 1}).model;
    const MovementRequest request{
        {{}, motion.velocity, {}, 0}, {{4, 0, 0}, motion.velocity, {}, 0}, {1}, 2};
    Memory memory;
    WorkBudget work(credits);
    WorkContext context{work, memory};
    const auto predicted = [&] {
        return prepareMovement(*model, request, world, {4096, 1e-7, 1e-7}, work, memory);
    };
    const auto actual = [&] { return world.validateActual({1}, path, context); };
    world.obstacles = {box({1.75, -.125, 1.375}, {2.25, .125, 1.625})};
    require(predicted().status == MovementStatus::ready && actual().status == MovementStatus::ready,
            "center box alone clears offset obstacle");
    world.shape = compound;
    ++world.version.revision;
    const auto plannedCollision = predicted();
    const auto actualCollision = actual();
    require(plannedCollision.refusal == MovementRefusal::collision && !plannedCollision.candidate
                && actualCollision.status == MovementStatus::refused
                && actualCollision.refusal == MovementRefusal::collision
                && actualCollision.source == world.revision(),
            "both paths witness contact on the offset part");

    world.obstacles = {box({1.75, -.125, .625}, {2.25, .125, .875})};
    ++world.version.revision;
    require(predicted().status == MovementStatus::ready && actual().status == MovementStatus::ready,
            "both paths clear obstacle in the gap");
    memory.refuse = true;
    require(actual().status == MovementStatus::ready && memory.live == 0,
            "first conclusive interval does not allocate scratch");
    memory.refuse = false;
    WorkBudget tooFewCredits(5);
    WorkContext shortContext{tooFewCredits, memory};
    require(world.validateActual({1}, path, shortContext).status == MovementStatus::workLimit
                && tooFewCredits.exhausted(),
            "pair quota cannot skip a part");
    world.maximumSubdivision = 2;
    world.obstacles = {box({1.25, -.125, 1.375}, {1.375, .125, 1.625})};
    ++world.version.revision;
    require(predicted().refusal == MovementRefusal::collision
                && actual().refusal == MovementRefusal::collision,
            "a later interval witnesses contact after an inconclusive grazing bound");
    world.maximumSubdivision = 0;
    world.obstacles = {box({1.75, -.125, .25}, {2.25, .125, .375})};
    ++world.version.revision;
    require(predicted().refusal == MovementRefusal::collision
                && actual().refusal == MovementRefusal::collision,
            "exactly representable touching faces witness contact");
    auto subUlpRequest = request;
    auto subUlpMotion = motion;
    subUlpMotion.position.z = -std::ldexp(1., -56);
    subUlpRequest.initial.position.z = subUlpMotion.position.z;
    subUlpRequest.terminal.position.z = subUlpMotion.position.z;
    ForceTrajectory subUlpPath(subUlpMotion, 0, 2);
    const auto ambiguous =
        prepareMovement(*model, subUlpRequest, world, {4096, 1e-7, 1e-7}, work, memory);
    require(ambiguous.refusal == MovementRefusal::coverage && !ambiguous.candidate
                && world.validateActual({1}, subUlpPath, context).refusal
                       == MovementRefusal::coverage
                && memory.live == 0,
            "sub-ULP separation stays indeterminate under the declared bound");
}

void profile(unsigned count) {
    require(count > 0, "positive trials");
    std::uint64_t work{}, steps{};
    for (unsigned i = 0; i < count; ++i) {
        Fixture f({1, 2, 3});
        require(f.begin().status == ExecutionReceiptStatus::applied, "profile begin");
        f.requestStop();
        f.finishStop();
        for (unsigned t = 0; t < 40; ++t)
            f.host.idleTick(.125, f.physical);
        work += f.physics.used();
        steps += f.host.physicsSteps;
    }
    std::printf("free control profile trials=%u physical_work=%llu physics_steps=%llu\n",
                count,
                static_cast<unsigned long long>(work),
                static_cast<unsigned long long>(steps));
}
}
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "force category");
        const std::string_view category = argv[1];
        if (category == "profile") {
            require(argc == 3, "profile trials");
            unsigned count{};
            const std::string_view value = argv[2];
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), count);
            require(parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size(),
                    "trial syntax");
            profile(count);
            return 0;
        }
        require(argc == 2, "one force category");
        if (category == "stopping")
            stopping();
        else if (category == "maintenance")
            maintenance();
        else if (category == "capabilities")
            capabilities();
        else if (category == "validity")
            validity();
        else if (category == "resources")
            resources();
        else if (category == "compound-body")
            compoundBody();
        else
            throw std::runtime_error("unknown category");
        std::printf("force %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "force: %s\n", error.what());
        return 1;
    }
}
