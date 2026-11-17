// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/profile.h>
#include <rgn/motion/steering_guard.h>
#include <rgn/motion/steering_recipe.h>
#include <rgn/motion/steering_program.h>
#include <rgn/navigation/coordination_permit.h>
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
constexpr Vec3 obliqueAxis{0, .6, .8};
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
Vec3 rotated(Vec3 vector, Vec3 axis, double angle) {
    return vector * std::cos(angle) + cross(axis, vector) * std::sin(angle)
           + axis * (dot(axis, vector) * (1 - std::cos(angle)));
}

// Test locomotion with an analytic constant-acceleration program. Dyadic test
// times keep the compact host pose IDs reproducible across physical steps.
class AngularRamp : public MovementModel {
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
        // O(1) time and local storage. A monotone coordinate is bounded by
        // its endpoints. For a reversal of a quadratic coordinate, include
        // its middle Bezier control point to bound the whole phase. The
        // derived exponential-drag model uses only the monotone case.
        const auto control = first.position + first.velocity * ((b - a) / 2);
        const auto interior =
            [](double start, double controlPoint, double startSpeed, double endSpeed) {
                const auto reverses =
                    (startSpeed < 0 && endSpeed > 0) || (startSpeed > 0 && endSpeed < 0);
                return reverses ? controlPoint : start;
            };
        const Vec3 middle{interior(first.position.x, control.x, first.velocity.x, last.velocity.x),
                          interior(first.position.y, control.y, first.velocity.y, last.velocity.y),
                          interior(first.position.z, control.z, first.velocity.z, last.velocity.z)};
        return {MovementStatus::ready,
                Aabb::fromCorners({std::min({first.position.x, middle.x, last.position.x}),
                                   std::min({first.position.y, middle.y, last.position.y}),
                                   std::min({first.position.z, middle.z, last.position.z})},
                                  {std::max({first.position.x, middle.x, last.position.x}),
                                   std::max({first.position.y, middle.y, last.position.y}),
                                   std::max({first.position.z, middle.z, last.position.z})})};
    }
    SourceRevision source{2, 1};
};

void integrateDrag(Vec3& position, Vec3& velocity, double damping, double duration) {
    const auto exponent = -damping * duration;
    position = position + velocity * (-std::expm1(exponent) / damping);
    velocity = velocity * std::exp(exponent);
}

class DragRamp final : public AngularRamp {
public:
    explicit DragRamp(double damping) : damping_(damping) {
        source = {12, 1};
    }
    bool passiveTranslation() const noexcept override {
        return true;
    }
    double damping() const noexcept {
        return damping_;
    }
    MovementPrediction
    predict(const MovementRequest& r, Vec3 gravity, WorkContext& work) const override {
        auto position = r.initial.position;
        auto velocity = r.initial.velocity;
        integrateDrag(position, velocity, damping_, r.duration);
        if ((position - r.terminal.position).length() > 1e-10
            || (velocity - r.terminal.velocity).length() > 1e-10)
            return {MovementStatus::refused, MovementRefusal::endpoint, {}};
        return AngularRamp::predict(r, gravity, work);
    }
    MovementSampleResult
    sample(const MovementCandidate& c, double time, WorkContext& work) const override {
        auto value = AngularRamp::sample(c, time, work);
        value.sample.position = c.request().initial.position;
        value.sample.velocity = c.request().initial.velocity;
        integrateDrag(value.sample.position, value.sample.velocity, damping_, time);
        value.sample.acceleration = value.sample.velocity * -damping_;
        return value;
    }

private:
    double damping_;
};

class Host final : public SteeringMovementWorld, public MovementCommandTarget {
public:
    explicit Host(bool ground, bool roll = false)
        : axis(ground ? Vec3{0, 1, 0}
               : roll ? forward
                      : Vec3{-1, 0, 0}),
          arm(roll ? Vec3{1, 0, 0} : forward),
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
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext&) override {
        ++ordinaryChecks;
        const auto& request = candidate.request();
        if (neutralGuide && request.initial == current.state && request.terminal == current.state) {
            const auto bounds = trajectory.bounds(0, trajectory.duration());
            if (bounds.status == MovementStatus::ready
                && bounds.bounds->minimum() == current.state.position
                && bounds.bounds->maximum() == current.state.position
                && dot(current.state.position, cross(axis, arm)) < wall)
                return checked(MovementStatus::ready, MovementRefusal::none);
        }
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
        terminal.velocity = in.velocity.value_or(terminal.velocity) + terminalVelocityBias;
        if (reverseForbidden && dot(terminal.velocity, rotated(forward, axis, initial.angle)) < 0)
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        terminal.position =
            terminal.position
            + (in.observation.state.velocity + terminal.velocity) * (in.duration / 2);
        terminal.hostState =
            token(initial.angle + (initial.speed + speed) * in.duration / 2, speed);
        return {MovementStatus::ready, MovementRefusal::none, terminal};
    }
    MovementEndpointResult resolveCoasting(const SteeringLocomotionInput& in,
                                           const MovementModel& model,
                                           WorkContext& work) override {
        const auto* drag = dynamic_cast<const DragRamp*>(&model);
        if (!in.passiveTranslation || in.velocity || !drag || coastDamping != drag->damping())
            return {MovementStatus::unsupported, MovementRefusal::capability, {}};
        auto result = resolveSteering(in, work);
        if (result.state) {
            result.state->position = current.state.position;
            result.state->velocity = current.state.velocity;
            integrateDrag(
                result.state->position, result.state->velocity, *coastDamping, in.duration);
            result.state->velocity = result.state->velocity + terminalVelocityBias;
        }
        return result;
    }
    MovementBodyCheck validateCoasting(const SteeringLocomotionInput& in,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       WorkContext& work) override {
        ++passiveChecks;
        if (!coastDamping)
            return checked(MovementStatus::unsupported, MovementRefusal::capability);
        // Linear drag in this fixture preserves the velocity ray. The largest
        // speed and acceleration magnitudes both occur at the initial state.
        const auto speed = candidate.request().initial.velocity.length();
        if (speed > in.limits.maximumSpeed)
            return checked(MovementStatus::refused, MovementRefusal::velocity);
        if (speed * *coastDamping > in.limits.maximumAcceleration)
            return checked(MovementStatus::refused, MovementRefusal::acceleration);
        return validateSteering(in, candidate, trajectory, work);
    }
    MovementBodyCheck validateSteering(const SteeringLocomotionInput& in,
                                       const MovementCandidate& c,
                                       MovementTrajectory& t,
                                       WorkContext&) override {
        ++sweeps;
        if (ignoreInvalidSample) {
            require(t.sample(-1).status == MovementStatus::invalidInput,
                    "body validation observed a failed sample");
            return checked(MovementStatus::ready, MovementRefusal::none);
        }
        if (endpointsOnly)
            return {
                MovementStatus::ready, MovementRefusal::none, MovementCoverage::endpoints, source};
        const auto first = pose(c.request().initial.hostState);
        const auto last = pose(c.request().terminal.hostState);
        const auto side = cross(axis, arm);
        const auto heading = rotated(forward, axis, first.angle);
        const auto up = rotated({0, 1, 0}, axis, first.angle);
        if (in.angularVelocity
            && (!in.facing || (in.facing->forward - heading).length() > error
                || (in.facing->upHint && (*in.facing->upHint - up).length() > error)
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
        // The analytic constant-acceleration angle can reverse once. Include
        // its interior extremum, then bound the tip over the entire angle
        // interval. O(1) work/scratch excluding trajectory bounds. Separate
        // maxima for centre and tip conservatively cover combined motion.
        auto minimum = double(std::min(first.angle, last.angle));
        auto maximum = double(std::max(first.angle, last.angle));
        if (double(first.speed) * last.speed < 0) {
            const auto acceleration = (double(last.speed) - first.speed) / t.duration();
            const auto extremum =
                first.angle - double(first.speed) * first.speed / (2 * acceleration);
            minimum = std::min(minimum, extremum);
            maximum = std::max(maximum, extremum);
        }
        if (minimum < 0 || maximum > std::numbers::pi)
            return checked(MovementStatus::unsupported, MovementRefusal::coverage);
        const auto tip = std::sin(std::clamp(std::numbers::pi / 2, minimum, maximum));
        if (dot(bounds.bounds->maximum(), side) + tip >= wall)
            return checked(MovementStatus::refused, MovementRefusal::collision);
        return checked(MovementStatus::ready, MovementRefusal::none);
    }
    MovementObservation observe(MovementBody, WorkContext&) override {
        return current;
    }
    MovementStatus validateSteeringBoundary(const SteeringLocomotionInput& in,
                                            const MovementCandidate& candidate,
                                            MovementTrajectory&,
                                            SourceRevision boundary,
                                            WorkContext& work) override {
        ++boundaryChecks;
        if (!work.work.consume(1))
            return MovementStatus::workLimit;
        if (!authorizedBoundary)
            return MovementStatus::unsupported;
        if (boundary != authorizedBoundary)
            return MovementStatus::stale;
        const auto& request = candidate.request();
        const auto rate = std::abs(double(pose(request.terminal.hostState).speed));
        if (rate != 0
            && (!in.limits.facing
                || rate > in.limits.facing->maximumAngularAcceleration * stopDuration))
            return MovementStatus::refused;
        return request.terminal.velocity.length() <= in.limits.maximumAcceleration * stopDuration
                       && fallbackClear(request.terminal, request.duration)
                   ? MovementStatus::ready
                   : MovementStatus::refused;
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& work) override {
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
        const bool enters = command.kind() == MovementCommandKind::begin
                            || command.kind() == MovementCommandKind::transition;
        if (command.model()->passiveTranslation()) {
            const auto* drag = dynamic_cast<const DragRamp*>(command.model().get());
            if (!drag || coastDamping != drag->damping())
                return receipt;
        }
        if (enters) {
            if (command.steeringBoundary()
                && (command.steeringBoundary() != authorizedBoundary
                    || !fallbackClear(r.terminal, r.duration)))
                return receipt;
            if (activeBoundary && !atBoundary)
                return receipt;
        } else if (command.steeringBoundary() != activeBoundary) {
            return receipt;
        }
        if (command.kind() == MovementCommandKind::begin) {
            require(!current.owner && current.state == r.initial, "begin binds the physical state");
            if (command.coordination()
                && (!permit
                    || permit->commit(command, current, work.work) != MovementStatus::ready))
                return receipt;
            current.owner = command.execution();
            ++current.version;
        } else {
            require(current.owner == command.execution(),
                    "only the existing owner drives the body");
            if (command.coordination()
                && (!permit
                    || (command.kind() == MovementCommandKind::transition
                            ? permit->commit(command, current, work.work) != MovementStatus::ready
                            : command.kind() != MovementCommandKind::advance
                                  || !permit->matches(command, current))))
                return receipt;
            if (command.kind() == MovementCommandKind::transition)
                require(current.state == r.initial, "transition starts from the observed pose");
            if (command.kind() == MovementCommandKind::advance) {
                // Independent physical integration over the requested tick,
                // with forces from the host's own constant-acceleration law.
                const auto dt = command.end() - command.begin();
                if (command.model()->passiveTranslation()) {
                    integrateDrag(
                        current.state.position, current.state.velocity, *coastDamping, dt);
                    ++passiveTicks;
                } else {
                    const auto dv = (r.terminal.velocity - r.initial.velocity) * (dt / r.duration);
                    current.state.position =
                        current.state.position + (current.state.velocity + dv / 2) * dt;
                    current.state.velocity = current.state.velocity + dv;
                }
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
                const auto angular = pose(current.state.hostState);
                auto angle = double(angular.angle);
                if (activeBoundary) {
                    if (!atBoundary || !fallbackClear(current.state, 0))
                        return receipt;
                    // The fixture uses a verified constant deceleration to
                    // rest from the actual boundary state. No pose snap.
                    current.state.position =
                        current.state.position + current.state.velocity * (stopDuration / 2);
                    angle += angular.speed * (stopDuration / 2);
                    current.time += stopDuration;
                }
                current.state.velocity = {};
                current.state.hostState = token(angle, 0);
            }
            // The physical effect has produced a new private observation before
            // completion; publish its receipt only after the host transaction.
            ++current.version;
            if (command.phaseFinal() && command.coordination())
                require(permit->complete(command, current, error, error),
                        "finish the registered permit at the checked pose");
            if (command.final() || command.kind() == MovementCommandKind::interrupt)
                current.owner.reset();
        }
        if (enters) {
            activeBoundary = command.steeringBoundary();
            atBoundary = false;
        } else if (command.phaseFinal() && activeBoundary) {
            atBoundary = true;
        } else if (command.kind() == MovementCommandKind::interrupt) {
            activeBoundary.reset();
            atBoundary = false;
        }
        receipt.status = ExecutionReceiptStatus::applied;
        receipt.observation = current;
        receipt.coordination = command.coordination();
        receipt.steeringBoundary = command.steeringBoundary();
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
    bool fallbackClear(const MovementState& start, double beforeStop) const {
        const auto end = start.position + start.velocity * (stopDuration / 2);
        const auto side = cross(axis, arm);
        const auto angular = pose(start.hostState);
        const auto endAngle = angular.angle + angular.speed * (stopDuration / 2);
        const bool angularClear =
            angular.speed == 0
            || (fallbackAngularAcceleration
                && std::abs(angular.speed) <= *fallbackAngularAcceleration * stopDuration
                && std::min(double(angular.angle), endAngle) >= 0
                && std::max(double(angular.angle), endAngle) <= std::numbers::pi);
        // Constant-deceleration translation and angle are monotone. The
        // unit sphere covers the arm through the entire turn. O(1) work
        // and scratch, with the optional external actor's full speed bound.
        return end.finite() && start.velocity.length() <= 8 && angularClear
               && (!start.support || start.velocity.y == 0)
               && std::max(dot(start.position, side), dot(end, side)) + 1 < wall
               && (!boundaryActor
                   || (*boundaryActor - start.position).length()
                          > 2 + 8 * (beforeStop + stopDuration) + (end - start.position).length());
    }

    static constexpr double error = 1e-10;
    static constexpr double stopDuration = .5;
    SourceRevision source{1, 1};
    Vec3 axis, arm;
    MovementObservation current;
    double wall{100};
    Vec3 terminalVelocityBias{};
    bool unsupported{}, endpointsOnly{}, memoryFailure{}, mutateRevision{}, deviate{},
        neutralGuide{}, reverseForbidden{}, ignoreInvalidSample{};
    unsigned resolutions{}, sweeps{}, ordinaryChecks{}, boundaryChecks{};
    std::optional<double> coastDamping;
    unsigned passiveChecks{}, passiveTicks{};
    std::optional<ExecutionReceipt> lastReceipt;
    CoordinationPermitRegistration* permit{};
    std::optional<SourceRevision> authorizedBoundary, activeBoundary;
    std::optional<Vec3> boundaryActor;
    std::optional<double> fallbackAngularAcceleration;
    bool atBoundary{};
};

struct Fixture {
    explicit Fixture(bool ground = true, bool roll = false)
        : host(ground, roll), face{forward, {}, {host.steeringFrame(), host.current.time}},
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
    void configure(std::size_t scratch,
                   double angularSpeed = 2,
                   SteeringRangeSettings range = {4, 6, 8, 1},
                   double angularResponse = .75,
                   std::optional<AvoidancePhaseSettings> avoidance = {},
                   double linearAcceleration = 16,
                   std::optional<FleeSettings> flee = {},
                   std::optional<SteeringPredictionSettings> prediction = {},
                   std::optional<double> rendezvousResponse = {},
                   std::optional<SteeringSpringSettings> spring = {}) {
        NavigationSettings settings{
            "rgn.astar",
            {1, 1, 1},
            {scratch, Host::error, Host::error},
            {1, scratch, 0},
            {Host::error, Host::error, 0, .25, scratch},
            0,
            {},
            SteeringSettings{8,
                             linearAcceleration,
                             0,
                             1,
                             3,
                             0,
                             flee,
                             prediction,
                             range,
                             SteeringTangentialSettings{1},
                             SteeringFacingSettings{angularResponse, angularSpeed, 8},
                             SteeringPlaneSettings{1},
                             rendezvousResponse,
                             spring},
            {},
            {}};
        settings.steeringAvoidance = avoidance;
        configure(settings);
    }
    void configure(const NavigationSettings& settings) {
        auto configured = NavigationConfigurationBuilder()
                              .common(settings, {5, 1})
                              .requestPolicy({})
                              .resolve({6, 1}, 32);
        require(configured.status == ConfigurationStatus::ready, "resolve steering configuration");
        configuration = std::move(configured.configuration);
        builder.body(host.current.body, host).configuration(*configuration);
    }
    SteeringExecutionBuild build(double duration = .5,
                                 SourceRevision id = grant,
                                 const AvoidancePhaseInput* avoidance = nullptr,
                                 std::optional<SourceRevision> boundary = {}) {
        return builder.buildSteeringExecution(execution,
                                              host,
                                              model,
                                              registry,
                                              programRequest ? SteeringRequest{*programRequest}
                                                             : SteeringRequest{composition},
                                              host.current,
                                              duration,
                                              id,
                                              work,
                                              memory,
                                              avoidance,
                                              boundary);
    }
    ExecutionUpdate tick(ExecutionEvent expected) {
        const auto proposal = execution->propose(host.current, .25);
        require(proposal.command.has_value(), "owner publishes a command");
        return settle(*proposal.command, expected);
    }
    ExecutionUpdate settle(const MovementCommand& command, ExecutionEvent expected) {
        const auto receipt = host.submit(command, physical);
        require(host.submit(command, physical).observation->version == receipt.observation->version,
                "duplicate has no new effect");
        const auto result = execution->acknowledge(receipt);
        require(result.event == expected, "expected execution update");
        return result;
    }
    Host host;
    SteeringFacingObservation face;
    SteeringComposition composition;
    std::optional<SteeringRequest> programRequest;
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

void selectPlane(Fixture& f, Vec3 normal, double distance) {
    const auto& state = f.host.current;
    f.composition = {};
    f.composition.target = {state.state.position + Vec3{1, 0, 0}};
    f.composition.tangential = steeringAlgorithms::strafe;
    f.composition.tangentNormal = Vec3{0, 1, 0};
    f.composition.normal =
        SteeringPlaneRequest{steeringAlgorithms::maintainPlane,
                             {{}, normal, distance, {f.host.steeringFrame(), state.time}}};
}

void planeRealization() {
    for (const auto ground : {true, false}) {
        for (const auto sign : {-1., 1.}) {
            Fixture f(ground);
            const auto axis = ground ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
            for (unsigned phase = 0; phase < 3; ++phase) {
                const auto before = f.host.current;
                selectPlane(f, axis, sign);
                const auto built = f.build(.5, {grant.identity, phase + 1});
                require(built.status == MovementStatus::ready && f.execution
                            && f.host.current.version == before.version
                            && f.host.current.state == before.state && !f.host.current.owner,
                        "physical preparation retains the observation without effects");
                f.tick(ExecutionEvent::began);
                f.tick(ExecutionEvent::advanced);
                f.tick(ExecutionEvent::completed);
                const auto after = f.host.current;
                require(!after.owner && after.time == before.time + .5
                            && bool(after.state.support) == ground
                            && std::abs(dot(after.state.position, axis) - sign)
                                   < std::abs(dot(before.state.position, axis) - sign),
                        "observed correction approaches the plane and respects support");
                f.execution.reset();
            }
            const auto observed = f.host.current.state;
            require((observed.position - (axis * (sign * .953125) + Vec3{0, 0, -1.25})).length()
                            < Host::error
                        && observed.velocity.z == -1,
                    "three integrated ramps preserve the requested tangent");
        }
    }
}

void planeCapability() {
    Fixture f;
    const auto before = f.host.current;
    selectPlane(f, {0, 1, 0}, 1);
    f.composition.normal->target.epoch.time -= .25;
    auto built = f.build();
    require(built.status == MovementStatus::stale && !f.execution && f.host.resolutions == 0,
            "an old plane never reaches the physical adapter");
    f.composition.normal->target.epoch.time = before.time;
    built = f.build();
    require(built.status == MovementStatus::refused && built.refusal == MovementRefusal::support
                && !f.execution && f.host.sweeps == 1 && !f.host.current.owner
                && f.host.current.version == before.version && f.host.current.state == before.state,
            "the physical world refuses a correction outside its support");
}

void observeFacing(Fixture& f) {
    const auto state = pose(f.host.current.state.hostState);
    const auto axis = f.host.axis;
    f.face = {rotated(forward, axis, state.angle),
              axis * state.speed,
              {f.host.steeringFrame(), f.host.current.time},
              rotated({0, 1, 0}, axis, state.angle)};
}

void selectPose(Fixture& f, const SteeringPoseTarget& target) {
    observeFacing(f);
    f.composition = {target.translation.view(),
                     steeringAlgorithms::maintainRange,
                     {},
                     {},
                     SteeringFacingRequest{steeringAlgorithms::matchAttitude, &f.face}};
    f.composition.facing->attitudeTarget = &target.attitude;
}

void drivePose(bool ground, std::optional<Vec3> volumeAxis = {}) {
    Fixture f(ground, !ground);
    if (volumeAxis)
        f.host.axis = *volumeAxis;
    f.configure(4096, 2, {0, 0, 1, 1}, .5);
    f.host.current.state.hostState = token(0, .25);
    constexpr double angle = .375;
    constexpr double speed = .25;
    constexpr double duration = .5;
    constexpr unsigned phases = 8;
    const auto axis = f.host.axis;
    for (unsigned index = 0; index < phases; ++index) {
        const auto drift = speed * duration * index;
        const SteeringFrameObservation reference{{.5 + drift, 0, 0},
                                                 rotated(forward, axis, angle + drift),
                                                 rotated({0, 1, 0}, axis, angle + drift),
                                                 {speed, 0, 0},
                                                 axis * speed,
                                                 {f.host.steeringFrame(), f.host.current.time},
                                                 {8, index + 1}};
        const auto target =
            resolveSteeringPose(reference, {{}, {1, 0, 0}, {0, 0, 1}}, reference.epoch, f.work);
        require(target.status == SteeringStatus::ready, "observe a moving pose");
        selectPose(f, *target.target);
        const auto result = f.build(duration, {grant.identity, index + 1});
        require(result.status == MovementStatus::ready && f.execution && f.host.sweeps == index + 1
                    && f.host.ordinaryChecks == 0 && !f.host.current.owner
                    && result.preference.velocity && result.preference.angularVelocity,
                "authorize simultaneous drift correction and full attitude matching");
        if (index == 0)
            require((*result.preference.angularVelocity - axis).length() < Host::error,
                    "first angular preference includes both correction and reference rate");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        f.execution.reset();
    }
    const auto final = pose(f.host.current.state.hostState);
    const auto drift = speed * duration * phases;
    const auto attitudeError = std::abs(angle + drift - final.angle);
    const auto positionError = (Vec3{.5 + drift, 0, 0} - f.host.current.state.position).length();
    require(attitudeError < .03 && positionError < .03 && !f.host.current.owner
                && bool(f.host.current.state.support) == ground,
            "the physical body follows the moving position and attitude");
    std::printf("%s position_error=%.8f angular_error=%.8f\n",
                volumeAxis ? "oblique relative pose" : "relative pose",
                positionError,
                attitudeError);
}

void poseRefusals() {
    Fixture ground;
    ground.configure(4096, 4, {0, 0, 1, 1});
    const SteeringEpoch epoch{ground.host.steeringFrame(), ground.host.current.time};
    const SteeringPoseTarget roll{{{}}, {forward, {}, epoch, Vec3{0, -1, 0}}};
    selectPose(ground, roll);
    auto result = ground.build(1);
    require(result.status == MovementStatus::unsupported
                && result.refusal == MovementRefusal::capability && !ground.execution
                && ground.host.sweeps == 0 && !ground.host.current.owner,
            "planar locomotion refuses a roll without projecting it away");

    Fixture volume(false, true);
    volume.configure(4096, 4, {0, 0, 1, 1});
    selectPose(volume, roll);
    volume.host.wall = .99;
    result = volume.build(1);
    require(result.status == MovementStatus::refused && result.refusal == MovementRefusal::collision
                && volume.host.sweeps == 1 && !volume.execution && !volume.host.current.owner,
            "a roll with clear endpoints still refuses an intermediate collision");
    volume.host.wall = 1.01;
    require(volume.build(1).status == MovementStatus::ready && volume.execution,
            "the same roll is admissible with clearance");

    Fixture oblique(false, true);
    oblique.host.axis = obliqueAxis;
    oblique.configure(4096, 4, {0, 0, 1, 1}, .6);
    constexpr double desiredAngle = 2.5;
    const SteeringPoseTarget tilted{{{}},
                                    {rotated(forward, obliqueAxis, desiredAngle),
                                     {},
                                     oblique.face.epoch,
                                     rotated({0, 1, 0}, obliqueAxis, desiredAngle)}};
    selectPose(oblique, tilted);
    oblique.host.wall = .99;
    // With the capped terminal rate 4, the phase turns from 0 to 2 rad.
    // The tip meets the wall only near pi/2 along its circular arc.
    require(std::sin(2.) < oblique.host.wall, "the terminal pose clears the wall");
    const auto rejected = oblique.build(1);
    require(rejected.status == MovementStatus::refused
                && rejected.refusal == MovementRefusal::collision && oblique.host.sweeps == 1
                && !oblique.execution && !oblique.host.current.owner,
            "a tilted rotation refuses an interior contact before any command");
    oblique.host.wall = 1.01;
    require(oblique.build(1).status == MovementStatus::ready && oblique.execution,
            "the oblique body fits when the wall clears the entire arc");
    oblique.tick(ExecutionEvent::began);
    for (unsigned step = 0; step < 3; ++step)
        oblique.tick(ExecutionEvent::advanced);
    oblique.tick(ExecutionEvent::completed);
    const auto arrival = oblique.execution->arrival();
    require(pose(oblique.host.current.state.hostState).angle == 2 && !oblique.host.current.owner
                && arrival && arrival->state == oblique.host.current.state,
            "the oblique turn completes under the confirmed observed attitude");
}

void seekDirect(Fixture& f, Vec3 direction = {1, 0, 0}) {
    f.composition = {{direction * 8}};
    f.composition.linear = steeringAlgorithms::seek;
}

AvoidancePopulation localPopulation(Fixture& f,
                                    MovementObservation peer,
                                    NeighborKnowledge knowledge,
                                    double coverage = 16,
                                    double horizon = .5) {
    const auto& self = f.host.current;
    const auto box = [](Vec3 position, Vec3 extent) {
        return *Aabb::fromCorners(position - extent, position + extent);
    };
    const Vec3 extent{coverage, coverage, coverage};
    const std::array actors{
        NeighborObservation{
            self, box(self.state.position, {1.01, .1, .1}), NeighborKnowledge::linearVelocity, {}},
        NeighborObservation{peer, box(peer.state.position, {.2, .2, .2}), knowledge, {}}};
    const auto snapshot =
        NeighborPopulationBuilder().observations(actors).build({{30, self.version},
                                                                f.host.steeringFrame(),
                                                                self.time,
                                                                self.time,
                                                                box(self.state.position, extent)},
                                                               {2, 2, 8192},
                                                               f.work,
                                                               f.memory);
    require(snapshot.status == NeighborStatus::ready, "publish the two observed bodies");
    auto result = AvoidancePopulation::prepare(
        snapshot.source, {horizon, 8, 1.1, .05, {0, 0, 1}, 1e-8, 1e-8, 1e-9}, f.work);
    require(result.status == NeighborStatus::ready, "prepare bounded independent actors");
    return std::move(*result.population);
}

MovementObservation externalAt(const Fixture& f, Vec3 position) {
    const auto& self = f.host.current;
    return {{9}, self.source, 1, self.time, {position, {}, self.state.support, {}}, {}};
}

AvoidancePhaseSettings localAvoidance(const Fixture& f) {
    return {f.host.steeringFrame(), 0, 1, 5};
}

void selectDrive(Fixture& f, std::string_view key, SteeringDriveTarget target) {
    f.composition = {};
    f.composition.drive =
        SteeringDriveRequest{key, target, {f.host.steeringFrame(), f.host.current.time}};
}

constexpr double coastDamping = 2 * std::numbers::ln2;

void enableCoasting(Fixture& f) {
    f.model = std::make_shared<DragRamp>(coastDamping);
    f.host.coastDamping = coastDamping;
    selectDrive(f, steeringAlgorithms::coast, SteeringCoastTarget{});
}

void coastRealization() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const auto direction = ground ? Vec3{1, 0, 0} : Vec3{0, 0, -1};
        f.host.current.state.velocity = direction * 2;
        enableCoasting(f);
        f.composition.terminalSpeedLimit = 1.25;
        if (!ground) {
            f.composition.facing = SteeringFacingRequest{
                steeringAlgorithms::faceTarget, &f.face, {}, {}, SteeringTarget{{0, 8, 0}}};
        }
        const auto before = f.host.current;
        const auto built = f.build();
        require(built.status == MovementStatus::ready && built.preference.passiveTranslation
                    && !built.preference.velocity && f.execution && f.host.passiveChecks == 1
                    && f.host.current.state == before.state && !f.host.current.owner,
                "coasting is prepared as a read-only passive phase");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        const auto observed = f.host.current;
        require(f.host.passiveTicks == 2 && observed.time == before.time + .5
                    && (observed.state.position - direction / coastDamping).length() < Host::error
                    && (observed.state.velocity - direction).length() < Host::error
                    && bool(observed.state.support) == ground && !observed.owner,
                "host drag is independently integrated before the receipt releases authority");
        require(ground || pose(observed.state.hostState).angle == .5,
                "independent rotation is realized alongside passive translation");
    }
}

void coastContracts() {
    Fixture f;
    f.host.current.state.velocity = {2, 0, 0};
    selectDrive(f, steeringAlgorithms::coast, SteeringCoastTarget{});
    auto result = f.build();
    require(result.status == MovementStatus::unsupported
                && result.refusal == MovementRefusal::capability && !f.execution
                && f.host.resolutions == 0,
            "an active movement model cannot be used for coasting");
    f.model = std::make_shared<DragRamp>(coastDamping);
    result = f.build();
    require(result.status == MovementStatus::unsupported && !f.execution && f.host.resolutions == 0,
            "the world must opt into the same passive dynamics");
    enableCoasting(f);
    f.composition.drive->epoch.time -= .25;
    require(f.build().status == MovementStatus::stale && !f.execution && f.host.resolutions == 0,
            "a stale coast request is refused before host resolution");
    enableCoasting(f);
    f.host.terminalVelocityBias = {0, .25, 0};
    result = f.build();
    require(result.status == MovementStatus::refused && result.refusal == MovementRefusal::velocity
                && !f.execution && f.host.passiveChecks == 0,
            "a passive endpoint must preserve the velocity ray");
    f.host.terminalVelocityBias = {};
    f.configure(8192, 2, {4, 6, 8, 1}, .75, {}, 2.5);
    result = f.build();
    require(result.status == MovementStatus::refused
                && result.refusal == MovementRefusal::acceleration && !f.execution
                && f.host.passiveChecks == 1,
            "the host checks instantaneous acceleration across the trajectory");
    f.configure(8192);
    f.composition.terminalSpeedLimit = .75;
    const auto capped = f.build();
    require(capped.status == MovementStatus::refused && capped.refusal == MovementRefusal::velocity
                && !f.execution && !f.host.current.owner,
            "a tight terminal cap refuses passive motion before acquiring authority");
    f.composition.terminalSpeedLimit.reset();
    require(f.build().status == MovementStatus::ready && f.execution,
            "valid passive motion is prepared");
    const auto before = f.host.current;
    f.host.coastDamping.reset();
    const auto proposal = f.execution->propose(before, .25);
    require(proposal.command.has_value(), "prepare the existing begin command");
    const auto declined = f.host.submit(*proposal.command, f.physical);
    require(declined.status == ExecutionReceiptStatus::declined
                && f.host.current.state == before.state && f.host.current.version == before.version
                && !f.host.current.owner,
            "loss of the physical capability before begin has no effect");
}

void coastCoverage() {
    for (const auto clear : {true, false}) {
        Fixture f;
        f.host.current.state.velocity = {clear ? 2. : 4., 0, 0};
        enableCoasting(f);
        f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f));
        require(f.build().status == MovementStatus::missingData && f.host.resolutions == 0,
                "configured avoidance still needs a current snapshot");
        const auto population = localPopulation(
            f, externalAt(f, {clear ? 9. : 6., 0, 0}), NeighborKnowledge::positionOnly);
        const AvoidancePhaseInput input{population, 0, {}, nullptr, true};
        const auto before = f.host.current;
        const auto built = f.build(.5, grant, &input);
        require(!built.avoidedVelocity && f.host.passiveChecks == 1 && !f.host.current.owner
                    && f.host.current.state == before.state
                    && f.host.current.version == before.version,
                "avoidance checks the passive trace without producing an active velocity");
        if (clear) {
            require(built.status == MovementStatus::ready && f.execution,
                    "a covered passive path can be admitted");
            f.tick(ExecutionEvent::began);
            f.tick(ExecutionEvent::advanced);
            f.tick(ExecutionEvent::completed);
            require((f.host.current.state.velocity - Vec3{1, 0, 0}).length() < Host::error
                        && !f.host.current.owner,
                    "the observed endpoint follows the passive dynamics");
        } else {
            require(built.status == MovementStatus::unsupported
                        && built.refusal == MovementRefusal::coverage && !f.execution,
                    "missing separation refuses the passive phase before effects");
        }
    }
}

