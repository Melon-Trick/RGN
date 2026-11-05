// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <stdexcept>

namespace {
using namespace rgn;
constexpr Vec3 forward{0, 0, 1};
constexpr SourceRevision grant{21, 1};

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct AngularState {
    float angle, speed;
};
static_assert(sizeof(AngularState) == sizeof(std::uint64_t));
std::uint64_t token(double angle, double speed) {
    return std::bit_cast<std::uint64_t>(
        AngularState{static_cast<float>(angle), static_cast<float>(speed)});
}
AngularState pose(std::uint64_t state) {
    return std::bit_cast<AngularState>(state);
}

// Test locomotion with an analytic constant-acceleration program. Dyadic test
// times keep the compact host pose IDs reproducible across physical steps.
class AngularRamp final : public MovementModel {
public:
    SourceRevision revision() const noexcept override {
        return source;
    }
    MovementPrediction predict(const MovementRequest& r, Vec3, WorkContext&) const override {
        if (r.initial.support != r.terminal.support)
            return {MovementStatus::unsupported, MovementRefusal::support, {}};
        const auto initial = pose(r.initial.hostState);
        const auto terminal = pose(r.terminal.hostState);
        const auto expected =
            initial.angle + (double(initial.speed) + terminal.speed) * r.duration / 2;
        if (!std::isfinite(expected) || token(expected, terminal.speed) != r.terminal.hostState)
            return {MovementStatus::refused, MovementRefusal::endpoint, {}};
        const auto contact = r.initial.support ? MovementContact::continuousSupport
                                               : MovementContact::endpointSupport;
        return {MovementStatus::ready, MovementRefusal::none, {{}, {}, 1, 0, contact}};
    }
    MovementSampleResult sample(const MovementCandidate& c, double t, WorkContext&) const override {
        const auto& r = c.request();
        const auto start = pose(r.initial.hostState);
        const auto end = pose(r.terminal.hostState);
        const auto acceleration = (r.terminal.velocity - r.initial.velocity) / r.duration;
        const auto angularAcceleration = (double(end.speed) - start.speed) / r.duration;
        return {MovementStatus::ready,
                {r.initial.position + r.initial.velocity * t + acceleration * (t * t / 2),
                 r.initial.velocity + acceleration * t,
                 acceleration,
                 token(start.angle + start.speed * t + angularAcceleration * t * t / 2,
                       start.speed + angularAcceleration * t)}};
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext& work) const override {
        const auto first = sample(c, a, work).sample;
        const auto last = sample(c, b, work).sample;
        // This fixture supports monotone reference translations only.
        if (first.velocity.x * last.velocity.x < 0 || first.velocity.y * last.velocity.y < 0
            || first.velocity.z * last.velocity.z < 0)
            return {MovementStatus::unsupported, {}};
        return {MovementStatus::ready,
                Aabb::fromCorners({std::min(first.position.x, last.position.x),
                                   std::min(first.position.y, last.position.y),
                                   std::min(first.position.z, last.position.z)},
                                  {std::max(first.position.x, last.position.x),
                                   std::max(first.position.y, last.position.y),
                                   std::max(first.position.z, last.position.z)})};
    }
    SourceRevision source{2, 1};
};

class Host final : public SteeringMovementWorld, public MovementCommandTarget {
public:
    explicit Host(bool ground)
        : axis(ground ? Vec3{0, 1, 0} : Vec3{-1, 0, 0}),
          current{{4},
                  revision(),
                  1,
                  8,
                  {{}, {}, ground ? std::optional{MovementSupport{1}} : std::nullopt, token(0, 0)},
                  {}} {}
    SourceRevision revision() const noexcept override {
        return source;
    }
    SourceRevision steeringFrame() const noexcept override {
        return {3, 1};
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementBodyCheck
    validate(const MovementCandidate&, MovementTrajectory&, WorkContext&) override {
        ++ordinaryChecks;
        return checked(MovementStatus::unsupported, MovementRefusal::coverage);
    }
    MovementEndpointResult resolveSteering(const SteeringLocomotionInput& in,
                                           WorkContext& work) override {
        ++resolutions;
        if (memoryFailure) {
            try {
                (void)work.memory.allocate(1024);
            } catch (const std::bad_alloc&) {
                // The owner must observe the quota fault even when swallowed.
            }
        }
        if (mutateRevision)
            ++source.revision;
        if (unsupported)
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        if (in.observation.body.value != current.body.value
            || in.observation.version != current.version || in.observation.state != current.state
            || in.observation.time != current.time)
            return {MovementStatus::stale, MovementRefusal::none, {}};
        const auto initial = pose(in.observation.state.hostState);
        const auto omega = in.angularVelocity.value_or(axis * initial.speed);
        const auto speed = dot(omega, axis);
        if ((omega - axis * speed).length() > error)
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        auto terminal = in.observation.state;
        terminal.velocity = in.velocity.value_or(terminal.velocity);
        terminal.position =
            terminal.position
            + (in.observation.state.velocity + terminal.velocity) * (in.duration / 2);
        terminal.hostState =
            token(initial.angle + (initial.speed + speed) * in.duration / 2, speed);
        return {MovementStatus::ready, MovementRefusal::none, terminal};
    }
    MovementBodyCheck validateSteering(const SteeringLocomotionInput& in,
                                       const MovementCandidate& c,
                                       MovementTrajectory& t,
                                       WorkContext&) override {
        ++sweeps;
        if (endpointsOnly)
            return {
                MovementStatus::ready, MovementRefusal::none, MovementCoverage::endpoints, source};
        const auto first = pose(c.request().initial.hostState);
        const auto last = pose(c.request().terminal.hostState);
        const auto side = cross(axis, forward);
        const auto heading = forward * std::cos(first.angle) + side * std::sin(first.angle);
        if (in.angularVelocity
            && (!in.facing || (in.facing->forward - heading).length() > error
                || (in.facing->angularVelocity - axis * first.speed).length() > error
                || (*in.angularVelocity - axis * last.speed).length() > error))
            return checked(MovementStatus::refused, MovementRefusal::capability);
        if (in.angularVelocity
            && (std::abs(double(last.speed) - first.speed)
                    > in.limits.facing->maximumAngularAcceleration * in.duration
                || std::abs(last.speed) > std::max(double(std::abs(first.speed)),
                                                   in.limits.facing->maximumAngularSpeed)))
            return checked(MovementStatus::refused, MovementRefusal::acceleration);
        const auto bounds = t.bounds(0, t.duration());
        if (bounds.status != MovementStatus::ready)
            return checked(bounds.status, MovementRefusal::none);
        if (current.state.support
            && (bounds.bounds->minimum().y != 0 || bounds.bounds->maximum().y != 0))
            return checked(MovementStatus::refused, MovementRefusal::support);
        if (first.speed < 0 || last.speed < 0 || first.angle < 0 || last.angle > std::numbers::pi)
            return checked(MovementStatus::unsupported, MovementRefusal::coverage);

        // An oriented unit segment against a half-space. Its rotation is
        // monotone over [0, pi] so the sine maximum is at an endpoint or pi/2.
        // O(1) work/storage for this fixture, excluding trajectory bounds. The
        // sum of separate centre/tip maxima is conservative when translating.
        const auto a = double(first.angle);
        const auto b = double(last.angle);
        const auto tip = std::sin(std::clamp(std::numbers::pi / 2, a, b));
        if (dot(bounds.bounds->maximum(), side) + tip >= wall)
            return checked(MovementStatus::refused, MovementRefusal::collision);
        return checked(MovementStatus::ready, MovementRefusal::none);
    }
    MovementObservation observe(MovementBody, WorkContext&) override {
        return current;
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext&) override {
        if (lastReceipt && command.execution() == lastReceipt->execution
            && command.sequence() == lastReceipt->sequence)
            return *lastReceipt;
        ExecutionReceipt receipt{
            command.execution(), command.sequence(), ExecutionReceiptStatus::declined, {}, current};
        const auto& r = command.candidate().request();
        if (command.before().version != current.version || command.before().time != current.time
            || command.before().source != source || command.candidate().sourceRevision() != source
            || command.candidate().modelRevision() != command.model()->revision()
            || command.before().owner != current.owner)
            return receipt;
        if (command.kind() == MovementCommandKind::begin) {
            require(!current.owner && current.state == r.initial, "begin binds the physical state");
            current.owner = command.execution();
        } else {
            require(current.owner == command.execution(),
                    "only the existing owner drives the body");
            if (command.kind() == MovementCommandKind::advance) {
                // Independent physical integration over the requested tick,
                // with forces from the host's own constant-acceleration law.
                const auto dt = command.end() - command.begin();
                const auto dv = (r.terminal.velocity - r.initial.velocity) * (dt / r.duration);
                current.state.position =
                    current.state.position + (current.state.velocity + dv / 2) * dt;
                current.state.velocity = current.state.velocity + dv;
                const auto state = pose(current.state.hostState);
                const auto dw =
                    (double(pose(r.terminal.hostState).speed) - pose(r.initial.hostState).speed)
                    * dt / r.duration;
                current.state.hostState =
                    token(state.angle + (state.speed + dw / 2) * dt, state.speed + dw);
                if (deviate)
                    current.state.hostState = token(state.angle, state.speed);
                current.time += dt;
            }
            if (command.kind() == MovementCommandKind::interrupt) {
                current.state.velocity = {};
                current.state.hostState = token(pose(current.state.hostState).angle, 0);
            }
            if (command.final() || command.kind() == MovementCommandKind::interrupt)
                current.owner.reset();
        }
        ++current.version;
        receipt.status = ExecutionReceiptStatus::applied;
        receipt.observation = current;
        lastReceipt = receipt;
        return receipt;
    }
    ExecutionReceipt reconcile(SourceRevision id, std::uint64_t seq, WorkContext&) override {
        if (lastReceipt && lastReceipt->execution == id && lastReceipt->sequence == seq)
            return *lastReceipt;
        return {id, seq, ExecutionReceiptStatus::unknown, {}, {}};
    }
    MovementBodyCheck checked(MovementStatus status, MovementRefusal reason) const {
        return {status, reason, MovementCoverage::wholeMovement, source};
    }

    static constexpr double error = 1e-10;
    SourceRevision source{1, 1};
    Vec3 axis;
    MovementObservation current;
    double wall{100};
    bool unsupported{}, endpointsOnly{}, memoryFailure{}, mutateRevision{}, deviate{};
    unsigned resolutions{}, sweeps{}, ordinaryChecks{};
    std::optional<ExecutionReceipt> lastReceipt;
};

struct Fixture {
    explicit Fixture(bool ground = true)
        : host(ground), face{forward, {}, {host.steeringFrame(), host.current.time}},
          composition{
              {{8, 0, 0}},
              steeringAlgorithms::maintainRange,
              steeringAlgorithms::strafe,
              Vec3{0, 1, 0},
              SteeringFacingRequest{steeringAlgorithms::faceTarget,
                                    &face,
                                    ground ? std::optional{host.axis} : std::nullopt,
                                    {},
                                    SteeringTarget{ground ? Vec3{8, 0, 0} : Vec3{0, 8, 0}}}} {
        configure(4096);
    }
    void configure(std::size_t scratch, double angularSpeed = 2) {
        const NavigationSettings settings{
            "rgn.astar",
            {1, 1, 1},
            {scratch, Host::error, Host::error},
            {1, scratch, 0},
            {Host::error, Host::error, 0, .25, scratch},
            0,
            {},
            SteeringSettings{8,
                             16,
                             0,
                             1,
                             3,
                             0,
                             {},
                             {},
                             SteeringRangeSettings{4, 6, 8, 1},
                             SteeringTangentialSettings{1},
                             SteeringFacingSettings{.75, angularSpeed, 8}},
            {},
            {}};
        auto configured = NavigationConfigurationBuilder()
                              .common(settings, {5, 1})
                              .requestPolicy({})
                              .resolve({6, 1}, 32);
        require(configured.status == ConfigurationStatus::ready, "resolve steering configuration");
        configuration = std::move(configured.configuration);
        builder.body(host.current.body, host).configuration(*configuration);
    }
    SteeringExecutionBuild build(double duration = .5) {
        return builder.buildSteeringExecution(execution,
                                              host,
                                              model,
                                              registry,
                                              composition,
                                              host.current,
                                              duration,
                                              grant,
                                              work,
                                              memory);
    }
    ExecutionUpdate tick(ExecutionEvent expected) {
        const auto proposal = execution->propose(host.current, .25);
        require(proposal.command.has_value(), "owner publishes a command");
        const auto receipt = host.submit(*proposal.command, physical);
        require(host.submit(*proposal.command, physical).observation->version
                    == receipt.observation->version,
                "duplicate has no new effect");
        const auto result = execution->acknowledge(receipt);
        require(result.event == expected, "expected execution update");
        return result;
    }
    Host host;
    SteeringFacingObservation face;
    SteeringComposition composition;
    std::shared_ptr<AngularRamp> ramp = std::make_shared<AngularRamp>();
    std::shared_ptr<const MovementModel> model = ramp;
    SteeringRegistry registry;
    WorkBudget work{10000}, physicalWork{100};
    rgn_tests::TrackingResource memory;
    WorkContext physical{physicalWork, memory};
    std::optional<NavigationConfiguration> configuration;
    NavigationBuilder builder;
    std::optional<MovementExecution> execution;
};

void drive(bool ground) {
    Fixture f(ground);
    const auto build = f.build();
    require(build.status == MovementStatus::ready && f.execution && f.host.sweeps == 1
                && f.host.ordinaryChecks == 0 && !f.host.current.owner,
            "a single oriented preparation without effects");
    require(build.preference.velocity && build.preference.angularVelocity,
            "the three axes have been selected");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    require(pose(f.host.current.state.hostState).angle > 0 && f.host.current.owner == grant,
            "the first physical tick rotates while retaining authority");
    f.tick(ExecutionEvent::completed);
    require((f.host.current.state.velocity - *build.preference.velocity).length() < Host::error
                && (f.host.axis * pose(f.host.current.state.hostState).speed
                    - *build.preference.angularVelocity)
                           .length()
                       < Host::error
                && (f.host.current.state.position - *build.preference.velocity * .25).length()
                       < Host::error
                && !f.host.current.owner,
            "simultaneous realized radial, lateral and angular velocities and final release");
    require(bool(f.host.current.state.support) == ground, "physical support preserved");
}

void sweep() {
    Fixture f;
    f.configure(4096, 4);
    f.composition.radial.reset();
    f.composition.tangential.reset();
    f.composition.facing->target = SteeringTarget{forward * -1};
    f.host.wall = .99;
    require(std::sin(2.0) < f.host.wall, "initial and final orientation are clear");
    const auto blocked = f.build(1);
    require(blocked.status == MovementStatus::refused
                && blocked.refusal == MovementRefusal::collision && !f.execution
                && f.host.sweeps == 1 && !f.host.current.owner && !blocked.preference.velocity,
            "turning in place hits only in the interior");
    f.host.wall = 1.01;
    require(f.build(1).status == MovementStatus::ready && f.execution, "same turn with clearance");

    Fixture incomplete;
    incomplete.host.endpointsOnly = true;
    const auto checked = incomplete.build();
    require(checked.status == MovementStatus::unsupported
                && checked.refusal == MovementRefusal::coverage && !incomplete.execution,
            "endpoint check never counts as a whole oriented sweep");
}

void authority() {
    Fixture stale;
    require(stale.build().status == MovementStatus::ready, "bound candidate");
    ++stale.host.current.version;
    const auto rejected = stale.execution->propose(stale.host.current, .25);
    require(!rejected.command
                && rejected.update.report.problem.issue == ExecutionIssue::staleObservation,
            "same state under a newer observation cannot start the old program");

    Fixture deviate;
    require(deviate.build().status == MovementStatus::ready, "prepare the physical movement");
    require(deviate.build().status == MovementStatus::invalidInput,
            "the builder cannot overwrite an installed execution");
    deviate.tick(ExecutionEvent::began);
    deviate.host.deviate = true;
    const auto failed = deviate.tick(ExecutionEvent::failed);
    require(failed.report.problem.issue == ExecutionIssue::deviation
                && failed.report.authority == ExecutionAuthority::owned,
            "a wrong angular receipt demands interruption while ownership remains live");
    deviate.tick(ExecutionEvent::interrupted);
    require(!deviate.host.current.owner, "only the existing interrupt protocol releases control");

    Fixture wrongFacing;
    wrongFacing.face.forward = {1, 0, 0};
    require(wrongFacing.build().status == MovementStatus::refused && !wrongFacing.execution,
            "the host rejects a facing observation inconsistent with the initial pose");
    Fixture unsupported;
    unsupported.host.unsupported = true;
    const auto refused = unsupported.build();
    require(refused.status == MovementStatus::unsupported
                && refused.refusal == MovementRefusal::capability && !unsupported.execution
                && unsupported.host.sweeps == 0,
            "missing oriented locomotion cannot fall back to translation");

    Fixture profile;
    constexpr NavigationResolutionLimits limits{32, {2, 32, 2, 8192}};
    constexpr std::array durations{.5};
    const std::array entries{MovementCatalogueInput{
        "host.ramp", profile.model->revision(), profile.model, {8, durations}}};
    WorkBudget setup(1000);
    const auto catalogue = MovementCatalogueBuilder().entries(entries).build(
        {7, 1}, limits.movements, setup, profile.memory);
    require(catalogue.catalogue.has_value(), "construct movement catalogue");
    const auto settings = profile.configuration->values();
    const auto resolve = [&](std::span<const std::string_view> selection) {
        return NavigationConfigurationBuilder()
            .common(settings, {8, 1})
            .requestPolicy({})
            .movements(*catalogue.catalogue, selection, {9, 1})
            .movementRequestPolicy({})
            .resolve({10, 1}, limits, setup, profile.memory);
    };
    const auto excluded = resolve({});
    require(excluded.configuration.has_value(), "empty selection is a valid profile");
    profile.builder.configuration(*excluded.configuration);
    require(profile.build().status == MovementStatus::unsupported && profile.host.resolutions == 0,
            "a local phase cannot bypass an explicit profile selection");
    constexpr std::array<std::string_view, 1> selection{"host.ramp"};
    const auto included = resolve(selection);
    require(included.configuration.has_value(), "explicit movement selection");
    profile.builder.configuration(*included.configuration);
    require(profile.build().status == MovementStatus::ready && profile.execution,
            "the selected model can prepare the same oriented phase");
    profile.execution.reset();
    ++profile.ramp->source.revision;
    require(profile.build().status == MovementStatus::stale && !profile.execution
                && profile.host.resolutions == 1,
            "the selected model revision must still match the profile");
}

void resources() {
    Fixture f;
    f.configure(0);
    f.host.memoryFailure = true;
    require(f.build().status == MovementStatus::memoryLimit && !f.execution && f.host.sweeps == 0,
            "swallowed scratch exhaustion prevents publication");
    Fixture stale;
    stale.host.mutateRevision = true;
    require(stale.build().status == MovementStatus::stale && !stale.execution
                && stale.host.sweeps == 0,
            "resolve cannot cross a world revision");
    Fixture emptyBudget;
    WorkBudget none(0);
    const auto result = emptyBudget.builder.buildSteeringExecution(emptyBudget.execution,
                                                                   emptyBudget.host,
                                                                   emptyBudget.model,
                                                                   emptyBudget.registry,
                                                                   emptyBudget.composition,
                                                                   emptyBudget.host.current,
                                                                   .5,
                                                                   grant,
                                                                   none,
                                                                   emptyBudget.memory);
    require(result.status == MovementStatus::workLimit && !emptyBudget.execution
                && emptyBudget.host.resolutions == 0,
            "no implicit budget renewal");
    Fixture numeric;
    numeric.host.current.time = 0x1p54;
    numeric.face.epoch.time = numeric.host.current.time;
    require(numeric.build().status == MovementStatus::numericRange && !numeric.execution
                && numeric.host.resolutions == 0,
            "an unrepresentable phase clock refuses before any host callback");
    Fixture success;
    const auto ready = success.build();
    require(ready.status == MovementStatus::ready && ready.preparation.peakBytes == 0
                && ready.preparation.work + ready.preference.statistics.work == success.work.used(),
            "one cumulative budget and no host scratch allocated by the test");
    std::printf("steering execution work=%llu peak_bytes=%zu\n",
                static_cast<unsigned long long>(success.work.used()),
                ready.preparation.peakBytes);
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "choose one contract category");
        const std::string_view category(argv[1]);
        if (category == "ground")
            drive(true);
        else if (category == "volume")
            drive(false);
        else if (category == "sweep")
            sweep();
        else if (category == "authority")
            authority();
        else if (category == "resources")
            resources();
        else
            require(false, "unknown contract category");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