void speedLimitRealization() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const auto direction = ground ? Vec3{1, 0, 0} : Vec3{0, 0, -1};
        f.host.current.state.velocity = direction * 4;
        selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{direction * 8});
        f.composition.terminalSpeedLimit = 2;
        const auto built = f.build();
        require(built.status == MovementStatus::ready && built.preference.terminalSpeedLimit == 2
                    && built.preference.velocity == direction * 2 && f.execution,
                "active phase reaches its terminal cap from overspeed");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        require(f.host.current.state.velocity == direction * 2
                    && f.host.current.state.position == direction * 1.5 && !f.host.current.owner,
                "physical receipts preserve the initial speed and observed deceleration");
    }
    Fixture turning(false);
    turning.host.current.state.velocity = {8, 0, 0};
    selectDrive(turning, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{3, 4, 0}});
    turning.composition.terminalSpeedLimit = 5;
    turning.configure(8192, 2, {4, 6, 8, 1}, .75, {}, 10);
    const auto turningPhase = turning.build();
    require(turningPhase.status == MovementStatus::ready && turningPhase.preference.velocity
                && turningPhase.preference.velocity->length() > 5 && turning.execution,
            "project onto the speed and reach intersection when regulation alone exceeds the cap");
    turning.tick(ExecutionEvent::began);
    turning.tick(ExecutionEvent::advanced);
    turning.tick(ExecutionEvent::completed);
    const auto observed = turning.host.current.state.velocity;
    require((observed - Vec3{4, 3, 0}).length() < 2 * Host::error && observed.length() <= 5,
            "the observed turn reaches the common boundary of the velocity balls");
}

void speedLimitPassive() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        f.host.current.state.velocity = {2, 0, 0};
        enableCoasting(f);
        f.composition.terminalSpeedLimit = .75;
        const auto rejected = f.build();
        require(rejected.status == MovementStatus::refused
                    && rejected.refusal == MovementRefusal::velocity && !f.execution
                    && f.host.passiveChecks == 0,
                "the passive endpoint cannot be clamped to meet an incompatible cap");
        f.composition.terminalSpeedLimit = 1;
        const auto admitted = f.build();
        require(admitted.status == MovementStatus::ready && admitted.preference.passiveTranslation
                    && !admitted.preference.velocity && f.host.passiveChecks == 1 && f.execution,
                "the terminal cap stays separate from the host's whole-phase profile");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        require(f.host.passiveTicks == 2
                    && std::abs(f.host.current.state.velocity.x - 1) < Host::error,
                "the host keeps its passive dynamics to the observed endpoint");
    }
}

void speedLimitAvoidance() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const auto direction = ground ? Vec3{1, 0, 0} : Vec3{0, 0, -1};
        selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{direction * 8});
        f.composition.terminalSpeedLimit = 1;
        f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f));
        const auto population =
            localPopulation(f, externalAt(f, direction * 9), NeighborKnowledge::positionOnly);
        const AvoidancePhaseInput incompatible{
            population, 0, {}, nullptr, true, AvoidanceVelocityPlane{direction, 2, 0}};
        const auto refused = f.build(.5, grant, &incompatible);
        require(refused.status == MovementStatus::refused
                    && refused.refusal == MovementRefusal::velocity && f.host.resolutions == 0
                    && !f.execution,
                "the avoidance plane cannot demand a speed outside the contextual cap");
        const AvoidancePhaseInput input{
            population,
            0,
            {},
            nullptr,
            true,
            ground ? std::optional{AvoidanceVelocityPlane{{0, 1, 0}, 0, 0}} : std::nullopt};
        const auto built = f.build(.5, grant, &input);
        require(built.status == MovementStatus::ready && built.preference.velocity == direction
                    && built.avoidedVelocity && built.avoidedVelocity->length() <= 1
                    && built.avoidedVelocity->length() > .9 && f.host.sweeps == 1,
                "avoidance projects with the same speed cap, on a plane and in space");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        require((f.host.current.state.velocity - *built.avoidedVelocity).length() < Host::error
                    && !f.host.current.owner,
                "the observed capped velocity matches the projected command");
    }
}

void speedLimitRefusals() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{8, 0, 0}});
    f.composition.terminalSpeedLimit = 2;
    f.host.current.state.velocity = {4, 0, 0};
    f.configure(8192, 2, {4, 6, 8, 1}, .75, {}, 2);
    const auto unreachable = f.build();
    require(unreachable.status == MovementStatus::refused
                && unreachable.refusal == MovementRefusal::velocity
                && unreachable.preference.velocity == Vec3{3, 0, 0} && f.host.resolutions == 0
                && !f.execution,
            "the speed and reach balls must intersect before asking the host");
    f.configure(8192);
    f.host.terminalVelocityBias = {Host::error / 2, 0, 0};
    const auto exceeded = f.build();
    require(exceeded.status == MovementStatus::refused
                && exceeded.refusal == MovementRefusal::velocity && f.host.resolutions == 1
                && f.host.sweeps == 0 && !f.execution && !f.host.current.owner,
            "tracking tolerance cannot enlarge the certified terminal cap");

    f.host.terminalVelocityBias = {};
    f.composition.terminalSpeedLimit = 0;
    require(f.build().status == MovementStatus::ready && f.execution,
            "a literal zero terminal cap admits a reachable stop");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    require(f.host.current.state.velocity == Vec3{} && !f.host.current.owner,
            "the stop is observed before authority is released");
}

void verticalRateRealization() {
    for (const auto up : {Vec3{0, 1, 0}, Vec3{0, 0, -1}}) {
        for (const auto sign : {-1., 1.}) {
            Fixture f(false);
            const Vec3 origin{4, 8, 12};
            f.host.current.state.position = origin;
            selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{3, 0, 0}});
            f.composition.normalVelocity = SteeringNormalVelocityTarget{
                up * 3, 4 * sign, {f.host.steeringFrame(), f.host.current.time}};
            f.composition.facing = SteeringFacingRequest{steeringAlgorithms::faceTarget,
                                                         &f.face,
                                                         {},
                                                         {},
                                                         SteeringTarget{origin + Vec3{0, 8, 0}}};
            f.composition.terminalSpeedLimit = 2.5;
            const auto result = f.build();
            require(
                result.status == MovementStatus::ready
                    && result.preference.velocity == (Vec3{1.5, 0, 0} + up * (2 * sign))
                    && result.preference.angularVelocity && f.execution
                    && f.host.current.state.position == origin,
                "prepare ascent or descent with a tangent, independent facing and terminal cap");
            f.tick(ExecutionEvent::began);
            f.tick(ExecutionEvent::advanced);
            f.tick(ExecutionEvent::completed);
            const auto& observed = f.host.current;
            require(
                (observed.state.velocity - *result.preference.velocity).length() < 2 * Host::error
                    && observed.state.velocity.length() <= 2.5
                    && (observed.state.position - origin - observed.state.velocity * .25).length()
                           < Host::error
                    && pose(observed.state.hostState).angle == .5 && !observed.owner,
                "the physical receipt confirms vertical and tangent progress plus rotation");
        }
    }
}

void verticalDatumRealization() {
    for (const auto up : {Vec3{0, 1, 0}, Vec3{0, 0, -1}}) {
        for (const auto sign : {-1., 1.}) {
            Fixture f(false);
            const Vec3 datum{4, 8, 12};
            const auto normal = up * sign;
            f.host.current.state.position = datum + normal * 2;
            f.host.current.state.velocity = normal * .5;
            const std::array expectedLevels{2.125, 2.09375, 2.0390625};
            const std::array expectedRates{0., -.125, -.09375};
            // Positive altitude uses up, positive depth uses down.
            for (std::size_t phase = 0; phase < expectedLevels.size(); ++phase) {
                selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{1, 0, 0}});
                f.composition.normal = SteeringPlaneRequest{
                    steeringAlgorithms::maintainPlane,
                    {datum, normal * 3, 2, {f.host.steeringFrame(), f.host.current.time}}};
                const auto result = f.build(.5, {grant.identity, phase + 1});
                require(result.status == MovementStatus::ready
                            && result.preference.velocity
                                   == (Vec3{1, 0, 0} + normal * expectedRates[phase])
                            && f.execution,
                        "a signed level at the datum leaves the lateral motion available");
                f.tick(ExecutionEvent::began);
                f.tick(ExecutionEvent::advanced);
                f.tick(ExecutionEvent::completed);
                const auto& observed = f.host.current;
                require(dot(observed.state.position - datum, normal) == expectedLevels[phase]
                            && dot(observed.state.velocity, normal) == expectedRates[phase]
                            && !observed.owner,
                        "the observed drift is corrected relative to the host's datum");
                f.execution.reset();
            }
            require(f.host.current.state.position.x == datum.x + 1.25,
                    "level hold allows measured tangent motion through consecutive phases");
        }
    }
}

void verticalRefusals() {
    Fixture ground;
    ground.composition = {};
    ground.composition.normalVelocity = SteeringNormalVelocityTarget{
        {0, 1, 0}, 2, {ground.host.steeringFrame(), ground.host.current.time - .25}};
    const auto before = ground.host.current;
    auto result = ground.build();
    require(result.status == MovementStatus::stale && ground.host.resolutions == 0
                && !ground.execution,
            "stale vertical observations are rejected before the host");
    ground.composition.normalVelocity->epoch.time = before.time;
    result = ground.build();
    require(result.status == MovementStatus::refused && result.refusal == MovementRefusal::support
                && ground.host.sweeps == 1 && !ground.execution
                && ground.host.current.state == before.state
                && ground.host.current.version == before.version && !ground.host.current.owner,
            "normal velocity cannot leave a support that the host must preserve");
    Fixture volume(false);
    volume.composition = {};
    volume.composition.normalVelocity = SteeringNormalVelocityTarget{
        {0, 0, -1}, -2, {volume.host.steeringFrame(), volume.host.current.time}};
    volume.host.unsupported = true;
    result = volume.build();
    require(result.status == MovementStatus::unsupported
                && result.refusal == MovementRefusal::capability && volume.host.resolutions == 1
                && !volume.execution && !volume.host.current.owner,
            "the volume host must opt in to realizing the motion");
}

SteeringRegionResult
regionTarget(Fixture& f, PointRelation relation, std::span<const Vec3> candidates) {
    const auto& observation = f.host.current;
    const SteeringEpoch epoch{f.host.steeringFrame(), observation.time};
    return resolveSteeringRegion({observation.state.position, relation, candidates, epoch, {14, 1}},
                                 observation.state.position,
                                 epoch,
                                 f.work);
}

void regionRealization() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const auto direction = ground ? Vec3{1, 0, 0} : Vec3{0, 0, -1};
        const std::array candidates{direction * -6, direction * 2};
        const auto hostContains = [&](Vec3 position) {
            return (position - candidates.front()).length() <= .25
                   || (position - candidates.back()).length() <= .25;
        };
        const auto selected = regionTarget(f, PointRelation::outside, candidates);
        require(selected.target && selected.target->position == candidates.back()
                    && !hostContains(f.host.current.state.position),
                "the host supplies two disjoint acceptable goal components");
        f.composition = {};
        f.composition.target = selected.target->view();
        f.composition.linear = steeringAlgorithms::arrive;
        const auto built = f.build();
        require(built.status == MovementStatus::ready && f.host.sweeps == 1 && !f.host.current.owner
                    && f.execution,
                "prepare the selected approach under the usual body sweep");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        require(hostContains(f.host.current.state.position)
                    && f.host.current.state.position == selected.target->position
                    && !f.host.current.owner && bool(f.host.current.state.support) == ground,
                "the observed body enters the chosen component under the existing authority");

        Fixture settled(ground);
        settled.host.current.state.position = candidates.back();
        const auto stay = regionTarget(settled, PointRelation::inside, {});
        require(stay.target && hostContains(stay.target->position),
                "the acceptable position is itself a target");
        settled.composition = {};
        settled.composition.target = stay.target->view();
        settled.composition.linear = steeringAlgorithms::seek;
        const auto held = settled.build();
        require(held.status == MovementStatus::ready && held.preference.velocity == Vec3{}
                    && settled.execution,
                "prepare a hold when already at rest in the region");
        settled.tick(ExecutionEvent::began);
        settled.tick(ExecutionEvent::advanced);
        settled.tick(ExecutionEvent::completed);
        require(settled.host.current.state.position == stay.target->position
                    && settled.host.current.state.velocity == Vec3{} && !settled.host.current.owner,
                "an acceptable stationary body stays in place through the receipt");
    }
}

void regionRefusals() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const auto direction = ground ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
        const std::array candidates{direction * -3, direction * 2};
        const auto selected = regionTarget(f, PointRelation::outside, candidates);
        require(selected.target && selected.target->position == candidates.back(),
                "select the near point independently of the path");
        f.composition = {};
        f.composition.target = selected.target->view();
        f.composition.linear = steeringAlgorithms::arrive;
        const auto before = f.host.current;
        f.host.wall = 1.5;
        const auto blocked = f.build();
        require(blocked.status == MovementStatus::refused
                    && blocked.refusal == MovementRefusal::collision && f.host.resolutions == 1
                    && f.host.sweeps == 1 && !f.execution && f.host.current.state == before.state
                    && !f.host.current.owner,
                "the blocked approach does not publish or try an alternative implicitly");
        f.host.current.time += .25;
        const auto stale = f.build();
        require(stale.status == MovementStatus::stale
                    && stale.preference.status == SteeringStatus::staleTarget
                    && f.host.resolutions == 1 && !f.execution && !f.host.current.owner,
                "an old resolved target is refused before another physical attempt");
    }
}

void driveRealization() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const auto desired = ground ? Vec3{2, 0, 0} : Vec3{0, 2, 1};
        selectDrive(f,
                    steeringAlgorithms::moveDirection,
                    SteeringDirectionTarget{desired * 4, desired.length()});
        const auto before = f.host.current;
        auto built = f.build();
        require(built.status == MovementStatus::ready && f.execution && !f.host.current.owner
                    && f.host.current.state == before.state
                    && f.host.current.version == before.version,
                "direction is prepared without applying a motion");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        const auto driven = f.host.current;
        require((driven.state.position - desired * .25).length() < Host::error
                    && (driven.state.velocity - desired).length() < Host::error
                    && driven.time == before.time + .5 && !driven.owner,
                "direction is observed after physical integration");
        f.execution.reset();
        selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{}});
        built = f.build(.5, {grant.identity, 2});
        require(built.status == MovementStatus::ready && f.execution && !f.host.current.owner,
                "prepare the zero-velocity setpoint from the observed motion");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        const auto stopped = f.host.current;
        require((stopped.state.position - desired * .5).length() < Host::error
                    && stopped.state.velocity == Vec3{} && stopped.time == before.time + 1
                    && bool(stopped.state.support) == ground && !stopped.owner,
                "braking advances the body until the observed stop");
    }
}

void accelerationRealization() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const Vec3 initial{1, 0, 0};
        const auto acceleration = ground ? Vec3{2, 0, 0} : Vec3{2, 1, -1};
        const auto terminal = initial + acceleration * .5;
        f.host.current.state.velocity = initial;
        selectDrive(f,
                    steeringAlgorithms::accelerate,
                    SteeringDirectedAccelerationTarget{acceleration * 4, acceleration.length()});
        const auto before = f.host.current;
        auto built = f.build();
        require(built.status == MovementStatus::ready && f.execution && !f.host.current.owner
                    && f.host.current.state == before.state
                    && f.host.current.version == before.version,
                "the acceleration preference prepares without actuation");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        const auto accelerated = f.host.current;
        require((accelerated.state.position - (initial + terminal) * .25).length() < Host::error
                    && (accelerated.state.velocity - terminal).length() < Host::error
                    && accelerated.time == before.time + .5 && !accelerated.owner,
                "the independent integration observes the requested velocity change");
        f.execution.reset();
        selectDrive(f, steeringAlgorithms::matchAcceleration, SteeringAccelerationTarget{{}});
        built = f.build(.5, {grant.identity, 2});
        require(built.status == MovementStatus::ready && f.execution && !f.host.current.owner,
                "zero acceleration starts from the observed velocity");
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        const auto held = f.host.current;
        require((held.state.position - (accelerated.state.position + terminal * .5)).length()
                        < Host::error
                    && (held.state.velocity - terminal).length() < Host::error
                    && held.time == before.time + 1 && bool(held.state.support) == ground
                    && !held.owner,
                "zero acceleration maintains the observed speed in this host model");
    }
}

void brakeRealization() {
    for (const auto ground : {true, false}) {
        Fixture f(ground);
        const Vec3 direction = ground ? Vec3{1, 0, 0} : Vec3{0, 0, -1};
        f.host.current.state.velocity = direction * 2;
        const auto initial = f.host.current;
        for (const auto rate : {2., 8.}) {
            const auto before = f.host.current;
            selectDrive(f, steeringAlgorithms::brake, SteeringBrakeTarget{rate});
            const auto built = f.build(.5, {grant.identity, before.version});
            require(built.status == MovementStatus::ready && f.execution
                        && f.host.current.state == before.state
                        && f.host.current.version == before.version && !f.host.current.owner,
                    "brake preparation leaves the observed state intact");
            f.tick(ExecutionEvent::began);
            f.tick(ExecutionEvent::advanced);
            f.tick(ExecutionEvent::completed);
            const auto observed = f.host.current;
            const auto speed = rate == 2 ? 1. : 0.;
            require(observed.time == before.time + .5
                        && observed.state.velocity == direction * speed
                        && dot(observed.state.position - before.state.position, direction) > 0
                        && bool(observed.state.support) == ground && !observed.owner,
                    "physical braking advances along the initial direction until confirmed rest");
            f.execution.reset();
        }
        require(f.host.current.state.position == initial.state.position + direction,
                "the independently integrated two-phase stopping distance is one unit");
    }
}

void brakeConstraint() {
    Fixture wall;
    wall.host.current.state.velocity = {2, 0, 0};
    wall.host.wall = .375;
    selectDrive(wall, steeringAlgorithms::brake, SteeringBrakeTarget{4});
    const auto before = wall.host.current;
    const auto blocked = wall.build();
    require(blocked.status == MovementStatus::refused
                && blocked.refusal == MovementRefusal::collision && !wall.execution
                && wall.host.sweeps == 1 && !wall.host.current.owner
                && wall.host.current.state == before.state
                && wall.host.current.version == before.version,
            "the body sweep refuses a wall inside the braking distance");

    Fixture crossing;
    crossing.host.current.state.velocity = {4, 0, 0};
    crossing.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(crossing));
    selectDrive(crossing, steeringAlgorithms::brake, SteeringBrakeTarget{2});
    require(crossing.build().status == MovementStatus::missingData
                && crossing.host.resolutions == 0,
            "the brake cannot bypass configured neighbor observations");
    const auto population = localPopulation(
        crossing, externalAt(crossing, {6.5, 0, 0}), NeighborKnowledge::positionOnly);
    const AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    const auto start = crossing.host.current;
    const auto unsafe = crossing.build(.5, grant, &input);
    require(unsafe.status == MovementStatus::unsupported
                && unsafe.refusal == MovementRefusal::coverage
                && unsafe.preference.velocity == Vec3{3, 0, 0} && !unsafe.avoidedVelocity
                && crossing.host.resolutions == 1 && crossing.host.sweeps == 1
                && !crossing.execution && crossing.host.current.state == start.state
                && crossing.host.current.version == start.version && !crossing.host.current.owner,
            "a projected end velocity still needs a continuous separation proof");
}

void verifyDirectAvoidance(Fixture& f, Vec3 direction, bool ground) {
    const auto settings = localAvoidance(f);
    f.configure(8192, 2, {4, 6, 8, 1}, .75, settings);
    const auto population =
        localPopulation(f, externalAt(f, direction * 6.5), NeighborKnowledge::positionOnly);
    const AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    const auto admitted = f.build(.5, grant, &input);
    require(admitted.status == MovementStatus::ready && admitted.preference.velocity
                && admitted.avoidedVelocity && f.host.sweeps == 1 && !f.host.current.owner,
            "prepare direct steering and check the resulting sweep before effects");
    const auto preferred = dot(*admitted.preference.velocity, direction);
    const auto projected = dot(*admitted.avoidedVelocity, direction);
    require(projected > 0 && projected < preferred - .1,
            "an independent actor changes the terminal velocity");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    const auto progress = dot(f.host.current.state.position, direction);
    // The independent actor advances straight towards the body at the
    // maximum declared speed. Its actual path was not in the snapshot.
    const auto gap = (direction * (6.5 - 8 * .5) - f.host.current.state.position).length();
    require(!f.host.current.owner && bool(f.host.current.state.support) == ground && progress > 0
                && gap > 1.5 && (ground || f.host.current.state.position.y > 0)
                && (f.host.current.state.velocity - *admitted.avoidedVelocity).length()
                       < Host::error,
            "the physical body makes progress with the admitted velocity");
    std::printf("direct avoidance preferred=%.6f applied=%.6f progress=%.6f gap=%.6f\n",
                preferred,
                projected,
                progress,
                gap);
}

void directAvoidance(bool ground, bool setpoint = false) {
    Fixture f(ground);
    const Vec3 direction = ground ? Vec3{1, 0, 0} : Vec3{.6, .8, 0};
    if (setpoint)
        selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{direction * 8});
    else
        seekDirect(f, direction);
    verifyDirectAvoidance(f, direction, ground);
}

void accelerationConstraint() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::matchAcceleration, SteeringAccelerationTarget{{0, 2, 0}});
    const auto before = f.host.current;
    const auto built = f.build();
    require(built.status == MovementStatus::refused && built.refusal == MovementRefusal::support
                && !f.execution && f.host.sweeps == 1 && !f.host.current.owner
                && f.host.current.version == before.version && f.host.current.state == before.state,
            "a vertical acceleration request cannot override support");
    for (const auto ground : {true, false}) {
        Fixture crossing(ground);
        const Vec3 direction = ground ? Vec3{1, 0, 0} : Vec3{.6, .8, 0};
        selectDrive(crossing,
                    steeringAlgorithms::matchAcceleration,
                    SteeringAccelerationTarget{direction * 16});
        verifyDirectAvoidance(crossing, direction, ground);
    }
}

void driveConstraint() {
    Fixture f;
    selectDrive(f, steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{0, 1, 0}});
    const auto before = f.host.current;
    f.composition.drive->epoch.time -= .25;
    require(f.build().status == MovementStatus::stale && !f.execution && f.host.resolutions == 0,
            "the host never receives a stale direct setpoint");
    f.composition.drive->epoch.time = before.time;
    const auto built = f.build();
    require(built.status == MovementStatus::refused && built.refusal == MovementRefusal::support
                && !f.execution && f.host.sweeps == 1 && !f.host.current.owner
                && f.host.current.version == before.version && f.host.current.state == before.state,
            "the direct setpoint cannot override physical support");
    directAvoidance(true, true);
    directAvoidance(false, true);
}

void directAvoidanceRefusals() {
    Fixture f;
    seekDirect(f);
    auto settings = localAvoidance(f);
    const auto population =
        localPopulation(f, externalAt(f, {6.5, 0, 0}), NeighborKnowledge::positionOnly);
    const AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    require(f.build(.5, grant, &input).status == MovementStatus::unsupported,
            "the unconfigured service cannot be selected at the call site");
    f.configure(8192, 2, {4, 6, 8, 1}, .75, settings);
    require(f.build().status == MovementStatus::missingData,
            "configured avoidance cannot silently fall back");
    const AvoidancePhaseInput uncovered{population, 0};
    auto result = f.build(.5, grant, &uncovered);
    require(result.status == MovementStatus::unsupported
                && result.refusal == MovementRefusal::coverage && f.host.resolutions == 0,
            "the phase-wide hull is required before asking for an endpoint");
    ++f.host.current.version;
    require(f.build(.5, grant, &input).status == MovementStatus::stale && !f.execution
                && f.host.resolutions == 0,
            "the exact observation must match the snapshot");
    --f.host.current.version;

    WorkBudget limited(5);
    result = f.builder.buildSteeringExecution(f.execution,
                                              f.host,
                                              f.model,
                                              f.registry,
                                              f.composition,
                                              f.host.current,
                                              .5,
                                              grant,
                                              limited,
                                              f.memory,
                                              &input);
    require(result.status == MovementStatus::workLimit && !f.execution && !result.avoidedVelocity
                && f.host.resolutions == 0,
            "projection needs work credits even with valid observations");
    f.composition.linear.reset();
    f.composition.facing =
        SteeringFacingRequest{steeringAlgorithms::faceTarget, &f.face, f.host.axis};
    result = f.build(.5, grant, &input);
    require(result.status == MovementStatus::unsupported
                && result.refusal == MovementRefusal::capability && f.host.resolutions == 0,
            "an angular-only phase supplies no linear avoidance preference");
    seekDirect(f);

    f.configure(0, 2, {4, 6, 8, 1}, .75, settings);
    result = f.build(.5, grant, &input);
    require(result.status == MovementStatus::memoryLimit && !f.execution && !result.avoidedVelocity
                && f.host.resolutions == 0,
            "projection scratch is charged to the local preparation");

    settings.trackingError = 2;
    f.configure(8192, 2, {4, 6, 8, 1}, .75, settings);
    result = f.build(.5, grant, &input);
    require(result.status == MovementStatus::unsupported
                && result.refusal == MovementRefusal::coverage && !f.execution
                && !result.avoidedVelocity && f.host.sweeps == 1 && !f.host.current.owner,
            "the continuous separation check can reject a projected velocity");
}

void planarAvoidance() {
    Fixture f;
    seekDirect(f);
    f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f));
    auto peer = externalAt(f, {6.5, 1, 0});
    peer.state.support.reset();
    const auto population = localPopulation(f, peer, NeighborKnowledge::positionOnly);
    AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    const auto spatial = f.build(.5, grant, &input);
    require(spatial.status == MovementStatus::refused && spatial.refusal == MovementRefusal::support
                && !f.execution && f.host.resolutions == 1 && f.host.sweeps == 1,
            "an elevated actor makes the spatial preference unrealizable on support");
    input.velocityPlane = AvoidanceVelocityPlane{{0, 1, 0}, 0, 0};
    const auto planar = f.build(.5, grant, &input);
    require(planar.status == MovementStatus::ready && planar.avoidedVelocity
                && planar.avoidedVelocity->y == 0 && f.host.sweeps == 2,
            "planar selection admits a velocity with the same neighbor and observation");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    const auto& state = f.host.current.state;
    require(state.support && state.position.y == 0 && state.position.x > 0 && state.velocity.y == 0
                && !f.host.current.owner,
            "the physically observed movement stays on support and makes progress");
    std::printf(
        "planar avoidance progress=%.6f applied=%.6f\n", state.position.x, state.velocity.x);
}

void planarEndpoint() {
    Fixture f(false);
    seekDirect(f);
    f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f));
    const auto population =
        localPopulation(f, externalAt(f, {6.5, 0, 0}), NeighborKnowledge::positionOnly);
    AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    input.velocityPlane = AvoidanceVelocityPlane{{}, 0, 0};
    require(f.build(.5, grant, &input).status == MovementStatus::invalidInput
                && f.host.resolutions == 0,
            "an invalid plane refuses before calling locomotion");
    input.velocityPlane = AvoidanceVelocityPlane{{0, 1, 0}, 0, 0};
    f.host.terminalVelocityBias = {0, Host::error / 2, 0};
    const auto result = f.build(.5, grant, &input);
    require(result.status == MovementStatus::refused && result.refusal == MovementRefusal::velocity
                && f.host.sweeps == 1 && !result.avoidedVelocity && !f.execution,
            "endpoint resolution tolerance cannot widen the declared plane");
}

void reachableAvoidance(bool ground) {
    Fixture f(ground);
    const Vec3 lateral = ground ? Vec3{0, 0, 1} : Vec3{0, 1, 0};
    seekDirect(f, lateral);
    f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f), 2);
    const Vec3 initial{3, 0, 0};
    f.host.current.state.velocity = initial;
    const auto population =
        localPopulation(f, externalAt(f, {11.55, 0, 0}), NeighborKnowledge::positionOnly, 32, 1);
    AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    if (ground)
        input.velocityPlane = AvoidanceVelocityPlane{{0, 1, 0}, 0, 0};
    const auto admitted = f.build(.5, grant, &input);
    require(admitted.status == MovementStatus::ready && admitted.preference.velocity
                && admitted.avoidedVelocity && f.host.sweeps == 1,
            "the reachable proposal passes the complete physical sweep");
    const auto selected = *admitted.avoidedVelocity;
    auto oldProjection = *admitted.preference.velocity;
    oldProjection.x = selected.x;
    require((oldProjection - initial).length() > 1.1
                && (selected - initial).length() <= 1 + Host::error && dot(selected, lateral) > .4
                && dot(selected, lateral) < dot(oldProjection, lateral),
            "the speed reachable during this phase still yields lateral progress");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    const auto& state = f.host.current.state;
    require(bool(state.support) == ground && !f.host.current.owner
                && (state.velocity - selected).length() < Host::error
                && dot(state.position, lateral) > 0,
            "the observed movement follows the reachable proposal");
    std::printf("avoidance velocity_change=%.6f former_change=%.6f lateral_progress=%.6f\n",
                (state.velocity - initial).length(),
                (oldProjection - initial).length(),
                dot(state.position, lateral));
}

void reachableEndpoint() {
    Fixture f(false);
    seekDirect(f);
    f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f), 0);
    const auto population =
        localPopulation(f, externalAt(f, {6.5, 0, 0}), NeighborKnowledge::positionOnly);
    const AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    f.host.terminalVelocityBias = {0, Host::error / 2, 0};
    const auto refused = f.build(.5, grant, &input);
    require(refused.status == MovementStatus::refused
                && refused.refusal == MovementRefusal::acceleration && !f.execution
                && f.host.resolutions == 1 && f.host.sweeps == 0,
            "the host cannot change a zero-acceleration endpoint within a generic tolerance");
}

constexpr SourceRevision boundaryPermit{40, 1};
constexpr Vec3 boundaryPeer{20, 0, 0};

SteeringExecutionBuild retainLocalPhase(Fixture& f, const AvoidancePhaseInput* input = nullptr) {
    f.host.authorizedBoundary = boundaryPermit;
    const auto prepared = f.build(.5, grant, input, boundaryPermit);
    require(prepared.status == MovementStatus::ready,
            "prepare a retained phase with a checked host fallback");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    const auto boundary = f.tick(ExecutionEvent::advanced);
    require(boundary.report.authority == ExecutionAuthority::owned && boundary.report.elapsed == .5
                && f.host.atBoundary && f.host.current.owner == grant && !f.execution->arrival()
                && !f.execution->engagement(),
            "the confirmed endpoint retains authority without claiming an active trajectory");
    const auto before = f.work.used();
    const auto waiting = f.execution->propose(f.host.current, .25);
    require(!waiting.command && waiting.update.event == ExecutionEvent::none
                && f.work.used() == before,
            "an idle boundary cannot silently replay or extend the phase");
    return prepared;
}

SteeringExecutionContinuation continueLocal(Fixture& f,
                                            const MovementObservation& observation,
                                            const AvoidancePhaseInput* input = nullptr,
                                            std::optional<SourceRevision> boundary = {}) {
    return f.builder.continueSteeringExecution(*f.execution,
                                               f.host,
                                               f.model,
                                               f.registry,
                                               f.programRequest ? SteeringRequest{*f.programRequest}
                                                                : SteeringRequest{f.composition},
                                               observation,
                                               .5,
                                               input,
                                               boundary);
}

SteeringFacingObservation desiredAttitude(const Fixture& f, double angle, double rate) {
    const auto axis = f.host.axis;
    return {rotated(forward, axis, angle),
            axis * rate,
            {f.host.steeringFrame(), f.host.current.time},
            rotated({0, 1, 0}, axis, angle)};
}
void selectAngular(Fixture& f, std::string_view strategy) {
    observeFacing(f);
    f.composition = {};
    f.composition.facing = SteeringFacingRequest{strategy, &f.face};
}
void advanceLocalPhase(Fixture& f) {
    auto boundary = *f.host.authorizedBoundary;
    ++boundary.revision;
    f.host.authorizedBoundary = boundary;
    const auto next = continueLocal(f, f.host.current, nullptr, boundary);
    require(next.preparation.status == MovementStatus::ready && next.proposal.command
                && next.proposal.command->execution() == grant,
            "a fresh phase retains the physical authority");
    f.settle(*next.proposal.command, ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::advanced);
}
void confirmAngularStop(Fixture& f) {
    const auto before = f.host.current;
    const auto angular = pose(before.state.hostState);
    require(before.owner == grant && angular.speed > 0,
            "brake from an owned boundary with nonzero angular speed");
    f.tick(ExecutionEvent::interrupted);
    const auto after = f.host.current;
    const auto stopped = pose(after.state.hostState);
    require(!after.owner && after.time == before.time + Host::stopDuration && stopped.speed == 0
                && stopped.angle == angular.angle + angular.speed * (Host::stopDuration / 2)
                && after.state.velocity == Vec3{},
            "the receipt confirms finite angular deceleration and a settled body");
}
void settleAngularStop(Fixture& f) {
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "request the verified boundary fallback");
    confirmAngularStop(f);
}
void alignAttitudeMotion() {
    for (const bool ground : {true, false}) {
        Fixture f(ground, !ground);
        f.configure(4096, 2, {0, 0, 1, 1}, 1);
        f.host.fallbackAngularAcceleration = 8;
        const double target = .5;
        auto desired = desiredAttitude(f, target, 0);
        selectAngular(f, steeringAlgorithms::alignOrientation);
        f.composition.facing->attitudeTarget = &desired;
        retainLocalPhase(f);
        require(pose(f.host.current.state.hostState).angle == .125f
                    && f.host.current.state.position == Vec3{},
                "the fixed attitude rotates the body in place");
        desired = desiredAttitude(f, target, 0);
        selectAngular(f, steeringAlgorithms::alignOrientation);
        f.composition.facing->attitudeTarget = &desired;
        advanceLocalPhase(f);
        require(pose(f.host.current.state.hostState).angle == .34375f
                    && f.host.current.state.position == Vec3{},
                "a fresh attitude reduces the remaining error without translation");
        settleAngularStop(f);
        const auto final = f.host.current.state;
        require(pose(final.hostState).angle == .4375f && final.position == Vec3{}
                    && bool(final.support) == ground,
                "alignment and braking respect the supported axes");
        std::printf(
            "align %s angle=%.6f\n", ground ? "yaw" : "roll", double(pose(final.hostState).angle));
    }
}
void matchAttitudeMotion() {
    for (const bool ground : {true, false}) {
        Fixture f(ground, !ground);
        f.configure(4096, 2, {0, 0, 1, 1}, 1);
        f.host.fallbackAngularAcceleration = 8;
        f.host.current.state.hostState = token(0, .25);
        auto desired = desiredAttitude(f, .25, .25);
        selectAngular(f, steeringAlgorithms::matchAttitude);
        f.composition.facing->attitudeTarget = &desired;
        retainLocalPhase(f);
        require(pose(f.host.current.state.hostState).angle == .1875f,
                "first observed step includes the target's own rotation");
        desired = desiredAttitude(f, .375, .25);
        selectAngular(f, steeringAlgorithms::matchAttitude);
        f.composition.facing->attitudeTarget = &desired;
        advanceLocalPhase(f);
        require(pose(f.host.current.state.hostState).angle == .421875f,
                "follow the freshly observed rotating attitude");
        selectAngular(f, steeringAlgorithms::matchAngularVelocity);
        const SteeringAngularVelocityTarget rate{f.host.axis * .25, f.face.epoch};
        f.composition.facing->angularVelocityTarget = &rate;
        f.composition.drive = SteeringDriveRequest{
            steeringAlgorithms::moveVelocity, SteeringVelocityTarget{{0, 0, .5}}, f.face.epoch};
        advanceLocalPhase(f);
        const auto observed = pose(f.host.current.state.hostState);
        require(observed.angle == .59375f && observed.speed == .25f
                    && f.host.current.state.position.z == .125,
                "rate without a desired pose composes with independent translation");
        settleAngularStop(f);
        const auto final = f.host.current.state;
        require(pose(final.hostState).angle == .65625f && final.position.z == .25
                    && bool(final.support) == ground,
                "the same owner settles both axes under the observed constraints");
        std::printf("match %s angle=%.6f translation=%.6f\n",
                    ground ? "yaw" : "roll",
                    double(pose(final.hostState).angle),
                    final.position.z);
    }
}
void attitudeRefusals() {
    Fixture ground;
    selectAngular(ground, steeringAlgorithms::matchAngularVelocity);
    const SteeringAngularVelocityTarget roll{{0, 0, 1}, ground.face.epoch};
    ground.composition.facing->angularVelocityTarget = &roll;
    const auto before = ground.host.current;
    const auto unsupported = ground.build();
    require(unsupported.status == MovementStatus::unsupported
                && unsupported.refusal == MovementRefusal::capability && !ground.execution
                && ground.host.current.version == before.version && !ground.host.current.owner,
            "an unsupported rate axis is refused without publication");
    Fixture volume(false, true);
    volume.configure(4096, 4, {0, 0, 1, 1});
    selectAngular(volume, steeringAlgorithms::alignOrientation);
    const SteeringFacingObservation halfTurn{forward, {}, volume.face.epoch, Vec3{0, -1, 0}};
    volume.composition.facing->attitudeTarget = &halfTurn;
    volume.host.wall = .99;
    const auto collision = volume.build(1);
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && !volume.execution
                && volume.host.sweeps == 1 && !volume.host.current.owner,
            "clear endpoints do not admit a colliding intermediate orientation");
}

void lookAt(Fixture& f, SteeringTarget target) {
    observeFacing(f);
    f.composition = {};
    f.composition.target = target;
    f.composition.facing = SteeringFacingRequest{
        steeringAlgorithms::faceTarget,
        &f.face,
        f.host.current.state.support ? std::optional{f.host.axis} : std::nullopt};
}

void facingRadialMotion() {
    for (const bool ground : {true, false}) {
        for (const bool retreat : {false, true}) {
            Fixture f(ground);
            f.configure(4096, 1, {4, 6, 8, 1}, 1, {}, 16, FleeSettings{9});
            const auto initialAngle = ground ? 0. : .5;
            f.host.current.state.hostState = token(initialAngle, 0);
            const auto heading = rotated(forward, f.host.axis, initialAngle);
            const auto target = heading * 6;
            const SteeringTargetMotion sample{{},
                                              f.host.steeringFrame(),
                                              {8, 1},
                                              f.host.current.time,
                                              f.host.current.time,
                                              SteeringTargetTimeModel::instantaneous};
            lookAt(f, {target, &sample});
            f.composition.linear = retreat ? steeringAlgorithms::flee : steeringAlgorithms::arrive;
            require(f.build().status == MovementStatus::ready && f.host.sweeps == 1,
                    "radial translation and gaze share one admitted phase");
            f.tick(ExecutionEvent::began);
            f.tick(ExecutionEvent::advanced);
            f.tick(ExecutionEvent::completed);
            const auto& final = f.host.current;
            const auto gap = (target - final.state.position).length();
            require(std::abs(gap - (retreat ? 8. : 4.)) < Host::error
                        && std::abs(pose(final.state.hostState).angle - initialAngle) < Host::error
                        && bool(final.state.support) == ground && !final.owner
                        && (ground
                            || (retreat ? final.state.position.y < 0 : final.state.position.y > 0)),
                    "the physical body changes range in the requested direction while facing");
            std::printf("%s facing %s gap=%.6f\n",
                        ground ? "ground" : "volume",
                        retreat ? "retreat" : "approach",
                        gap);
        }
    }
}

void facingIndependentMotion() {
    for (const bool ground : {true, false}) {
        Fixture f(ground);
        f.configure(4096, 1, {4, 6, 8, 1}, 1);
        f.host.fallbackAngularAcceleration = 8;
        const auto side = cross(f.host.axis, forward);
        SteeringTargetObservation target{
            side * 12 + forward * 2,
            SteeringTargetMotion{{},
                                 f.host.steeringFrame(),
                                 {8, 1},
                                 f.host.current.time,
                                 f.host.current.time,
                                 SteeringTargetTimeModel::instantaneous}};
        lookAt(f, target.view());
        f.composition.drive = SteeringDriveRequest{
            steeringAlgorithms::moveDirection, SteeringDirectionTarget{side * -1, 2}, f.face.epoch};
        retainLocalPhase(f);
        const auto first = f.host.current;
        require(first.state.position == side * -.5 && pose(first.state.hostState).angle == .25f,
                "the body moves sideways while turning its gaze toward the target");

        target.position = target.position + side;
        ++target.motion->observation.revision;
        target.motion->sampledAt = target.motion->validUntil = first.time;
        lookAt(f, target.view());
        const auto back = f.face.forward * -1;
        f.composition.drive = SteeringDriveRequest{
            steeringAlgorithms::moveDirection, SteeringDirectionTarget{back, 2}, f.face.epoch};
        advanceLocalPhase(f);
        const auto second = f.host.current;
        const auto angle = pose(second.state.hostState).angle;
        require(angle == .75f && (second.state.velocity - back * 2).length() < Host::error
                    && dot(second.state.position - first.state.position, back) > 0
                    && dot(target.position - second.state.position,
                           rotated(forward, f.host.axis, angle))
                           > 0,
                "the body backs along the fresh heading and keeps the target ahead");

        lookAt(f, target.view());
        f.composition.drive = SteeringDriveRequest{steeringAlgorithms::moveDirection,
                                                   SteeringDirectionTarget{f.face.forward * -1, 2},
                                                   f.face.epoch};
        const auto resolutions = f.host.resolutions;
        const auto stale = continueLocal(f, second);
        require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                    && f.host.resolutions == resolutions && f.host.current.owner == grant
                    && f.host.current.version == second.version
                    && stale.proposal.update.report.phase == ExecutionPhase::needsInterruption,
                "an expired gaze sample blocks the next phase and preserves the owner");
        confirmAngularStop(f);
        require((f.host.current.state.position - second.state.position - back * .5).length()
                    < Host::error,
                "the same authority settles reverse translation as well as rotation");
        std::printf("%s backpedal angle=%.6f rear_speed=%.6f\n",
                    ground ? "ground" : "volume",
                    double(angle),
                    dot(second.state.velocity, back));
    }
}

void facingMotionRefusals() {
    Fixture forwardOnly;
    forwardOnly.host.reverseForbidden = true;
    lookAt(forwardOnly, {{0, 0, 4}});
    forwardOnly.composition.drive =
        SteeringDriveRequest{steeringAlgorithms::moveDirection,
                             SteeringDirectionTarget{forwardOnly.face.forward * -1, 2},
                             forwardOnly.face.epoch};
    const auto reverse = forwardOnly.build();
    require(reverse.status == MovementStatus::unsupported
                && reverse.refusal == MovementRefusal::capability && !forwardOnly.execution
                && !forwardOnly.host.current.owner && forwardOnly.host.resolutions == 1
                && forwardOnly.host.sweeps == 0,
            "look and reverse preferences do not grant rear locomotion to a forward-only host");

    Fixture blocked;
    blocked.host.wall = .25;
    lookAt(blocked, {{0, 0, 4}});
    blocked.composition.drive = SteeringDriveRequest{steeringAlgorithms::moveDirection,
                                                     SteeringDirectionTarget{{1, 0, 0}, 2},
                                                     blocked.face.epoch};
    const auto collision = blocked.build();
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && !blocked.execution
                && !blocked.host.current.owner && blocked.host.sweeps == 1,
            "a separate gaze target never exempts lateral movement from the sweep");
}

void driveContinuation(bool ground) {
    Fixture f(ground);
    seekDirect(f);
    f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f));
    f.host.boundaryActor = boundaryPeer;
    const auto firstPopulation =
        localPopulation(f, externalAt(f, boundaryPeer), NeighborKnowledge::positionOnly, 32);
    const AvoidancePhaseInput first{firstPopulation, 0, {}, nullptr, true};
    retainLocalPhase(f, &first);
    const auto confirmed = f.host.current;
    const auto firstSequence = f.host.lastReceipt->sequence;
    const auto before = f.work.used();
    const Vec3 lateral = ground ? Vec3{0, 0, 1} : Vec3{0, 1, 0};
    seekDirect(f, lateral);
    const auto population =
        localPopulation(f, externalAt(f, boundaryPeer), NeighborKnowledge::positionOnly, 32);
    const AvoidancePhaseInput second{population, 0, {}, nullptr, true};
    const auto next = continueLocal(f, confirmed, &second);
    require(next.preparation.status == MovementStatus::ready && next.proposal.command
                && next.proposal.command->kind() == MovementCommandKind::transition
                && next.proposal.command->execution() == grant
                && next.proposal.command->sequence() == firstSequence + 1
                && next.proposal.command->before().state == confirmed.state
                && next.proposal.command->candidate().request().initial == confirmed.state
                && f.work.used() > before && f.host.current.version == confirmed.version,
            "fresh target and population prepare without effects under the original grant");
    f.settle(*next.proposal.command, ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    const auto done = f.tick(ExecutionEvent::completed);
    const auto& final = f.host.current;
    require(!final.owner && final.time == confirmed.time + .5 && done.report.elapsed == 1
                && done.report.movementIndex == 1 && bool(final.state.support) == ground
                && dot(final.state.position - confirmed.state.position, lateral) > 0
                && f.execution->arrival(),
            "the second phase changes direction and settles under the same grant");
    std::printf("local continuation phases=2 elapsed=%.3f lateral=%.6f\n",
                done.report.elapsed,
                dot(final.state.position - confirmed.state.position, lateral));
}

void checkBoundaryStop(Fixture& f) {
    const auto start = f.host.current;
    require(start.owner == grant && start.state.velocity.length() > 0 && !f.execution->arrival(),
            "a failed continuation leaves the moving body under the original owner");
    f.tick(ExecutionEvent::interrupted);
    const auto& final = f.host.current;
    require(!final.owner && final.state.velocity == Vec3{}
                && final.time == start.time + Host::stopDuration
                && (final.state.position - start.state.position).length() > 0,
            "stopping is a physical fallback confirmed by the interruption receipt");
}

void selectOrbit(Fixture& f, Vec3 normal, SteeringTarget center = {}) {
    f.composition = {};
    f.composition.linear = steeringAlgorithms::orbit;
    f.composition.linearPlaneNormal = normal;
    f.composition.target = center;
    f.configure(4096, 2, {0, 4, 8, 2});
}

void orbitMotion(bool ground) {
    Fixture f(ground);
    const auto normal = ground ? Vec3{0, 1, 0} : Vec3{0, .6, .8};
    const Vec3 initialRadius{1, 0, 0};
    const auto tangent = cross(normal, initialRadius * -1);
    const auto drift = ground ? Vec3{} : initialRadius * .25 + normal * .5;
    const auto initialTime = f.host.current.time;
    f.host.current.state.position = initialRadius * 5 + (ground ? Vec3{} : normal);
    SteeringTargetObservation center;
    if (!ground)
        center.motion = SteeringTargetMotion{drift,
                                             f.host.steeringFrame(),
                                             {8, 1},
                                             initialTime,
                                             initialTime,
                                             SteeringTargetTimeModel::instantaneous};
    selectOrbit(f, normal, center.view());

    double previousRadius = 5;
    double previousAngle = 0;
    double planeError = 0;
    double maximumSettlingError = 0;
    for (int phase = 0; phase < 8; ++phase) {
        if (phase == 0) {
            retainLocalPhase(f);
        } else {
            if (center.motion) {
                const auto time = f.host.current.time;
                center.position = drift * (time - initialTime);
                center.motion->sampledAt = center.motion->validUntil = time;
                ++center.motion->observation.revision;
                f.composition.target = center.view();
            }
            advanceLocalPhase(f);
        }
        const auto& observed = f.host.current;
        const auto offset = observed.state.position - drift * (observed.time - initialTime);
        const auto inPlane = cross(cross(normal, offset), normal);
        const auto radius = inPlane.length();
        const auto angle = std::atan2(dot(inPlane, tangent), dot(inPlane, initialRadius));
        planeError = std::abs(dot(offset, normal));
        if (phase >= 2)
            maximumSettlingError = std::max(maximumSettlingError, planeError);
        require(radius >= 4 && radius < previousRadius && angle > previousAngle
                    && observed.owner == grant && bool(observed.state.support) == ground,
                "each observed orbit phase reduces radial error while advancing in the plane");
        previousRadius = radius;
        previousAngle = angle;
    }
    require(previousRadius - 4 < .30 && previousAngle > .85
                && (ground ? maximumSettlingError == 0
                           : maximumSettlingError < .05 && planeError < .01),
            "the measured radius and plane errors stay within the fixture's limits");
    if (ground) {
        require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
                "end the fixed orbit using the admitted fallback");
    } else {
        const auto resolutions = f.host.resolutions;
        const auto stale = continueLocal(f, f.host.current);
        require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                    && f.host.resolutions == resolutions,
                "a moving orbit center must be sampled again before continuation");
    }
    checkBoundaryStop(f);
    std::printf("%s orbit radius=%.6f angle=%.6f plane_error=%.6f settled_peak=%.6f\n",
                ground ? "ground" : "volume",
                previousRadius,
                previousAngle,
                planeError,
                maximumSettlingError);
}

void orbitRefusals() {
    Fixture unsupported;
    unsupported.host.current.state.position = {5, 0, 0};
    selectOrbit(unsupported, {0, 3, 4});
    const auto noSupport = unsupported.build();
    require(noSupport.status == MovementStatus::refused
                && noSupport.refusal == MovementRefusal::support && unsupported.host.sweeps == 1
                && !unsupported.execution && !unsupported.host.current.owner,
            "an incompatible orbit plane cannot move a body off support");

    Fixture blocked;
    blocked.host.current.state.position = {0, 0, -5};
    blocked.host.wall = .125;
    selectOrbit(blocked, {0, 1, 0});
    const auto collision = blocked.build();
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && blocked.host.sweeps == 1
                && !blocked.execution && !blocked.host.current.owner,
            "a valid orbit preference does not admit a blocked physical phase");
}

void spiralMotion(bool ground) {
    Fixture f(ground);
    const auto normal = ground ? Vec3{0, 1, 0} : Vec3{0, .6, .8};
    const Vec3 initialAxis{1, 0, 0};
    const auto tangent = cross(normal, initialAxis * -1);
    const auto initialRadius = ground ? 5. : 4.;
    const auto finalRadius = ground ? 4. : 5.;
    const auto begin = f.host.current.time;
    const auto end = begin + 2.25;
    f.host.current.state.position = initialAxis * initialRadius;
    selectOrbit(f, normal);
    f.composition.radiusProgram =
        SteeringRadiusProgram{{f.host.steeringFrame(), begin}, end, initialRadius, finalRadius};

    auto previousRadius = initialRadius;
    double angle = 0;
    double angleAtLimit = 0;
    double radiusAtLimit = 0;
    double maximumError = 0;
    for (int phase = 0; phase < 10; ++phase) {
        if (phase == 0)
            retainLocalPhase(f);
        else
            advanceLocalPhase(f);
        const auto& observed = f.host.current;
        const auto& position = observed.state.position;
        const auto radius = position.length();
        const auto nextAngle = std::atan2(dot(position, tangent), dot(position, initialAxis));
        const auto progress = std::min((observed.time - begin) / (end - begin), 1.);
        const auto target = std::lerp(initialRadius, finalRadius, progress);
        maximumError = std::max(maximumError, std::abs(radius - target));
        require(nextAngle > angle && std::abs(dot(position, normal)) < Host::error
                    && bool(observed.state.support) == ground && observed.owner == grant,
                "the observed body keeps advancing in its orbital plane under one owner");
        if (phase < 5)
            require(ground ? radius < previousRadius : radius > previousRadius,
                    "the observed radius progresses in the selected direction through the limit");
        if (phase == 4) {
            require(observed.time == begin + 2.5 && observed.time > end,
                    "a phase crosses the radius bound without a new publication boundary");
            radiusAtLimit = radius;
            angleAtLimit = nextAngle;
        }
        previousRadius = radius;
        angle = nextAngle;
    }
    require(maximumError < .25 && std::abs(previousRadius - finalRadius) < .25
                && angle - angleAtLimit > .45,
            "the body continues circling within the measured radius band after the limit");
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "the same authority can brake after the radius program ends");
    checkBoundaryStop(f);
    std::printf("%s spiral radius_at_limit=%.6f final_radius=%.6f angle=%.6f max_error=%.6f\n",
                ground ? "ground" : "volume",
                radiusAtLimit,
                previousRadius,
                angle,
                maximumError);
}

void spiralRefusals() {
    Fixture blocked;
    blocked.host.current.state.position = {0, 0, -4};
    blocked.host.wall = .125;
    selectOrbit(blocked, {0, 1, 0});
    const SteeringEpoch blockedEpoch{blocked.host.steeringFrame(), blocked.host.current.time};
    blocked.composition.radiusProgram =
        SteeringRadiusProgram{blockedEpoch, blockedEpoch.time + 2, 4, 5};
    const auto collision = blocked.build();
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && blocked.host.sweeps == 1
                && !blocked.execution && !blocked.host.current.owner,
            "an active radius program cannot publish a blocked trajectory");

    Fixture lost(false);
    lost.host.current.state.position = {5, 0, 0};
    const auto initialTime = lost.host.current.time;
    const SteeringTargetMotion center{{},
                                      lost.host.steeringFrame(),
                                      {8, 1},
                                      initialTime,
                                      initialTime,
                                      SteeringTargetTimeModel::instantaneous};
    selectOrbit(lost, {0, 1, 0}, {{}, &center});
    lost.composition.radiusProgram =
        SteeringRadiusProgram{{center.frame, initialTime}, initialTime + 2, 5, 4};
    retainLocalPhase(lost);
    const auto resolutions = lost.host.resolutions;
    const auto expired = continueLocal(lost, lost.host.current);
    require(expired.preparation.status == MovementStatus::stale && !expired.proposal.command
                && lost.host.resolutions == resolutions,
            "a running radius program cannot replace a fresh center observation");
    checkBoundaryStop(lost);
}

void selectEllipse(Fixture& f, Vec3 normal, Vec3 firstAxis, SteeringTarget center = {}) {
    selectOrbit(f, normal, center);
    f.composition.linear = steeringAlgorithms::ellipticOrbit;
    f.composition.ellipse = SteeringEllipse{firstAxis, 4, 2.5};
}

void ellipseMotion(bool ground) {
    Fixture f(ground);
    const auto normal = ground ? Vec3{0, 1, 0} : Vec3{0, .6, .8};
    const Vec3 firstAxis{1, 0, 0};
    const auto tangent = cross(normal, firstAxis * -1);
    f.host.current.state.position = firstAxis * 4.5;
    selectEllipse(f, normal, firstAxis);
    double angle = 0;
    double previousAngle = 0;
    double maximumError = 0;
    double maximumHeight = 0;
    for (int phase = 0; phase < 48; ++phase) {
        if (phase == 0)
            retainLocalPhase(f);
        else
            advanceLocalPhase(f);
        const auto& observed = f.host.current;
        const auto position = observed.state.position;
        const auto x = dot(position, firstAxis) / f.composition.ellipse->firstRadius;
        const auto y = dot(position, tangent) / f.composition.ellipse->secondRadius;
        const auto nextAngle = std::atan2(y, x);
        const auto step = std::remainder(nextAngle - previousAngle, 2 * std::numbers::pi);
        require(step > 0 && observed.owner == grant && bool(observed.state.support) == ground,
                "each confirmed phase advances around the ellipse under the original owner");
        angle += step;
        previousAngle = nextAngle;
        maximumError = std::max(maximumError, std::abs(std::hypot(x, y) - 1));
        maximumHeight = std::max(maximumHeight, std::abs(dot(position, normal)));
    }
    require(angle > 2 * std::numbers::pi && maximumError < .13 && maximumHeight < Host::error,
            "a complete revolution stays within the measured orbital band");
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "request the checked fallback after a complete revolution");
    checkBoundaryStop(f);
    std::printf("%s ellipse angle=%.6f normalized_error=%.6f plane_error=%.3g\n",
                ground ? "ground" : "volume",
                angle,
                maximumError,
                maximumHeight);
}

void ellipseRefusals() {
    Fixture blocked;
    blocked.host.current.state.position = {0, 0, -2.5};
    blocked.host.wall = .125;
    selectEllipse(blocked, {0, 1, 0}, {1, 0, 0});
    const auto collision = blocked.build();
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && blocked.host.sweeps == 1
                && !blocked.execution && !blocked.host.current.owner,
            "the whole-body check refuses a blocked ellipse before publication");

    Fixture expired(false);
    expired.host.current.state.position = {4, 0, 0};
    const auto now = expired.host.current.time;
    const SteeringTargetMotion center{
        {}, expired.host.steeringFrame(), {8, 1}, now, now, SteeringTargetTimeModel::instantaneous};
    selectEllipse(expired, {0, 1, 0}, {1, 0, 0}, {{}, &center});
    retainLocalPhase(expired);
    const auto resolutions = expired.host.resolutions;
    const auto stale = continueLocal(expired, expired.host.current);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                && expired.host.resolutions == resolutions,
            "the next elliptic phase requires a current center observation");
    checkBoundaryStop(expired);
}

void movingOrbitMotion(bool ground) {
    Fixture f(ground);
    const Vec3 firstAxis{1, 0, 0};
    const auto initialUp = ground ? Vec3{0, 1, 0} : Vec3{0, .6, .8};
    const auto rotationAxis = ground ? initialUp : firstAxis;
    const auto linearVelocity = ground ? Vec3{.25, 0, .125} : Vec3{.125, .0625, .125};
    const Vec3 initialOrigin{2, ground ? 0. : 3., 1};
    const auto start = f.host.current.time;
    constexpr double rate = .125;
    const auto frameAt = [&](double time, std::uint64_t revision) {
        const auto age = time - start;
        return SteeringFrameObservation{initialOrigin + linearVelocity * age,
                                        rotated(firstAxis, rotationAxis, rate * age),
                                        rotated(initialUp, rotationAxis, rate * age),
                                        linearVelocity,
                                        rotationAxis * rate,
                                        {f.host.steeringFrame(), time},
                                        {8, revision}};
    };
    f.host.current.state.position = initialOrigin + firstAxis * 4;
    if (ground)
        selectOrbit(f, {0, 0, 1});
    else
        selectEllipse(f, {0, 0, 1}, {1, 0, 0});
    auto frame = frameAt(start, 1);
    f.composition.orbitFrame = &frame;

    double angle = 0;
    double maximumError = 0;
    double maximumHeight = 0;
    for (std::uint64_t phase = 0; phase < 12; ++phase) {
        if (phase == 0)
            retainLocalPhase(f);
        else
            advanceLocalPhase(f);
        const auto& observed = f.host.current;
        frame = frameAt(observed.time, phase + 2);
        const auto offset = observed.state.position - frame.origin;
        const auto tangent = cross(frame.forward, frame.upHint);
        const auto x = dot(offset, frame.forward) / 4;
        const auto y = dot(offset, tangent) / (ground ? 4 : 2.5);
        const auto nextAngle = std::atan2(y, x);
        require(nextAngle > angle && observed.owner == grant
                    && bool(observed.state.support) == ground,
                "each observed phase advances in the same direction in the moving frame");
        angle = nextAngle;
        maximumError = std::max(maximumError, std::abs(std::hypot(x, y) - 1));
        maximumHeight = std::max(maximumHeight, std::abs(dot(offset, frame.upHint)));
    }
    require(angle > 1.4 && maximumError < (ground ? .02 : .10)
                && maximumHeight < (ground ? Host::error : .12),
            "the body follows the translated and rotated reference within the fixture's bounds");
    if (ground) {
        const auto offset = f.host.current.state.position - frame.origin;
        const auto worldAngle = std::atan2(offset.z, offset.x);
        require(worldAngle > 0 && std::abs((angle - worldAngle) - .75) < Host::error,
                "relative progression includes the counter-rotation of the frame");
    }
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "the same owner can brake after the moving orbit");
    checkBoundaryStop(f);
    std::printf("%s moving orbit relative_angle=%.6f normalized_error=%.6f plane_error=%.6f\n",
                ground ? "ground" : "volume",
                angle,
                maximumError,
                maximumHeight);
}

void movingOrbitRefusals() {
    Fixture incompatible;
    incompatible.host.current.state.position = {4, 0, 0};
    SteeringFrameObservation frame{
        {},
        {1, 0, 0},
        {0, 1, 0},
        {},
        {0, 0, .25},
        {incompatible.host.steeringFrame(), incompatible.host.current.time},
        {8, 1}};
    selectOrbit(incompatible, {0, 0, 1});
    incompatible.composition.orbitFrame = &frame;
    const auto support = incompatible.build();
    require(support.status == MovementStatus::refused && support.refusal == MovementRefusal::support
                && incompatible.host.sweeps == 1 && !incompatible.execution
                && !incompatible.host.current.owner,
            "transport that leaves support is refused before publishing motion");

    Fixture expired(false);
    expired.host.current.state.position = {4, 0, 0};
    frame.angularVelocity = {0, .125, 0};
    frame.epoch = {expired.host.steeringFrame(), expired.host.current.time};
    selectEllipse(expired, {0, 0, 1}, {1, 0, 0});
    expired.composition.orbitFrame = &frame;
    retainLocalPhase(expired);
    const auto resolutions = expired.host.resolutions;
    const auto stale = continueLocal(expired, expired.host.current);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                && expired.host.resolutions == resolutions,
            "an old frame cannot authorize another phase");
    checkBoundaryStop(expired);
}

void selectInterception(Fixture& f, SteeringTarget target) {
    f.composition = {};
    f.composition.linear = steeringAlgorithms::intercept;
    f.composition.target = target;
    f.configure(4096, 2, {4, 6, 8, 1}, .75, {}, 16, {}, SteeringPredictionSettings{2});
}

void interceptionMotion(bool ground) {
    Fixture f(ground);
    const auto direction = ground ? Vec3{1, 0, 0} : Vec3{.6, .8, 0};
    const auto start = f.host.current.time;
    const SteeringTargetMotion motion{{0, 0, 1}, f.host.steeringFrame(), {8, 1}, start, start + .5};
    const auto target = direction * 4 - motion.velocity * .5;
    f.host.current.state.velocity = direction * 8;
    selectInterception(f, {target, &motion});
    const auto predicted = predictSteeringInterception(
        {}, f.composition.target, SteeringEpoch{motion.frame, start}, 8, 2, f.work);
    require(predicted.interception && std::abs(predicted.interception->duration - .5) < Host::error,
            "predict the crossing within the declared speed envelope");
    const auto prepared = f.build();
    require(prepared.status == MovementStatus::ready && f.host.sweeps == 1 && f.execution,
            "the predicted direction still needs whole-body admission");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    const auto& end = f.host.current;
    const auto error =
        (end.state.position - (target + motion.velocity * (end.time - start))).length();
    require(error < Host::error && end.time == start + .5 && !end.owner
                && bool(end.state.support) == ground,
            "the observed body and the moving target reach the predicted point together");
    std::printf("%s interception duration=%.6f separation=%.3g\n",
                ground ? "ground" : "volume",
                end.time - start,
                error);
}

void interceptionRefusals() {
    Fixture unreachable;
    const auto start = unreachable.host.current.time;
    const SteeringTargetMotion receding{
        {8, 0, 0}, unreachable.host.steeringFrame(), {8, 1}, start, start};
    selectInterception(unreachable, {{4, 0, 0}, &receding});
    const auto noSolution = unreachable.build();
    require(noSolution.status == MovementStatus::unsupported
                && noSolution.preference.status == SteeringStatus::noInterception
                && unreachable.host.resolutions == 0 && !unreachable.execution,
            "an unreachable target yields no motion candidate");

    Fixture blocked;
    blocked.host.wall = .125;
    selectInterception(blocked, {{4, 0, 0}});
    const auto collision = blocked.build();
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && blocked.host.sweeps == 1
                && !blocked.execution && !blocked.host.current.owner,
            "a kinematic meeting point does not bypass obstacle checks");

    Fixture expired(false);
    const auto now = expired.host.current.time;
    const SteeringTargetMotion moving{{0, 0, 1}, expired.host.steeringFrame(), {8, 1}, now, now};
    expired.host.current.state.velocity = {8, 0, 0};
    selectInterception(expired, {{6, 0, -.75}, &moving});
    retainLocalPhase(expired);
    const auto resolutions = expired.host.resolutions;
    const auto stale = continueLocal(expired, expired.host.current);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                && expired.host.resolutions == resolutions,
            "an expired observation cannot authorize another approach");
    checkBoundaryStop(expired);
}

void selectLead(Fixture& f, SteeringTarget target, SteeringLeadPrediction lead) {
    f.composition = {};
    f.composition.linear = steeringAlgorithms::leadTarget;
    f.composition.target = target;
    f.composition.lead = lead;
    f.configure(4096, 2, {4, 6, 8, 1}, .75, {}, 16, {}, SteeringPredictionSettings{2, 8});
}

void leadMotion(bool ground) {
    Fixture f(ground);
    const auto direction = ground ? Vec3{1, 0, 0} : Vec3{.6, .8, 0};
    const auto start = f.host.current.time;
    const SteeringTargetMotion motion{{0, 0, 1}, f.host.steeringFrame(), {8, 1}, start, start + .5};
    const SteeringLeadPrediction lead{{0, 0, 4}, .5, start + .5};
    const auto target = direction * 4 - motion.velocity * .5 - lead.acceleration * .125;
    f.host.current.state.velocity = direction * 8;
    selectLead(f, {target, &motion}, lead);
    const auto prepared = f.build();
    require(prepared.status == MovementStatus::ready && f.host.sweeps == 1 && f.execution,
            "the accelerated target still needs whole-body admission");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    const auto& end = f.host.current;
    const auto elapsed = end.time - start;
    const auto movingPoint =
        target + motion.velocity * elapsed + lead.acceleration * (elapsed * elapsed / 2);
    const auto error = (end.state.position - movingPoint).length();
    const auto linearError = (end.state.position - (target + motion.velocity * elapsed)).length();
    require(error < Host::error && std::abs(linearError - .5) < Host::error && elapsed == .5
                && !end.owner && bool(end.state.support) == ground,
            "the observed body reaches the accelerated point rather than the linear forecast");
    std::printf("%s lead duration=%.6f separation=%.3g linear_error=%.6f\n",
                ground ? "ground" : "volume",
                elapsed,
                error,
                linearError);
}

void leadRefusals() {
    Fixture blocked;
    blocked.host.wall = .125;
    const auto start = blocked.host.current.time;
    const SteeringTargetMotion stationary{
        {}, blocked.host.steeringFrame(), {8, 1}, start, start + 1};
    selectLead(blocked, {{4, 0, 0}, &stationary}, {{0, 0, 4}, .5, start + 1});
    const auto collision = blocked.build();
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && blocked.host.sweeps == 1
                && !blocked.execution && !blocked.host.current.owner,
            "a blocked prediction is refused before publication");

    Fixture expired(false);
    const auto now = expired.host.current.time;
    const SteeringTargetMotion moving{
        {0, 0, 1}, expired.host.steeringFrame(), {8, 1}, now, now + 1};
    expired.host.current.state.velocity = {8, 0, 0};
    selectLead(expired, {{6, 0, -.375}, &moving}, {{0, 0, 4}, .25, now + .25});
    retainLocalPhase(expired);
    const auto resolutions = expired.host.resolutions;
    const auto stale = continueLocal(expired, expired.host.current);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                && expired.host.resolutions == resolutions,
            "an expired acceleration model is refused even with an available target observation");
    checkBoundaryStop(expired);
}

void configureRendezvous(Fixture& f) {
    f.composition = {};
    f.composition.linear = steeringAlgorithms::rendezvous;
    f.configure(4096, 2, {4, 6, 8, 1}, .75, {}, 16, {}, SteeringPredictionSettings{2, 8}, 1);
}

void rendezvousMotion(bool ground) {
    Fixture f(ground);
    configureRendezvous(f);
    const auto axis = ground ? Vec3{1, 0, 0} : Vec3{.6, .8, 0};
    const auto start = f.host.current.time;
    const auto velocity = axis * 2;
    const auto origin = f.host.current.state.position + axis * 3;
    const auto acceleration = ground ? Vec3{} : axis;
    const auto initialVelocity = velocity - acceleration * .5;
    SteeringTargetMotion motion{initialVelocity, f.host.steeringFrame(), {8, 1}, start, start + .5};
    f.composition.target = {origin, &motion};
    f.composition.lead = SteeringLeadPrediction{acceleration, .25, start + .5};
    auto target = origin + initialVelocity * .5 + acceleration * .125;
    retainLocalPhase(f);
    const auto initialGap = (target - f.host.current.state.position).length();
    const auto initialRateGap = (velocity - f.host.current.state.velocity).length();
    require(initialGap < 3 && f.host.sweeps > 0, "the first admitted phase closes the gap");

    constexpr unsigned continuationPhases = 12;
    double maximumCoMotionError = 0;
    for (unsigned phase = 0; phase < continuationPhases; ++phase) {
        const auto before = f.host.current;
        const auto now = before.time;
        motion = {velocity, f.host.steeringFrame(), {8, phase + 2}, now, now + .5};
        f.composition.target.position = target;
        f.composition.lead = SteeringLeadPrediction{{}, .25, now + .5};
        advanceLocalPhase(f);
        target = target + velocity * .5;
        const auto& after = f.host.current;
        require(after.owner == grant && after.time == now + .5
                    && bool(after.state.support) == ground,
                "each new observation preserves one owner and the domain constraints");
        if (phase >= continuationPhases - 3) {
            const auto drift = after.state.position - before.state.position - velocity * .5;
            maximumCoMotionError = std::max(maximumCoMotionError, drift.length());
        }
    }
    const auto positionGap = (target - f.host.current.state.position).length();
    const auto velocityGap = (velocity - f.host.current.state.velocity).length();
    require(positionGap < initialGap / 100 && velocityGap < initialRateGap / 100
                && positionGap < .005 && velocityGap < .005 && maximumCoMotionError < .01,
            "position and velocity converge, then the observed body moves with the reference");
    std::printf("%s rendezvous position_gap=%.6f velocity_gap=%.6f co_motion_error=%.6f\n",
                ground ? "ground" : "volume",
                positionGap,
                velocityGap,
                maximumCoMotionError);
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "the same owner can brake after co-motion");
    checkBoundaryStop(f);
}

void rendezvousRefusals() {
    Fixture blocked;
    configureRendezvous(blocked);
    blocked.host.wall = .125;
    const auto start = blocked.host.current.time;
    const SteeringTargetMotion target{
        {2, 0, 0}, blocked.host.steeringFrame(), {8, 1}, start, start + 1};
    blocked.composition.target = {{3, 0, 0}, &target};
    const auto collision = blocked.build();
    require(collision.status == MovementStatus::refused
                && collision.refusal == MovementRefusal::collision && blocked.host.sweeps == 1
                && !blocked.execution && !blocked.host.current.owner,
            "a rendezvous cannot authorize passage through an obstacle");

    Fixture expired(false);
    configureRendezvous(expired);
    const auto now = expired.host.current.time;
    const SteeringTargetMotion moving{
        {0, 2, 0}, expired.host.steeringFrame(), {8, 1}, now, now + .25};
    expired.composition.target = {{0, 3, 0}, &moving};
    retainLocalPhase(expired);
    const auto resolutions = expired.host.resolutions;
    const auto stale = continueLocal(expired, expired.host.current);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                && expired.host.resolutions == resolutions,
            "an expired reference cannot authorize another rendezvous phase");
    checkBoundaryStop(expired);
}

void configureSpring(Fixture& f) {
    f.composition = {};
    f.composition.linear = steeringAlgorithms::spring;
    f.configure(
        4096, 2, {4, 6, 8, 1}, .75, {}, 16, {}, {}, {}, SteeringSpringSettings{4, 4, .5, 2});
}

void springMotion(bool ground) {
    Fixture f(ground);
    configureSpring(f);
    const auto axis = ground ? Vec3{1, 0, 0} : Vec3{.6, .8, 0};
    const auto speed = axis * .5;
    auto target = f.host.current.state.position + axis * 3;
    SteeringTargetMotion motion{
        speed, f.host.steeringFrame(), {8, 1}, f.host.current.time, f.host.current.time};
    f.composition.target = {target, &motion};
    retainLocalPhase(f);
    constexpr unsigned phases = 16;
    for (unsigned phase = 1; phase < phases; ++phase) {
        target = target + speed * .5;
        motion.sampledAt = f.host.current.time;
        motion.validUntil = motion.sampledAt;
        ++motion.observation.revision;
        f.composition.target.position = target;
        advanceLocalPhase(f);
        require(f.host.current.owner == grant && bool(f.host.current.state.support) == ground,
                "spring continues with the same owner and contact mode");
    }
    target = target + speed * .5;
    require((f.host.current.state.position - target).length() < .01
                && (f.host.current.state.velocity - speed).length() < .01
                && f.host.sweeps >= phases,
            "observed spring closes the moving-target gap");
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "spring remains interruptible");
    checkBoundaryStop(f);

    Fixture radial(ground);
    configureSpring(radial);
    const auto normal = ground ? Vec3{0, 1, 0} : Vec3{0, 0, 1};
    const auto tangent = cross(normal, axis);
    const auto origin = radial.host.current.state.position;
    const auto now = radial.host.current.time;
    const SteeringTargetMotion fixed{{}, radial.host.steeringFrame(), {8, 1}, now, now};
    radial.composition.linear.reset();
    radial.composition.radial = steeringAlgorithms::elasticFollow;
    radial.composition.tangential = steeringAlgorithms::strafe;
    radial.composition.tangentNormal = normal;
    radial.composition.target = {origin + axis * 3, &fixed};
    retainLocalPhase(radial);
    const auto& observed = radial.host.current;
    require(dot(observed.state.position - origin, axis) > 0
                && std::abs(dot(observed.state.velocity, tangent) - 1) < .01
                && observed.owner == grant && radial.host.sweeps == 1,
            "elastic correction and tangent both reach the physical receipt");
    require(radial.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "elastic following remains interruptible");
    checkBoundaryStop(radial);
}

void springRefusals() {
    Fixture blocked;
    configureSpring(blocked);
    blocked.host.wall = .125;
    const auto now = blocked.host.current.time;
    const SteeringTargetMotion motion{{}, blocked.host.steeringFrame(), {8, 1}, now, now};
    blocked.composition.target = {blocked.host.current.state.position + Vec3{3, 0, 0}, &motion};
    const auto refusal = blocked.build();
    require(refusal.status == MovementStatus::refused
                && refusal.refusal == MovementRefusal::collision && blocked.host.sweeps == 1
                && !blocked.execution && !blocked.host.current.owner,
            "a spring cannot authorize travel through an obstacle");

    Fixture expired(false);
    configureSpring(expired);
    const auto start = expired.host.current.time;
    const SteeringTargetMotion target{{}, expired.host.steeringFrame(), {8, 1}, start, start};
    expired.composition.target = {expired.host.current.state.position + Vec3{3, 0, 0}, &target};
    retainLocalPhase(expired);
    const auto resolutions = expired.host.resolutions;
    const auto stale = continueLocal(expired, expired.host.current);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                && expired.host.resolutions == resolutions,
            "expired spring data cannot publish another phase");
    checkBoundaryStop(expired);
}

struct OffsetCourse {
    const char* label;
    Vec3 localOffset, initialArm, axis;
};

void followOffsetMotion(bool ground, const OffsetCourse& course) {
    Fixture f(ground);
    configureRendezvous(f);
    constexpr Vec3 initialForward{1, 0, 0}, initialUp{0, 1, 0};
    const auto [label, localOffset, initialArm, axis] = course;
    const auto drift = ground ? Vec3{.25, 0, .125} : Vec3{.125, .25, .125};
    const Vec3 origin{2, ground ? 0. : 3., 1};
    constexpr double rate = .25;
    const auto omega = axis * rate;
    const auto start = f.host.current.time;
    f.host.current.state.position = origin + initialArm - initialForward * .75;
    f.host.current.state.velocity = drift + cross(omega, initialArm);

    SteeringOffsetResult resolved;
    double maximumPositionError = 0, maximumVelocityError = 0;
    constexpr std::uint64_t phases = 16;
    for (std::uint64_t phase = 0; phase < phases; ++phase) {
        const auto time = f.host.current.time;
        const auto age = time - start;
        const SteeringEpoch epoch{f.host.steeringFrame(), time};
        const SteeringFrameObservation frame{origin + drift * age,
                                             rotated(initialForward, axis, rate * age),
                                             rotated(initialUp, axis, rate * age),
                                             drift,
                                             omega,
                                             epoch,
                                             {8, phase + 1}};
        resolved = resolveSteeringOffset(frame, localOffset, epoch, f.work);
        const auto arm = rotated(initialArm, axis, rate * age);
        require(resolved.status == SteeringStatus::ready && resolved.target
                    && resolved.target->motion
                    && (resolved.target->position - frame.origin - arm).length() < Host::error
                    && (resolved.target->motion->velocity - drift - cross(omega, arm)).length()
                           < Host::error,
                "the local offset follows the analytic rigid point and its tangential velocity");
        f.composition.target = resolved.target->view();
        if (phase == 0)
            retainLocalPhase(f);
        else
            advanceLocalPhase(f);

        const auto& observed = f.host.current;
        require(observed.owner == grant && observed.time == time + .5
                    && bool(observed.state.support) == ground,
                "the same owner observes each admitted phase with the domain's support");
        const auto endAge = observed.time - start;
        const auto endArm = rotated(initialArm, axis, rate * endAge);
        const auto relative = observed.state.position - origin - drift * endAge;
        require(dot(relative, endArm) > 0,
                "the observed body stays on the requested side of the target");
        if (phase >= phases / 2) {
            const auto positionError = relative - endArm;
            const auto velocityError = observed.state.velocity - drift - cross(omega, endArm);
            maximumPositionError = std::max(maximumPositionError, positionError.length());
            maximumVelocityError = std::max(maximumVelocityError, velocityError.length());
        }
    }
    const auto& end = f.host.current;
    const auto worldOffsetError =
        (end.state.position - origin - drift * (end.time - start) - initialArm).length();
    require(maximumPositionError < .12 && maximumVelocityError < .08 && worldOffsetError > 3
                && f.host.sweeps == phases,
            "the settled follower tracks the rotating offset through admitted sweeps");
    std::printf("%s %s position_error=%.6f velocity_error=%.6f world_offset_error=%.6f\n",
                ground ? "ground" : "volume",
                label,
                maximumPositionError,
                maximumVelocityError,
                worldOffsetError);
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "following the offset can stop under the same owner");
    checkBoundaryStop(f);
}

void offsetCourses(bool ground) {
    constexpr Vec3 up{0, 1, 0}, forward{1, 0, 0};
    followOffsetMotion(ground,
                       ground ? OffsetCourse{"follow offset", {2, 1, 0}, {2, 0, -1}, up}
                              : OffsetCourse{"follow offset", {0, 1.5, 2}, {0, 2, -1.5}, forward});
    followOffsetMotion(ground, {"lead", {2, 0, 0}, {2, 0, 0}, ground ? up : Vec3{0, .6, .8}});
    followOffsetMotion(ground,
                       ground ? OffsetCourse{"escort left", {0, 2, 0}, {0, 0, -2}, up}
                              : OffsetCourse{"escort right", {0, -2, 0}, {0, 0, 2}, forward});
}

void followOffsetRefusals() {
    const auto check = [](Vec3 localOffset, bool blocked) {
        Fixture f;
        configureRendezvous(f);
        // Both requested offsets point into the fixture wall's positive X
        // half-space. An escort reaches it through the target's left axis.
        const auto forward = localOffset.x != 0 ? Vec3{1, 0, 0} : Vec3{0, 0, 1};
        SteeringFrameObservation frame{
            {}, forward, {0, 1, 0}, {}, {}, {f.host.steeringFrame(), f.host.current.time}, {8, 1}};
        auto wrongEpoch = frame.epoch;
        ++wrongEpoch.frame.revision;
        auto offset = resolveSteeringOffset(frame, localOffset, wrongEpoch, f.work);
        require(offset.status == SteeringStatus::incompatibleFrame && !offset.target
                    && f.host.sweeps == 0,
                "an incompatible frame does not produce a target");
        offset = resolveSteeringOffset(frame, localOffset, frame.epoch, f.work);
        require(offset.status == SteeringStatus::ready && offset.target,
                "a fresh target can start offset following");
        f.composition.target = offset.target->view();
        retainLocalPhase(f);
        const auto resolutions = f.host.resolutions;
        const auto sweeps = f.host.sweeps;
        const SteeringEpoch now{f.host.steeringFrame(), f.host.current.time};
        if (blocked) {
            f.host.wall = 2;
            frame.epoch = now;
            ++frame.revision.revision;
            offset = resolveSteeringOffset(frame, localOffset * 10, now, f.work);
            require(offset.status == SteeringStatus::ready && offset.target,
                    "a fresh offset still requires physical admission");
            f.composition.target = offset.target->view();
        } else {
            const auto stale = resolveSteeringOffset(frame, localOffset, now, f.work);
            require(stale.status == SteeringStatus::staleTarget && !stale.target,
                    "the frame resolver refuses the previous observation");
        }
        const auto refused = continueLocal(f, f.host.current);
        require(!refused.proposal.command, "a failed continuation publishes no command");
        if (blocked) {
            require(refused.preparation.status == MovementStatus::refused
                        && refused.preparation.refusal == MovementRefusal::collision
                        && f.host.sweeps == sweeps + 1,
                    "the whole-body sweep refuses the new offset before a transition");
        } else {
            require(refused.preparation.status == MovementStatus::stale
                        && f.host.resolutions == resolutions && f.host.sweeps == sweeps,
                    "a resolved offset also expires before locomotion is evaluated");
        }
        checkBoundaryStop(f);
    };
    for (const Vec3 localOffset : {Vec3{1, 0, 0}, Vec3{0, 1, 0}}) {
        check(localOffset, false);
        check(localOffset, true);
    }
}

void anchorMotion(bool ground) {
    Fixture f(ground);
    constexpr double radius = .5;
    auto settings = f.configuration->values();
    settings.steering->arrivalRadius = radius;
    settings.steering->slowingRadius = 2.5;
    settings.steering->maximumSpeed = 2;
    f.configure(settings);
    const auto axis = ground ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
    const auto anchor = axis * 3;
    f.composition = {};
    f.composition.linear = steeringAlgorithms::arrive;
    f.composition.target = {anchor};
    retainLocalPhase(f);
    require((anchor - f.host.current.state.position).length() < 3,
            "the anchor attracts an observed body outside the arrival radius");
    for (unsigned phase = 1; phase < 8; ++phase)
        advanceLocalPhase(f);
    const auto stopped = f.host.current;
    const auto gap = (anchor - stopped.state.position).length();
    require(gap <= radius && stopped.state.velocity == Vec3{} && stopped.owner == grant,
            "the body stops inside the anchor radius");
    advanceLocalPhase(f);
    require(f.host.current.state == stopped.state && f.host.sweeps == 9,
            "another checked phase holds the observed anchor pose");
    f.execution->requestInterruption();
    f.tick(ExecutionEvent::interrupted);
    require(!f.host.current.owner && f.host.current.state == stopped.state,
            "an anchored body releases from rest without displacement");
    std::printf("%s anchor final_gap=%.6f\n", ground ? "ground" : "volume", gap);
}

void selectGuard(Fixture& f, SteeringTarget target) {
    f.configure(4096, 2, {0, 0, 2, 1});
    f.composition = {};
    f.composition.radial = steeringAlgorithms::maintainBand;
    f.composition.target = target;
}

void guardMotion(bool ground) {
    for (const double initialDistance : {0., 2., 3.}) {
        Fixture f(ground);
        const auto axis = ground ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
        const auto drift = axis * .5;
        f.host.current.state.velocity = drift;
        auto center = axis * initialDistance;
        const auto now = f.host.current.time;
        SteeringTargetMotion motion{drift, f.host.steeringFrame(), {8, 1}, now, now};
        selectGuard(f, {center, &motion});
        constexpr unsigned phases = 16;
        for (unsigned phase = 0; phase < phases; ++phase) {
            motion.sampledAt = f.host.current.time;
            motion.validUntil = motion.sampledAt;
            motion.observation.revision = phase + 1;
            f.composition.target.position = center;
            if (phase == 0)
                retainLocalPhase(f);
            else
                advanceLocalPhase(f);
            center = center + drift * .5;
            const auto& observed = f.host.current;
            require(observed.owner == grant && bool(observed.state.support) == ground,
                    "proximity guard retains the owner and the contact mode");
            if (initialDistance <= 2)
                require(
                    (center - observed.state.position).length() == initialDistance
                        && observed.state.velocity == drift,
                    "coincident and boundary guards travel with the target without radial pull");
        }
        const auto& observed = f.host.current;
        const auto distance = (center - observed.state.position).length();
        if (initialDistance > 2)
            require(distance >= 1.9 && distance <= 2
                        && (observed.state.velocity - drift).length() < .01,
                    "outside guard returns inside the configured radius and matches drift");
        std::printf("%s guard initial=%.6f final_gap=%.6f\n",
                    ground ? "ground" : "volume",
                    initialDistance,
                    distance);
        require(f.host.sweeps == phases, "the full body is checked for each guard phase");
        f.execution->requestInterruption();
        checkBoundaryStop(f);
    }
}

void anchorGuardRefusals() {
    for (const bool guard : {false, true}) {
        Fixture f;
        f.host.wall = .125;
        const SteeringTarget target{{3, 0, 0}};
        if (guard) {
            selectGuard(f, target);
        } else {
            f.composition = {};
            f.composition.linear = steeringAlgorithms::arrive;
            f.composition.target = target;
        }
        const auto blocked = f.build();
        require(blocked.status == MovementStatus::refused
                    && blocked.refusal == MovementRefusal::collision && !f.execution
                    && !f.host.current.owner && f.host.sweeps == 1,
                "return to the anchor or guard radius cannot bypass the sweep");
    }

    Fixture expired(false);
    const auto now = expired.host.current.time;
    const SteeringTargetMotion motion{{.5, 0, 0}, expired.host.steeringFrame(), {8, 1}, now, now};
    selectGuard(expired, {{2, 0, 0}, &motion});
    retainLocalPhase(expired);
    const auto resolutions = expired.host.resolutions;
    const auto refused = continueLocal(expired, expired.host.current);
    require(refused.preparation.status == MovementStatus::stale && !refused.proposal.command
                && expired.host.resolutions == resolutions && expired.host.sweeps == 1,
            "a stale guard target refuses before resolution and publication");
    checkBoundaryStop(expired);
}

void trailMotion(bool ground) {
    Fixture f(ground);
    configureRendezvous(f);
    constexpr Vec3 first{1, 0, 0};
    const auto second = ground ? Vec3{0, 0, 1} : Vec3{0, 1, 0};
    const auto start = f.host.current.time;
    const auto leaderAt = [&](double time) {
        const auto age = time - start;
        return age <= 1 ? first * age : first + second * (age - 1);
    };
    f.host.current.state.position = leaderAt(start - 1);
    f.host.current.state.velocity = first;
    SteeringTrailResult resolved;
    constexpr std::uint64_t phases = 16;
    double peakPositionError = 0;
    for (std::uint64_t phase = 0; phase < phases; ++phase) {
        const auto time = f.host.current.time;
        const SteeringEpoch epoch{f.host.steeringFrame(), time};
        const std::array samples{SteeringTrailSample{leaderAt(time - 1.5), time - 1.5},
                                 SteeringTrailSample{leaderAt(time - 1), time - 1},
                                 SteeringTrailSample{leaderAt(time - .5), time - .5},
                                 SteeringTrailSample{leaderAt(time), time}};
        const SteeringTrailObservation trail{samples, epoch.frame, {8, phase + 1}, 1};
        resolved = resolveSteeringTrail(trail, epoch, {1, 1.5, .5, 4}, f.work);
        require(resolved.status == SteeringStatus::ready && resolved.target
                    && resolved.target->position == leaderAt(time - 1),
                "the trail follows the observed legs through the corner");
        if (phase == 3) {
            const auto headingOffset = leaderAt(time) - second;
            require((resolved.target->position - headingOffset).length() > .5,
                    "the recent path keeps the target on the previous leg after the leader turns");
        }
        f.composition.target = resolved.target->view();
        if (phase == 0)
            retainLocalPhase(f);
        else
            advanceLocalPhase(f);
        const auto& observed = f.host.current;
        require(observed.owner == grant && observed.time == time + .5
                    && bool(observed.state.support) == ground,
                "an observed trace advances under one owner with the domain's support");
        peakPositionError = std::max(
            peakPositionError, (observed.state.position - leaderAt(observed.time - 1)).length());
    }
    const auto& end = f.host.current;
    const auto finalError = (end.state.position - leaderAt(end.time - 1)).length();
    const auto finalRateError = (end.state.velocity - second).length();
    require(peakPositionError < .5 && finalError < .01 && finalRateError < .01
                && f.host.sweeps == phases,
            "the observed follower turns, settles on the second leg and validates all sweeps");
    std::printf("%s trail peak_position_error=%.6f final_position_error=%.6f velocity_error=%.6f\n",
                ground ? "ground" : "volume",
                peakPositionError,
                finalError,
                finalRateError);
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "the trail follower stops through the existing owner");
    checkBoundaryStop(f);
}

void trailRefusals() {
    for (const bool blocked : {false, true}) {
        Fixture f;
        configureRendezvous(f);
        if (blocked)
            f.host.wall = .125;
        const auto time = f.host.current.time;
        const SteeringEpoch epoch{f.host.steeringFrame(), time};
        const std::array samples{SteeringTrailSample{{1, 0, 0}, time - .5},
                                 SteeringTrailSample{{2, 0, 0}, time}};
        const SteeringTrailObservation trail{samples, epoch.frame, {8, 1}, 1};
        const auto resolved = resolveSteeringTrail(trail, epoch, {1, .5, 1, 2}, f.work);
        require(resolved.status == SteeringStatus::ready && resolved.target,
                "a valid trace supplies the target");
        f.composition.target = resolved.target->view();
        if (blocked) {
            const auto collision = f.build();
            require(collision.status == MovementStatus::refused
                        && collision.refusal == MovementRefusal::collision && f.host.sweeps == 1
                        && !f.execution && !f.host.current.owner,
                    "the trace cannot authorize a shortcut through a wall");
        } else {
            retainLocalPhase(f);
            const auto resolutions = f.host.resolutions;
            const auto stale = continueLocal(f, f.host.current);
            require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command
                        && f.host.resolutions == resolutions,
                    "an expired point cannot authorize another phase");
            checkBoundaryStop(f);
        }
    }
}

void continuationRefusals() {
    Fixture lost;
    seekDirect(lost);
    lost.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(lost));
    lost.host.boundaryActor = boundaryPeer;
    const auto population =
        localPopulation(lost, externalAt(lost, boundaryPeer), NeighborKnowledge::positionOnly, 32);
    const AvoidancePhaseInput input{population, 0, {}, nullptr, true};
    retainLocalPhase(lost, &input);
    const auto stale = continueLocal(lost, lost.host.current, &input);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command,
            "an old population cannot authorize the next phase");
    checkBoundaryStop(lost);

    Fixture missing;
    seekDirect(missing);
    missing.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(missing));
    missing.host.boundaryActor = boundaryPeer;
    const auto observed = localPopulation(
        missing, externalAt(missing, boundaryPeer), NeighborKnowledge::positionOnly, 32);
    const AvoidancePhaseInput observedInput{observed, 0, {}, nullptr, true};
    retainLocalPhase(missing, &observedInput);
    const auto absent = continueLocal(missing, missing.host.current);
    require(absent.preparation.status == MovementStatus::missingData && !absent.proposal.command,
            "loss of neighbor observations cannot fall back to an unprotected continuation");
    checkBoundaryStop(missing);

    Fixture changed;
    seekDirect(changed);
    retainLocalPhase(changed);
    auto observation = changed.host.current;
    ++observation.version;
    const auto incompatible = continueLocal(changed, observation);
    require(!incompatible.proposal.command
                && incompatible.proposal.update.report.problem.issue
                       == ExecutionIssue::staleObservation,
            "the last physically confirmed body version is the only continuation boundary");
    checkBoundaryStop(changed);

    Fixture exhausted;
    seekDirect(exhausted);
    retainLocalPhase(exhausted);
    require(exhausted.work.consume(exhausted.work.limit() - exhausted.work.used()),
            "consume the remaining navigation grant");
    const auto noWork = continueLocal(exhausted, exhausted.host.current);
    require(noWork.preparation.status == MovementStatus::workLimit && !noWork.proposal.command,
            "the next phase has no fresh navigation budget");
    checkBoundaryStop(exhausted);
}

void continuationReceipts() {
    Fixture f;
    seekDirect(f);
    retainLocalPhase(f);
    const SourceRevision nextBoundary{boundaryPermit.identity, boundaryPermit.revision + 1};
    f.host.authorizedBoundary = nextBoundary;
    const auto continuation = continueLocal(f, f.host.current, nullptr, nextBoundary);
    require(continuation.proposal.command.has_value(), "prepare a second retained phase");
    const auto& command = *continuation.proposal.command;
    const auto unknown = f.execution->acknowledge(
        {grant, command.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    const auto spent = f.work.used();
    const auto waiting = continueLocal(f, f.host.current);
    require(unknown.report.authority == ExecutionAuthority::unknown && !waiting.proposal.command
                && waiting.proposal.update.event == ExecutionEvent::awaitingReceipt
                && f.work.used() == spent,
            "an unknown transition receipt blocks new preparation and effects");
    auto incomplete = f.host.submit(command, f.physical);
    require(incomplete.status == ExecutionReceiptStatus::applied, "the host applies once");
    incomplete.steeringBoundary.reset();
    require(f.execution->acknowledge(incomplete).event == ExecutionEvent::awaitingReceipt,
            "the applied receipt must echo the new boundary proof");
    const auto receipt = f.host.reconcile(grant, command.sequence(), f.physical);
    require(f.execution->acknowledge(receipt).event == ExecutionEvent::began
                && f.execution->report().movementIndex == 1,
            "reconciliation settles the same command and its next permit");
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::advanced);
    require(f.execution->requestInterruption().event == ExecutionEvent::interruptionRequested,
            "the host can explicitly finish with the checked fallback");
    checkBoundaryStop(f);
}

void continuationPermits() {
    Fixture unsupported;
    seekDirect(unsupported);
    require(unsupported.build(.5, grant, nullptr, boundaryPermit).status
                    == MovementStatus::unsupported
                && !unsupported.execution && !unsupported.host.current.owner,
            "a host without a checked fallback cannot retain control");

    Fixture replay;
    seekDirect(replay);
    retainLocalPhase(replay);
    const auto stale = continueLocal(replay, replay.host.current, nullptr, boundaryPermit);
    require(stale.preparation.status == MovementStatus::stale && !stale.proposal.command,
            "the previous boundary permit cannot authorize the next boundary");
    checkBoundaryStop(replay);

    Fixture revoked;
    seekDirect(revoked);
    retainLocalPhase(revoked);
    const SourceRevision nextBoundary{boundaryPermit.identity, boundaryPermit.revision + 1};
    revoked.host.authorizedBoundary = nextBoundary;
    const auto next = continueLocal(revoked, revoked.host.current, nullptr, nextBoundary);
    require(next.proposal.command.has_value(), "a valid permit prepares the transition");
    revoked.host.authorizedBoundary.reset();
    const auto before = revoked.host.current.version;
    revoked.settle(*next.proposal.command, ExecutionEvent::declined);
    require(revoked.host.current.version == before && revoked.host.activeBoundary == boundaryPermit,
            "revocation declines before effects and preserves the previous fallback");
    checkBoundaryStop(revoked);
}

void directAvoidancePermit(bool retainBoundary = false) {
    Fixture f, peer;
    seekDirect(f);
    f.configure(8192, 2, {4, 6, 8, 1}, .75, localAvoidance(f));
    peer.host.current = externalAt(f, retainBoundary ? boundaryPeer : Vec3{6, 0, 0});
    const auto boundary = retainBoundary ? std::optional{boundaryPermit} : std::nullopt;
    f.host.authorizedBoundary = boundary;
    if (retainBoundary)
        f.host.boundaryActor = boundaryPeer;
    peer.host.neutralGuide = true;
    const auto& start = peer.host.current.state;
    const auto hold = prepareMovement(*peer.model,
                                      {start, start, peer.host.current.body, .5},
                                      peer.host,
                                      peer.configuration->values().checks,
                                      peer.work,
                                      peer.memory);
    require(hold.candidate.has_value(), "prepare the peer's holding motion");
    const SourceRevision peerGrant{31, 1};
    peer.execution.emplace(peer.model,
                           *hold.candidate,
                           peer.host,
                           peer.configuration->values().execution,
                           peerGrant,
                           peer.work,
                           peer.memory,
                           peer.host.current);
    peer.tick(ExecutionEvent::began);
    const auto engagement = peer.execution->engagement();
    require(engagement.has_value(), "the peer's hold has an applied receipt");
    const auto population =
        localPopulation(f, peer.host.current, NeighborKnowledge::linearVelocity, 32);
    const std::array commitments{AvoidanceCommitment{1, *engagement, 0}};
    const std::array peers{MovementPhasePeer{peer.host.current.body,
                                             peerGrant,
                                             peer.host.current.version,
                                             engagement->receiptSequence(),
                                             0}};
    const auto& self = f.host.current;
    MovementPhasePermit permit{{32, 1},
                               population.source()->description().revision,
                               f.host.steeringFrame(),
                               self.body,
                               self.version + 1,
                               self.time,
                               .5,
                               peers};
    const AvoidancePhaseInput input{population, 0, commitments, &permit, true};
    require(f.build(.5, grant, &input).status == MovementStatus::stale && f.host.resolutions == 0,
            "reject a permit for another observed body version");
    permit.observationVersion = self.version;
    CoordinationPermitRegistration registration(permit.revision.identity);
    f.host.permit = &registration;
    require(registration.offer(permit, self) == MovementStatus::ready
                && f.build(.5, grant, &input, boundary).status == MovementStatus::ready,
            "admit the phase with the registered peer proof");
    const auto begin = f.execution->propose(f.host.current, .25);
    require(begin.command.has_value(), "actual native begin proposal");
    f.settle(*begin.command, ExecutionEvent::began);
    // A claimed terminal observation cannot turn BEGIN into the final advance.
    // This checks the authoritative core rule without any language boundary.
    auto claimed = f.host.current;
    claimed.time = begin.command->before().time + begin.command->candidate().request().duration;
    claimed.state = begin.command->candidate().request().terminal;
    require(!registration.complete(*begin.command, claimed, 0, 0)
                && registration.state() == CoordinationPermitState::committed,
            "native registration keeps protection after forged begin completion");
    require(registration.state() == CoordinationPermitState::committed
                && f.host.lastReceipt->coordination == permit.revision,
            "the first local command commits the same permit before motion");
    peer.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::advanced);
    peer.tick(ExecutionEvent::completed);
    f.tick(retainBoundary ? ExecutionEvent::advanced : ExecutionEvent::completed);
    require(registration.state() == CoordinationPermitState::idle
                && f.host.lastReceipt->coordination == permit.revision
                && f.host.current.owner == (retainBoundary ? std::optional{grant} : std::nullopt),
            "the protected local phase settles before releasing its permit");
    if (retainBoundary) {
        f.execution->requestInterruption();
        checkBoundaryStop(f);
    }
}

void directAvoidanceConfiguration() {
    Fixture f;
    auto settings = f.configuration->values();
    NavigationOverrides profile{};
    profile.steeringAvoidance = localAvoidance(f);
    NavigationOverrides request{};
    request.steeringAvoidance = profile.steeringAvoidance;
    request.steeringAvoidance->maximumNeighbors = 0;
    const auto resolve = [&](NavigationOverridePolicy policy, bool applyRequest) {
        auto builder = NavigationConfigurationBuilder()
                           .common(settings, {34, 1})
                           .profile(profile, {35, 1})
                           .requestPolicy(policy);
        if (applyRequest)
            builder.request(request, {36, 1});
        return builder.resolve({37, 1}, 32);
    };
    const auto selected = resolve({}, false);
    require(selected.configuration
                && selected.configuration->origins().steeringAvoidance
                       == ConfigurationOrigin::profile,
            "a profile explicitly enables local avoidance");
    require(resolve({}, true).status == ConfigurationStatus::forbiddenOverride,
            "request cannot replace the section without permission");
    NavigationOverridePolicy permissions{};
    permissions.steeringAvoidance = true;
    const auto overridden = resolve(permissions, true);
    require(overridden.configuration
                && overridden.configuration->origins().steeringAvoidance
                       == ConfigurationOrigin::request
                && overridden.configuration->values().steeringAvoidance->maximumNeighbors == 0,
            "the permitted request preserves the explicit zero neighbor quota");
    profile.steeringAvoidance->trackingError = -1;
    require(resolve(permissions, true).status == ConfigurationStatus::invalidSettings,
            "invalid inherited layers cannot be hidden behind a valid request");
    profile.steeringAvoidance = localAvoidance(f);
    settings.steering.reset();
    require(resolve({}, false).status == ConfigurationStatus::invalidSettings,
            "an avoidance section alone cannot enable steering");
}

SteeringSelectedExecutionBuild
conditionalBuild(Fixture& f, bool ground, double duration = .5, bool guarded = false) {
    SteeringComposition unused{};
    unused.linear = "test.unselected";
    const std::array conditions{SteeringCondition{SteeringSupportCondition::present, 0}};
    auto choices = ground ? std::array{f.composition, unused} : std::array{unused, f.composition};
    std::optional<SteeringGuards> guards;
    std::array<std::optional<BoundSteeringComposition>, 2> snapshots;
    if (guarded) {
        require(f.registry.add("test.unselected",
                               [](const SteeringInput&, const SteeringSettings&, WorkContext&) {
                                   return SteeringVelocity{SteeringStatus::callbackFailure, {}};
                               }),
                "registered unused branch must never execute");
        auto built = SteeringGuardBuilder({1, 3, 2, 4096}, f.work, f.memory)
                         .all()
                         .test({SteeringSupportCondition::present})
                         .test({SteeringSupportCondition::any, 0})
                         .end()
                         .build();
        require(built.guards.has_value(), "physical guard construction");
        guards = std::move(built.guards);
        for (std::size_t i = 0; i < choices.size(); ++i) {
            const auto& input = choices[i];
            SteeringRecipeBuilder recipe({1024, 4096}, f.work, f.memory);
            if (input.radial)
                recipe.radial(*input.radial);
            if (input.tangential)
                recipe.tangential(*input.tangential);
            if (input.linear)
                recipe.linear(*input.linear);
            if (input.normal)
                recipe.normal(input.normal->strategy);
            if (input.facing)
                recipe.facing(input.facing->strategy);
            if (input.drive)
                recipe.drive(input.drive->strategy);
            if (input.normalVelocity)
                recipe.normalVelocity();
            auto configured = recipe.build(f.registry);
            require(configured.recipe.has_value(), "physical mode recipe");
            auto bound = configured.recipe->bind(input, f.work);
            require(bound.composition.has_value(), "physical observed snapshot");
            snapshots[i] = std::move(bound.composition);
            choices[i] = snapshots[i]->view();
        }
    }
    const auto selection = guards ? SteeringSelection{{}, choices, 1, guards->view()}
                                  : SteeringSelection{conditions, choices, conditions.size()};
    return f.builder.buildSteeringExecution(f.execution,
                                            f.host,
                                            f.model,
                                            f.registry,
                                            selection,
                                            f.host.current,
                                            duration,
                                            grant,
                                            f.work,
                                            f.memory);
}

void drive(bool ground, bool conditional = false, bool guarded = false) {
    Fixture f(ground);
    const auto build = [&] {
        if (!conditional)
            return f.build();
        const auto selected = conditionalBuild(f, ground, .5, guarded);
        require(selected.branch == (ground ? 0 : 1), "supported branch or explicit fallback");
        return selected.phase;
    }();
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

void sweep(bool conditional = false, bool guarded = false) {
    Fixture f;
    f.configure(4096, 4);
    f.composition.radial.reset();
    f.composition.tangential.reset();
    f.composition.facing->target = SteeringTarget{forward * -1};
    f.host.wall = .99;
    require(std::sin(2.0) < f.host.wall, "initial and final orientation are clear");
    const auto blocked = [&] {
        if (!conditional)
            return f.build(1);
        const auto selected = conditionalBuild(f, true, 1, guarded);
        require(selected.branch == 0, "collision preserves the selected branch");
        return selected.phase;
    }();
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

void authority(bool conditional = false) {
    Fixture stale;
    require(stale.build().status == MovementStatus::ready, "bound candidate");
    ++stale.host.current.version;
    const auto rejected = stale.execution->propose(stale.host.current, .25);
    require(!rejected.command
                && rejected.update.report.problem.issue == ExecutionIssue::staleObservation,
            "same state under a newer observation cannot start the old program");

    Fixture deviate;
    const auto built = conditional ? conditionalBuild(deviate, true).phase : deviate.build();
    require(built.status == MovementStatus::ready, "prepare the physical movement");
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

constexpr SourceRevision guideRevision{24, 1};
enum class GuideCase {
    standard,
    otherModel,
    unlockedFinal,
    missingProof,
    staleProof
};

class GuidePolicy final : public MovementPhasePolicy {
public:
    GuidePolicy(Fixture& fixture, GuideCase scenario) : fixture_(fixture), scenario_(scenario) {}
    SourceRevision revision() const noexcept override {
        return {25, 1};
    }
    SourceRevision inputRevision() const noexcept override {
        return guideRevision;
    }
    MovementPhaseTarget target(const MovementPhaseContext& context,
                               WorkContext& work) const override {
        const auto& observation = context.observation;
        const auto& base = context.guide.phases()[context.phase].candidate.request();
        auto& host = fixture_.host;
        const auto side = cross(host.axis, forward);
        const auto state = pose(observation.state.hostState);
        const auto heading = rotated(forward, host.axis, state.angle);
        const SteeringEpoch epoch{host.steeringFrame(), observation.time};
        const SteeringFacingObservation facing{heading, host.axis * state.speed, epoch};
        const auto direction =
            context.phase == 0 || (context.phase == 2 && scenario_ == GuideCase::unlockedFinal)
                ? side
                : (context.phase == 1 ? side * -1 : heading);
        const SteeringComposition composition{
            {observation.state.position + direction},
            {},
            {},
            {},
            SteeringFacingRequest{steeringAlgorithms::faceTarget, &facing, host.axis}};
        const auto& settings = *fixture_.configuration->values().steering;
        const auto preference = fixture_.registry.compose(
            composition, observation.state, base.duration, settings, work.work, work.memory, epoch);
        if (preference.status != SteeringStatus::ready)
            return {{MovementStatus::invalidInput, MovementRefusal::none, {}}, 1};
        auto endpoint = host.resolveSteering({observation,
                                              settings,
                                              &facing,
                                              preference.velocity,
                                              preference.angularVelocity,
                                              base.duration},
                                             work);
        const auto version = observation.version - (scenario_ == GuideCase::staleProof ? 1 : 0);
        const SteeringPhaseTarget proof{&host,
                                        observation.body,
                                        observation.source,
                                        version,
                                        epoch,
                                        settings,
                                        facing,
                                        preference.velocity,
                                        preference.angularVelocity};
        return {std::move(endpoint),
                1,
                {},
                scenario_ == GuideCase::missingProof && context.phase ? std::nullopt
                                                                      : std::optional{proof}};
    }
    MovementBodyCheck validatePrepared(const MovementPhaseContext&,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory&,
                                       WorkContext&) const override {
        ++admitted;
        return {MovementStatus::ready,
                MovementRefusal::none,
                MovementCoverage::wholeMovement,
                candidate.sourceRevision()};
    }
    mutable unsigned admitted{};

private:
    Fixture& fixture_;
    GuideCase scenario_;
};

std::shared_ptr<GuidePolicy> installGuide(Fixture& fixture,
                                          GuideCase scenario = GuideCase::standard) {
    const auto initial = fixture.host.current.state;
    fixture.host.neutralGuide = true;
    std::array phases{MovementPhase{fixture.model, {}, .5},
                      MovementPhase{fixture.model, {}, .5},
                      MovementPhase{fixture.model, {}, .5}};
    if (scenario == GuideCase::otherModel)
        phases[1].model = std::make_shared<AngularRamp>();
    const auto& config = fixture.configuration->values();
    auto guide = MovementSequenceBuilder()
                     .phases(phases)
                     .checks(config.checks)
                     .limits({phases.size(), 4096, 8192})
                     .prepare({initial, initial, fixture.host.current.body},
                              fixture.host,
                              nullptr,
                              guideRevision,
                              fixture.work,
                              fixture.memory);
    require(guide.status == MovementStatus::ready && guide.sequence, "prepare neutral guide");
    auto policy = std::make_shared<GuidePolicy>(fixture, scenario);
    fixture.execution.emplace(std::move(guide.sequence),
                              fixture.host,
                              nullptr,
                              config.execution,
                              config.checks,
                              grant,
                              fixture.work,
                              fixture.memory,
                              policy);
    return policy;
}

void advancePhase(Fixture& fixture, ExecutionEvent final = ExecutionEvent::advanced) {
    fixture.tick(ExecutionEvent::began);
    fixture.tick(ExecutionEvent::advanced);
    fixture.tick(final);
}

void guided(bool ground) {
    Fixture f(ground);
    const auto policy = installGuide(f);
    advancePhase(f);
    require(f.host.current.owner == grant && f.host.current.state.hostState == token(.5, 2),
            "first junction carries measured angular state under the original grant");
    advancePhase(f);
    require(f.host.current.owner == grant && f.host.current.state.hostState == token(.5, -2)
                && f.execution->report().movementIndex == 1,
            "second phase starts from the actual pose and reverses angular speed");
    advancePhase(f, ExecutionEvent::completed);
    require(!f.host.current.owner && f.host.current.state.hostState == token(0, 0)
                && f.host.sweeps == 3 && f.host.ordinaryChecks == 3 && policy->admitted == 3,
            "oriented sweep precedes policy approval on every phase including the locked endpoint");
    require(bool(f.host.current.state.support) == ground, "the original support is preserved");
    std::printf("guided phases work=%llu peak_preparation_bytes=%zu\n",
                static_cast<unsigned long long>(f.work.used()),
                f.execution->report().peakPreparationBytes);
}

void guidedSweep() {
    Fixture f;
    f.host.wall = .6;
    const auto policy = installGuide(f);
    advancePhase(f);
    require(std::sin(.5) < f.host.wall && std::sin(.75) > f.host.wall,
            "second phase endpoints clear but angular reversal hits");
    const auto rejected = f.execution->propose(f.host.current, .25);
    require(!rejected.command && rejected.update.report.authority == ExecutionAuthority::owned
                && rejected.update.report.problem.refusal == MovementRefusal::collision
                && f.host.current.state.hostState == token(.5, 2) && policy->admitted == 1,
            "a refused sweep publishes no transition and preserves the last observed pose");
    f.tick(ExecutionEvent::interrupted);
    require(!f.host.current.owner, "release occurs on the interruption receipt");
}

void guidedJunctions() {
    Fixture otherModel;
    installGuide(otherModel, GuideCase::otherModel);
    const auto changed = otherModel.execution->propose(otherModel.host.current, .25);
    require(!changed.command
                && changed.update.report.problem.movement == MovementStatus::invalidInput
                && otherModel.host.sweeps == 0,
            "identical revision tokens do not authorize a pose transfer across model instances");

    Fixture missing;
    installGuide(missing, GuideCase::missingProof);
    advancePhase(missing);
    const auto noProof = missing.execution->propose(missing.host.current, .25);
    require(!noProof.command
                && noProof.update.report.problem.movement == MovementStatus::invalidInput
                && missing.host.sweeps == 1,
            "an altered observed pose requires typed validation at the next phase");
    missing.tick(ExecutionEvent::interrupted);

    Fixture locked;
    installGuide(locked, GuideCase::unlockedFinal);
    advancePhase(locked);
    advancePhase(locked);
    const auto final = locked.execution->propose(locked.host.current, .25);
    require(!final.command && final.update.report.problem.movement == MovementStatus::invalidInput
                && locked.host.sweeps == 2,
            "typed steering cannot rewrite the final pose");
    locked.tick(ExecutionEvent::interrupted);
}

void guidedObservation() {
    Fixture stale;
    installGuide(stale, GuideCase::staleProof);
    const auto replay = stale.execution->propose(stale.host.current, .25);
    require(!replay.command && replay.update.report.problem.movement == MovementStatus::stale
                && stale.host.sweeps == 0,
            "same time with an older observation version is stale");

    Fixture quota;
    quota.configure(0);
    installGuide(quota);
    quota.host.memoryFailure = true;
    const auto exhausted = quota.execution->propose(quota.host.current, .25);
    require(!exhausted.command
                && exhausted.update.report.problem.movement == MovementStatus::memoryLimit
                && quota.host.sweeps == 0,
            "callback scratch exhaustion prevents admission");
}
void configureChoice(Fixture& f, const SteeringChoice& choice) {
    auto settings = f.configuration->values();
    const auto steering = *settings.steering;
    settings.steering.reset();
    settings.steeringChoice.reset();
    auto input = NavigationConfigurationBuilder()
                     .common(settings, {5, 1})
                     .requestPolicy({})
                     .capture({128, 0, 0, 0, 0, 65536}, f.work, f.memory);
    require(bool(input.input), "fluent physical steering input");
    NavigationProfileBuilder builder(*input.input, {7, 1}, {8, 1}, {0, 0, 65536}, f.work, f.memory);
    auto proxy = builder.steering(steering);
    if (const auto* recipe = std::get_if<SteeringRecipe>(&choice))
        proxy.recipe(*recipe);
    else
        proxy.program(std::get<SteeringProgram>(choice));
    auto profile = proxy.end().build({128, {0, 0, 0, 0}, 0, 0}, f.work, f.memory);
    require(profile.profile
                && profile.profile->configuration.origins().steering == ConfigurationOrigin::profile
                && profile.profile->configuration.origins().steeringChoice
                       == ConfigurationOrigin::profile,
            "native fluent settings and recipe reach physical configuration");
    f.configuration = std::move(profile.profile->configuration);
    f.builder.body(f.host.current.body, f.host).configuration(*f.configuration);
}

struct PhaseObservationSource final : SteeringObservationSource {
    explicit PhaseObservationSource(std::span<const SteeringComposition> values) : inputs(values) {}
    std::span<const SteeringComposition> inputs;
    std::size_t calls{};
    std::optional<std::size_t> last;
    std::function<void()> onAcquire;
    SteeringRecipeBinding
    acquire(std::size_t branch, const SteeringRecipe& recipe, WorkBudget& work) override {
        ++calls;
        last = branch;
        if (onAcquire)
            onAcquire();
        return recipe.bind(inputs[branch], work);
    }
};

void pursuitToFollowing(bool ground, bool stale) {
    Fixture f(ground);
    f.configure(4096, 2, {1, 2, 3, 1}, .75, {}, 8, {}, SteeringPredictionSettings{1, 1});
    auto near = SteeringGuardBuilder({1, 1, 1, 4096}, f.work, f.memory)
                    .test({.maximumTargetDistance = 3.5})
                    .build();
    auto follow = SteeringRecipeBuilder({128, 4096}, f.work, f.memory)
                      .radial(steeringAlgorithms::maintainRange)
                      .build(f.registry);
    auto pursue = SteeringRecipeBuilder({128, 4096}, f.work, f.memory)
                      .linear(steeringAlgorithms::pursue)
                      .build(f.registry);
    require(near.guards && follow.recipe && pursue.recipe, "physical chase and follow recipes");
    auto program = SteeringProgramBuilder(*near.guards, {2, 4096}, f.work, f.memory)
                       .when(*follow.recipe)
                       .otherwise(*pursue.recipe)
                       .build();
    require(bool(program.program), "native program owns distance rule");
    configureChoice(f, *program.program);

    constexpr Vec3 targetVelocity{.5, 0, 0};
    const auto startTime = f.host.current.time;
    const auto targetAt = [startTime, targetVelocity](double time) {
        return Vec3{4, 0, 0} + targetVelocity * (time - startTime);
    };
    SteeringTargetMotion motion;
    std::array<SteeringComposition, 2> inputs;
    PhaseObservationSource source(inputs);
    const auto observeTarget = [&](double time) {
        const SteeringEpoch epoch{f.host.steeringFrame(), time};
        motion = {targetVelocity, epoch.frame, {42, f.host.current.version + 1}, time, time + .5};
        const SteeringGuardTarget target{targetAt(time), epoch};
        for (auto& input : inputs)
            input.target = {target.position, &motion};
        f.programRequest = SteeringProgramQuery{inputs.size(), source, target};
    };

    observeTarget(f.host.current.time);
    const auto first = retainLocalPhase(f);
    require(first.preference.branch == 1 && source.calls == 1 && source.last == 1,
            "distant target opens the pursuit branch only");
    const auto observed = f.host.current;
    const auto resolutions = f.host.resolutions;
    const auto before = f.work.used();

    if (stale) {
        const auto rejected = continueLocal(f, observed);
        require(rejected.preparation.status == MovementStatus::stale
                    && rejected.preparation.preference.status == SteeringStatus::staleTarget
                    && !rejected.preparation.preference.branch && !rejected.proposal.command
                    && source.calls == 1 && f.host.resolutions == resolutions
                    && f.host.current.state == observed.state
                    && f.host.current.time == observed.time && f.host.current.owner == grant
                    && f.work.used() > before,
                "expired distance observation cannot select, resolve or release a moving body");
        checkBoundaryStop(f);
        return;
    }

    constexpr unsigned followPhases = 8;
    for (unsigned phase = 0; phase < followPhases; ++phase) {
        const auto receipt = f.host.current;
        const bool final = phase + 1 == followPhases;
        const auto boundary =
            final ? std::nullopt
                  : std::optional{SourceRevision{boundaryPermit.identity, phase + 2}};
        f.host.authorizedBoundary = boundary;
        observeTarget(receipt.time);
        const auto used = f.work.used();
        const auto next = continueLocal(f, receipt, nullptr, boundary);
        require(next.preparation.status == MovementStatus::ready
                    && next.preparation.preference.branch == 0 && source.calls == phase + 2
                    && source.last == 0 && next.proposal.command
                    && next.proposal.command->execution() == grant
                    && next.proposal.command->before().state == receipt.state
                    && f.work.used() > used,
                "near target stays in follow from each receipt under the same owner and grant");
        f.settle(*next.proposal.command, ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(final ? ExecutionEvent::completed : ExecutionEvent::advanced);
    }
    const auto settled = f.host.current;
    const auto relativeSpeed = (settled.state.velocity - targetVelocity).length();
    const auto gap = (targetAt(settled.time) - settled.state.position).length();
    require(relativeSpeed < .02 && std::abs(gap - 2) < .02 && !settled.owner
                && f.execution->arrival() && bool(settled.state.support) == ground,
            "observed follow phase approaches requested separation with lower relative speed");
    std::printf("distance transition ground=%d gap=%.6f relative_speed=%.6f work=%llu\n",
                ground,
                gap,
                relativeSpeed,
                static_cast<unsigned long long>(f.work.used() - before));
}

void ownedProgram(bool useQuery) {
    const auto makeProgram = [](Fixture& f) {
        auto guards = SteeringGuardBuilder({1, 1, 1, 4096}, f.work, f.memory)
                          .test({SteeringSupportCondition::any, 0})
                          .build();
        auto recipe = SteeringRecipeBuilder({128, 4096}, f.work, f.memory)
                          .linear(steeringAlgorithms::seek)
                          .build(f.registry);
        require(guards.guards && recipe.recipe, "physical program sources");
        auto made = SteeringProgramBuilder(*guards.guards, {2, 4096}, f.work, f.memory)
                        .when(*recipe.recipe)
                        .otherwise(*recipe.recipe)
                        .build();
        require(bool(made.program), "physical program owns sources");
        return *made.program;
    };
    for (const bool ground : {true, false}) {
        Fixture f(ground);
        auto program = std::optional{makeProgram(f)};
        configureChoice(f, *program);
        std::array<SteeringComposition, 2> inputs{SteeringComposition{.target = {{8, 0, 0}}},
                                                  SteeringComposition{}};
        require(f.build().status == MovementStatus::invalidInput && !f.execution
                    && f.host.resolutions == 0,
                "profile program refuses a single composition before endpoint resolution");
        const auto adHoc = conditionalBuild(f, ground);
        require(adHoc.phase.status == MovementStatus::invalidInput && !adHoc.branch && !f.execution
                    && f.host.resolutions == 0,
                "ad hoc conditions cannot select a different branch for the profile program");
        auto source = std::optional{PhaseObservationSource{inputs}};
        f.programRequest = useQuery ? SteeringRequest{SteeringProgramQuery{2, *source}}
                                    : SteeringRequest{SteeringProgramInput{inputs}};
        program.reset();
        const auto first = retainLocalPhase(f);
        require(first.preference.branch == 0 && source->calls == (useQuery ? 1 : 0),
                "profile selects once and acquires only the initial branch");
        const auto confirmed = f.host.current;
        const auto before = f.work.used();
        inputs[0] = {};
        inputs[1].target.position = ground ? Vec3{0, 0, 8} : Vec3{0, 8, 0};
        const auto next = continueLocal(f, confirmed);
        require(
            next.preparation.status == MovementStatus::ready && next.proposal.command
                && next.preparation.preference.branch == 1
                && next.proposal.command->execution() == grant && f.work.used() > before,
            "owned program feeds existing continuation with same authority and cumulative grant");
        require(source->calls == (useQuery ? 2 : 0) && (!useQuery || source->last == 1),
                "continuation acquires exactly one fresh fallback observation");
        f.programRequest.reset();
        source.reset();
        f.configuration.reset();
        f.builder = NavigationBuilder{};
        f.settle(*next.proposal.command, ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        require(f.execution->arrival() && !f.host.current.owner
                    && f.host.current.time == confirmed.time + .5
                    && f.host.current.state.position != confirmed.state.position
                    && bool(f.host.current.state.support) == ground,
                "observed continuation survives all program/configuration owners closing");

        Fixture blocked(ground);
        const auto deniedProgram = makeProgram(blocked);
        configureChoice(blocked, deniedProgram);
        inputs[0].target.position = cross(blocked.host.axis, blocked.host.arm) * 8;
        PhaseObservationSource blockedSource(inputs);
        blocked.programRequest = useQuery ? SteeringRequest{SteeringProgramQuery{2, blockedSource}}
                                          : SteeringRequest{SteeringProgramInput{inputs}};
        blocked.host.wall = .99;
        const auto refused = blocked.build();
        std::printf("program collision ground=%d status=%d refusal=%d sweeps=%zu\n",
                    ground,
                    static_cast<int>(refused.status),
                    static_cast<int>(refused.refusal),
                    static_cast<std::size_t>(blocked.host.sweeps));
        require(
            refused.status == MovementStatus::refused && !blocked.execution
                && refused.preference.branch == 0 && blocked.host.sweeps == 1
                && !blocked.host.current.owner,
            "selected phase collision refuses before effects without trying another physical branch");

        Fixture conflict(ground);
        configureChoice(conflict, makeProgram(conflict));
        inputs[0].target.position = {8, 0, 0};
        PhaseObservationSource conflictSource(inputs);
        conflict.programRequest = useQuery
                                      ? SteeringRequest{SteeringProgramQuery{2, conflictSource}}
                                      : SteeringRequest{SteeringProgramInput{inputs}};
        retainLocalPhase(conflict);
        conflict.programRequest.reset();
        const auto resolutions = conflict.host.resolutions;
        const auto incompatible = continueLocal(conflict, conflict.host.current);
        require(incompatible.preparation.status == MovementStatus::invalidInput
                    && !incompatible.proposal.command && conflict.host.resolutions == resolutions
                    && conflict.host.current.owner == grant,
                "single-input continuation cannot bypass program or release its engaged authority");
        checkBoundaryStop(conflict);
        if (useQuery) {
            Fixture reentrant(ground);
            configureChoice(reentrant, makeProgram(reentrant));
            PhaseObservationSource nested(inputs);
            reentrant.programRequest = SteeringProgramQuery{2, nested};
            nested.onAcquire = [&] {
                const auto inner = reentrant.builder.composeSteering(reentrant.registry,
                                                                     *reentrant.programRequest,
                                                                     reentrant.host.current.state,
                                                                     .5,
                                                                     reentrant.work,
                                                                     reentrant.memory);
                require(inner.status == SteeringStatus::invalidInput,
                        "existing builder guard rejects acquisition reentrance");
            };
            const auto refused = reentrant.build();
            require(refused.status == MovementStatus::invalidInput && !reentrant.execution
                        && reentrant.host.resolutions == 0 && nested.calls == 1,
                    "latched reentrance cannot publish an endpoint, owner or retry");

            Fixture stale(ground);
            configureChoice(stale, makeProgram(stale));
            PhaseObservationSource changesWorld(inputs);
            stale.programRequest = SteeringProgramQuery{2, changesWorld};
            changesWorld.onAcquire = [&] { ++stale.host.source.revision; };
            const auto changed = stale.build();
            require(changed.status == MovementStatus::stale && !stale.execution
                        && stale.host.resolutions == 0 && changesWorld.calls == 1,
                    "world changes during observation acquisition refuse before physical effects");
        }
    }
}
void configuredRecipe() {
    const auto configure = &configureChoice;
    const auto select = [&](Fixture& f) {
        auto recipe = SteeringRecipeBuilder({128, 4096}, f.work, f.memory)
                          .linear(steeringAlgorithms::seek)
                          .build(f.registry);
        require(bool(recipe.recipe), "profile recipe source");
        configure(f, *recipe.recipe);
        seekDirect(f);
        f.composition.linear.reset();
    };
    for (const bool ground : {true, false}) {
        Fixture multi(ground);
        {
            auto recipe = SteeringRecipeBuilder({128, 4096}, multi.work, multi.memory)
                              .radial(steeringAlgorithms::maintainRange)
                              .tangential(steeringAlgorithms::strafe)
                              .facing(steeringAlgorithms::faceTarget)
                              .build(multi.registry);
            require(bool(recipe.recipe), "multi-axis profile recipe source");
            configure(multi, *recipe.recipe);
        }
        multi.composition.radial.reset();
        multi.composition.tangential.reset();
        multi.composition.facing->strategy = {};
        const auto composite = multi.build();
        require(composite.status == MovementStatus::ready && composite.preference.velocity
                    && composite.preference.angularVelocity,
                "profile axes compose translation and current facing before physical admission");
        multi.configuration.reset();
        multi.builder = NavigationBuilder{};
        multi.tick(ExecutionEvent::began);
        multi.tick(ExecutionEvent::advanced);
        multi.tick(ExecutionEvent::completed);
        require(multi.execution->arrival() && !multi.host.current.owner
                    && multi.host.current.state.position.length() > 0
                    && std::abs(pose(multi.host.current.state.hostState).angle) > 0
                    && bool(multi.host.current.state.support) == ground,
                "multi-axis phase moves and faces after releasing profile and recipe");

        Fixture f(ground);
        select(f);
        const auto built = f.build();
        require(built.status == MovementStatus::ready && built.preference.velocity
                    && built.preference.velocity->x > 0,
                "keyless input selects the profile recipe through physical admission");
        f.configuration.reset();
        f.builder = NavigationBuilder{};
        f.tick(ExecutionEvent::began);
        f.tick(ExecutionEvent::advanced);
        f.tick(ExecutionEvent::completed);
        require(f.execution->arrival() && !f.host.current.owner
                    && f.host.current.state.position.x > 0
                    && bool(f.host.current.state.support) == ground,
                "prepared movement survives closed profile/recipe until observed arrival");

        Fixture continuation(ground);
        select(continuation);
        retainLocalPhase(continuation);
        const auto confirmed = continuation.host.current;
        const auto before = continuation.work.used();
        seekDirect(continuation, ground ? Vec3{0, 0, 1} : Vec3{0, 1, 0});
        continuation.composition.linear.reset();
        const auto next = continueLocal(continuation, confirmed);
        require(next.preparation.status == MovementStatus::ready && next.proposal.command
                    && next.proposal.command->execution() == grant
                    && continuation.work.used() > before,
                "fresh target uses retained recipe and remaining grant under the same authority");
        continuation.configuration.reset();
        continuation.settle(*next.proposal.command, ExecutionEvent::began);
        continuation.tick(ExecutionEvent::advanced);
        continuation.tick(ExecutionEvent::completed);
        require(continuation.execution->arrival() && !continuation.host.current.owner
                    && continuation.host.current.time == confirmed.time + .5,
                "continued physical phase completes after closing its configuration");

        Fixture conflict(ground);
        select(conflict);
        retainLocalPhase(conflict);
        conflict.composition.linear = steeringAlgorithms::arrive;
        const auto resolutions = conflict.host.resolutions;
        const auto refused = continueLocal(conflict, conflict.host.current);
        require(refused.preparation.status == MovementStatus::invalidInput
                    && !refused.proposal.command && conflict.host.resolutions == resolutions
                    && conflict.host.current.owner == grant,
                "conflicting continuation never starts another endpoint or releases authority");
        checkBoundaryStop(conflict);
    }
}

SteeringConfiguration standaloneConfiguration(Fixture& f, bool detach = true) {
    const auto& values = f.configuration->values();
    SteeringConfiguration result{f.configuration->provenance().effective,
                                 values.checks,
                                 values.execution,
                                 *values.steering,
                                 values.steeringChoice,
                                 values.steeringAvoidance};
    if (detach) {
        f.builder = NavigationBuilder{};
        f.builder.body(f.host.current.body, f.host);
        f.configuration.reset();
    }
    return result;
}
SteeringExecutionBuild buildStandalone(Fixture& f,
                                       const SteeringConfiguration& config,
                                       std::optional<SourceRevision> boundary = {}) {
    return f.builder.buildSteeringExecution(f.execution,
                                            config,
                                            f.host,
                                            f.model,
                                            f.registry,
                                            f.programRequest ? *f.programRequest
                                                             : SteeringRequest{f.composition},
                                            f.host.current,
                                            .5,
                                            grant,
                                            f.work,
                                            f.memory,
                                            nullptr,
                                            boundary);
}
void standaloneMotion(bool ground) {
    Fixture f(ground);
    const auto config = standaloneConfiguration(f);
    const auto before = f.host.current;
    require(!f.configuration && buildStandalone(f, config).status == MovementStatus::ready,
            "local execution needs no route or profile snapshot");
    require(f.host.current.body.value == before.body.value && f.host.current.source == before.source
                && f.host.current.version == before.version && f.host.current.time == before.time
                && f.host.current.state == before.state && !f.host.current.owner,
            "preparation has no effects before explicit receipt");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    require(!f.host.current.owner && f.host.current.time == before.time + .5
                && bool(f.host.current.state.support) == ground
                && f.host.current.state != before.state,
            "same physical owner realizes ground/volume local settings");
}
void standaloneContracts() {
    Fixture mixed;
    const auto input = standaloneConfiguration(mixed, false);
    require(buildStandalone(mixed, input).status == MovementStatus::invalidSettings
                && !mixed.execution && mixed.host.resolutions == 0,
            "local input cannot bypass a configured profile or its movement selection");
    for (unsigned kind = 0; kind < 3; ++kind) {
        Fixture f;
        auto config = standaloneConfiguration(f);
        if (kind == 0)
            config.revision = {};
        if (kind == 1)
            config.execution.maximumStep = 0;
        if (kind == 2)
            config.checks.velocityTolerance = -1;
        require(buildStandalone(f, config).status == MovementStatus::invalidSettings && !f.execution
                    && f.host.resolutions == 0,
                "invalid physical settings fail before endpoint acquisition");
    }
    Fixture blocked;
    seekDirect(blocked);
    const auto config = standaloneConfiguration(blocked);
    blocked.host.wall = .99;
    require(buildStandalone(blocked, config).status == MovementStatus::refused && !blocked.execution
                && !blocked.host.current.owner,
            "standalone preparation still checks the full body sweep");
}
void standaloneResources() {
    Fixture measured;
    const auto config = standaloneConfiguration(measured);
    require(buildStandalone(measured, config).status == MovementStatus::ready,
            "local resource baseline");
    const auto used = measured.work.used();
    for (bool exact : {true, false}) {
        Fixture f;
        const auto values = standaloneConfiguration(f);
        WorkBudget work(used - (exact ? 0 : 1));
        const auto built = f.builder.buildSteeringExecution(f.execution,
                                                            values,
                                                            f.host,
                                                            f.model,
                                                            f.registry,
                                                            f.composition,
                                                            f.host.current,
                                                            .5,
                                                            grant,
                                                            work,
                                                            f.memory);
        require(built.status == (exact ? MovementStatus::ready : MovementStatus::workLimit)
                    && bool(f.execution) == exact && !f.host.current.owner,
                "local work is exact, cumulative and never silently renewed");
    }
}
void standaloneContinuation() {
    {
        Fixture refused;
        seekDirect(refused);
        const auto settings = standaloneConfiguration(refused);
        refused.host.authorizedBoundary = boundaryPermit;
        refused.host.ignoreInvalidSample = true;
        const auto rejected = buildStandalone(refused, settings, boundaryPermit);
        require(rejected.status == MovementStatus::invalidInput && refused.host.sweeps > 0
                    && refused.host.boundaryChecks == 0 && !refused.execution
                    && !refused.host.current.owner,
                "a failed body sample prevents a boundary check and authority publication");
    }
    Fixture f;
    seekDirect(f);
    const auto config = standaloneConfiguration(f);
    f.host.authorizedBoundary = boundaryPermit;
    require(buildStandalone(f, config, boundaryPermit).status == MovementStatus::ready
                && f.host.boundaryChecks == 1,
            "local retained opening");
    f.tick(ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::advanced);
    require(f.execution->steeringFrontier() && f.host.current.owner == grant,
            "local boundary retains the original authority");
    const auto result = f.builder.continueSteeringExecution(
        *f.execution, config, f.host, f.model, f.registry, f.composition, f.host.current, .5);
    require(result.preparation.status == MovementStatus::ready && result.proposal.command,
            "local continuation prepares under the original work and authority");
    auto command = *result.proposal.command;
    const auto unknown = f.execution->acknowledge(
        {grant, command.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    const auto spent = f.work.used();
    const auto waiting = f.builder.continueSteeringExecution(
        *f.execution, config, f.host, f.model, f.registry, f.composition, f.host.current, .5);
    require(unknown.report.authority == ExecutionAuthority::unknown && !waiting.proposal.command
                && waiting.proposal.update.event == ExecutionEvent::awaitingReceipt
                && f.work.used() == spent,
            "unknown local transition receipt cannot create a replacement authority or grant");
    f.settle(command, ExecutionEvent::began);
    f.tick(ExecutionEvent::advanced);
    f.tick(ExecutionEvent::completed);
    require(!f.host.current.owner && f.execution->report().movementIndex == 1,
            "the same execution releases after its confirmed second phase");
}

}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "choose one contract category");
        const std::string_view category(argv[1]);
        if (category == "standalone-ground")
            standaloneMotion(true);
        else if (category == "standalone-volume")
            standaloneMotion(false);
        else if (category == "standalone-contracts")
            standaloneContracts();
        else if (category == "standalone-resources")
            standaloneResources();
        else if (category == "standalone-continuation")
            standaloneContinuation();
        else if (category == "owned-program") {
            ownedProgram(false);
            ownedProgram(true);
        } else if (category == "distance-ground")
            pursuitToFollowing(true, false);
        else if (category == "distance-volume")
            pursuitToFollowing(false, false);
        else if (category == "distance-stale") {
            pursuitToFollowing(true, true);
            pursuitToFollowing(false, true);
        } else if (category == "configured-recipe")
            configuredRecipe();
        else if (category == "ground") {
            drive(true);
            anchorMotion(true);
            guardMotion(true);
        } else if (category == "volume") {
            drive(false);
            anchorMotion(false);
            guardMotion(false);
        } else if (category == "sweep") {
            sweep();
            anchorGuardRefusals();
        } else if (category == "authority")
            authority();
        else if (category == "conditional-ground")
            drive(true, true);
        else if (category == "conditional-volume")
            drive(false, true);
        else if (category == "conditional-obstacle")
            sweep(true);
        else if (category == "guarded-phase") {
            drive(true, true, true);
            drive(false, true, true);
            sweep(true, true);
        } else if (category == "conditional-stop")
            authority(true);
        else if (category == "resources")
            resources();
        else if (category == "guided-ground")
            guided(true);
        else if (category == "guided-volume")
            guided(false);
        else if (category == "guided-sweep")
            guidedSweep();
        else if (category == "guided-junctions")
            guidedJunctions();
        else if (category == "guided-observation")
            guidedObservation();
        else if (category == "relative-pose-ground")
            drivePose(true);
        else if (category == "relative-pose-volume") {
            drivePose(false);
            drivePose(false, obliqueAxis);
        } else if (category == "relative-pose-refusals")
            poseRefusals();
        else if (category == "attitude-align")
            alignAttitudeMotion();
        else if (category == "attitude-match")
            matchAttitudeMotion();
        else if (category == "attitude-refusals")
            attitudeRefusals();
        else if (category == "facing-radial-motion")
            facingRadialMotion();
        else if (category == "facing-independent-motion")
            facingIndependentMotion();
        else if (category == "facing-motion-refusals")
            facingMotionRefusals();
        else if (category == "orbit-ground")
            orbitMotion(true);
        else if (category == "orbit-volume")
            orbitMotion(false);
        else if (category == "orbit-refusals")
            orbitRefusals();
        else if (category == "spiral-ground")
            spiralMotion(true);
        else if (category == "spiral-volume")
            spiralMotion(false);
        else if (category == "spiral-refusals")
            spiralRefusals();
        else if (category == "ellipse-ground")
            ellipseMotion(true);
        else if (category == "ellipse-volume")
            ellipseMotion(false);
        else if (category == "ellipse-refusals")
            ellipseRefusals();
        else if (category == "moving-orbit-ground")
            movingOrbitMotion(true);
        else if (category == "moving-orbit-volume")
            movingOrbitMotion(false);
        else if (category == "moving-orbit-refusals")
            movingOrbitRefusals();
        else if (category == "interception-ground")
            interceptionMotion(true);
        else if (category == "interception-volume")
            interceptionMotion(false);
        else if (category == "interception-refusals")
            interceptionRefusals();
        else if (category == "lead-ground")
            leadMotion(true);
        else if (category == "lead-volume")
            leadMotion(false);
        else if (category == "lead-refusals")
            leadRefusals();
        else if (category == "rendezvous-ground")
            rendezvousMotion(true);
        else if (category == "rendezvous-volume")
            rendezvousMotion(false);
        else if (category == "rendezvous-refusals")
            rendezvousRefusals();
        else if (category == "spring-ground")
            springMotion(true);
        else if (category == "spring-volume")
            springMotion(false);
        else if (category == "spring-refusals")
            springRefusals();
        else if (category == "follow-offset-ground")
            offsetCourses(true);
        else if (category == "follow-offset-volume")
            offsetCourses(false);
        else if (category == "follow-offset-refusals")
            followOffsetRefusals();
        else if (category == "trail-ground")
            trailMotion(true);
        else if (category == "trail-volume")
            trailMotion(false);
        else if (category == "trail-refusals")
            trailRefusals();
        else if (category == "plane-realization")
            planeRealization();
        else if (category == "plane-capability")
            planeCapability();
        else if (category == "drive-realization")
            driveRealization();
        else if (category == "drive-constraint")
            driveConstraint();
        else if (category == "acceleration-realization")
            accelerationRealization();
        else if (category == "acceleration-constraint")
            accelerationConstraint();
        else if (category == "brake-realization")
            brakeRealization();
        else if (category == "brake-constraint")
            brakeConstraint();
        else if (category == "coast-realization")
            coastRealization();
        else if (category == "coast-contracts")
            coastContracts();
        else if (category == "coast-coverage")
            coastCoverage();
        else if (category == "speed-limit-realization")
            speedLimitRealization();
        else if (category == "speed-limit-passive")
            speedLimitPassive();
        else if (category == "speed-limit-avoidance")
            speedLimitAvoidance();
        else if (category == "speed-limit-refusals")
            speedLimitRefusals();
        else if (category == "vertical-rate-realization")
            verticalRateRealization();
        else if (category == "vertical-datum-realization")
            verticalDatumRealization();
        else if (category == "vertical-refusals")
            verticalRefusals();
        else if (category == "region-realization")
            regionRealization();
        else if (category == "region-refusals")
            regionRefusals();
        else if (category == "direct-avoidance-ground")
            directAvoidance(true);
        else if (category == "direct-avoidance-volume")
            directAvoidance(false);
        else if (category == "direct-avoidance-refusals")
            directAvoidanceRefusals();
        else if (category == "direct-avoidance-permit")
            directAvoidancePermit();
        else if (category == "direct-avoidance-configuration")
            directAvoidanceConfiguration();
        else if (category == "planar-avoidance")
            planarAvoidance();
        else if (category == "planar-endpoint")
            planarEndpoint();
        else if (category == "reachable-ground")
            reachableAvoidance(true);
        else if (category == "reachable-volume")
            reachableAvoidance(false);
        else if (category == "reachable-endpoint")
            reachableEndpoint();
        else if (category == "continuation-ground")
            driveContinuation(true);
        else if (category == "continuation-volume")
            driveContinuation(false);
        else if (category == "continuation-refusals")
            continuationRefusals();
        else if (category == "continuation-receipts")
            continuationReceipts();
        else if (category == "continuation-permits") {
            continuationPermits();
            directAvoidancePermit(true);
        } else
            require(false, "unknown contract category");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
