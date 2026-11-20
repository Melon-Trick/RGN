// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include "support/tracking_resource.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <stdexcept>

namespace {
using namespace rgn;
constexpr SourceRevision frame{31, 1}, source{32, 1}, grant{33, 1}, guideRevision{34, 1};
constexpr Vec3 radial{1, 0, 0};
constexpr double interval = .5, tick = .25, error = 2e-7;

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Angular {
    float angle, speed;
};
Angular decode(std::uint64_t value) {
    return std::bit_cast<Angular>(value);
}
std::uint64_t encode(double angle, double speed) {
    return std::bit_cast<std::uint64_t>(
        Angular{static_cast<float>(angle), static_cast<float>(speed)});
}

template <class T>
struct Cubic {
    T point, rate, quadratic, cubic;
    Cubic(T a, T v, T b, T w, double duration)
        : point(a), rate(v), quadratic(((b - a) * (3 / duration) - v * 2 - w) / duration),
          cubic(((a - b) * (2 / duration) + v + w) / (duration * duration)) {}
    T position(double t) const {
        return point + (rate + (quadratic + cubic * t) * t) * t;
    }
    T velocity(double t) const {
        return rate + (quadratic * 2 + cubic * (3 * t)) * t;
    }
    T acceleration(double t) const {
        return quadratic * 2 + cubic * (6 * t);
    }
    template <class Norm>
    double speedBound(double duration, Norm norm) const {
        // Convex hull of the three derivative Bezier controls.
        return std::max({norm(rate), norm(rate + quadratic * duration), norm(velocity(duration))});
    }
};
Cubic<Vec3> translation(const MovementRequest& r) {
    return {r.initial.position,
            r.initial.velocity,
            r.terminal.position,
            r.terminal.velocity,
            r.duration};
}
Cubic<double> orientation(const MovementRequest& r) {
    const auto a = decode(r.initial.hostState);
    const auto b = decode(r.terminal.hostState);
    return {a.angle, a.speed, b.angle, b.speed, r.duration};
}
class BodyModel final : public MovementModel {
public:
    SourceRevision revision() const noexcept override {
        return {35, 1};
    }
    MovementPrediction predict(const MovementRequest& r, Vec3, WorkContext&) const override {
        if (r.initial.support != r.terminal.support)
            return {MovementStatus::unsupported, MovementRefusal::support, {}};
        return {MovementStatus::ready,
                MovementRefusal::none,
                {{},
                 {},
                 1,
                 0,
                 r.initial.support ? MovementContact::continuousSupport
                                   : MovementContact::endpointSupport}};
    }
    MovementSampleResult sample(const MovementCandidate& c, double t, WorkContext&) const override {
        const auto& r = c.request();
        const auto linear = translation(r);
        const auto angular = orientation(r);
        const auto pose = t == r.duration ? r.terminal.hostState
                                          : encode(angular.position(t), angular.velocity(t));
        return {MovementStatus::ready,
                {linear.position(t), linear.velocity(t), linear.acceleration(t), pose}};
    }
    MovementBoundsResult
    bounds(const MovementCandidate& c, double a, double b, WorkContext&) const override {
        const auto linear = translation(c.request());
        const auto start = linear.position(a);
        const auto end = linear.position(b);
        // The four Bezier controls of the restricted interval bound the
        // reference position for the entire interval in O(1) work and space.
        const auto first = linear.velocity(a) * ((b - a) / 3) + start;
        const auto last = end - linear.velocity(b) * ((b - a) / 3);
        return {MovementStatus::ready,
                Aabb::fromCorners({std::min({start.x, first.x, last.x, end.x}),
                                   std::min({start.y, first.y, last.y, end.y}),
                                   std::min({start.z, first.z, last.z, end.z})},
                                  {std::max({start.x, first.x, last.x, end.x}),
                                   std::max({start.y, first.y, last.y, end.y}),
                                   std::max({start.z, first.z, last.z, end.z})})};
    }
};

class OrbitHost final : public SteeringFollowingWorld, public MovementCommandTarget {
public:
    explicit OrbitHost(bool ground)
        : normal(ground ? Vec3{0, 1, 0} : Vec3{0, 0, 1}), center(ground ? Vec3{} : Vec3{2, 3, 5}),
          current{
              {4},
              source,
              1,
              8,
              {{}, {}, ground ? std::optional{MovementSupport{1}} : std::nullopt, encode(.36, 0)},
              {}} {}
    Vec3 basis(double angle) const {
        return radial * std::cos(angle) + cross(normal, radial) * std::sin(angle);
    }
    SourceRevision revision() const noexcept override {
        return source;
    }
    SourceRevision steeringFrame() const noexcept override {
        return activeFrame;
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementPoseSample samplePose(SourceRevision model,
                                  const MovementRequest& request,
                                  double elapsed,
                                  WorkContext& work) override {
        require(model == SourceRevision{35, 1} && request.body.value == current.body.value,
                "body pose identity");
        if (!work.work.consume(1))
            return {MovementStatus::workLimit, {}};
        ++poseSamples;
        const auto angular = orientation(request);
        return {MovementStatus::ready,
                elapsed == request.duration
                    ? request.terminal.hostState
                    : encode(angular.position(elapsed), angular.velocity(elapsed))};
    }
    PathSteeringObservationResult observeSteering(const MovementObservation& o,
                                                  WorkContext& work) override {
        ++observations;
        require(o.state == current.state && o.version == current.version, "observe physical state");
        const auto angle = decode(o.state.hostState);
        const auto motion =
            expireAt == observations
                ? std::optional{SteeringTargetMotion{{}, frame, {39, 1}, o.time - 1, o.time - tick}}
                : std::nullopt;
        std::optional<SteeringDisplacementPrediction> forecast;
        if (!previewPath.empty()) {
            if (!work.work.consume(1))
                return {MovementStatus::workLimit, {}};
            require(observations < previewPath.size(), "bounded preview has a next state");
            const MovementRequest preview{o.state, previewPath[observations], o.body, interval};
            forecast = SteeringDisplacementPrediction{
                translation(preview).position(previewHorizon) - o.state.position,
                previewHorizon,
                {activeFrame, o.time - (stalePreviewAt == observations ? tick : 0)}};
        }
        return {MovementStatus::ready,
                PathSteeringObservation{
                    o.body,
                    source,
                    o.version - (staleAt == observations),
                    {basis(angle.angle) * -1, normal * angle.speed, {activeFrame, o.time}},
                    center,
                    motion,
                    forecast,
                    facingTarget}};
    }
    MovementEndpointResult resolveSteering(const SteeringLocomotionInput& input,
                                           WorkContext& work) override {
        ++resolutions;
        if (allocate) {
            try {
                (void)work.memory.allocate(8192);
            } catch (const std::bad_alloc&) {
                // The owner checks the quota even if the host catches it.
            }
        }
        require(input.guideEndpoint && input.angularVelocity && input.facing,
                "angular steering is resolved with the fixed guide endpoint");
        if (resolutions == 1 && input.velocity && maximumFirstTrialSpeed
            && input.velocity->length() > *maximumFirstTrialSpeed)
            return {MovementStatus::refused, MovementRefusal::velocity, {}};
        auto endpoint = *input.guideEndpoint;
        const auto a = decode(input.observation.state.hostState);
        const auto w = dot(*input.angularVelocity, normal);
        if (resolutions == 1)
            firstRequestedAngularSpeed = w;
        require((*input.angularVelocity - normal * w).length() < error, "angular frame");
        if (input.velocity)
            endpoint.velocity = *input.velocity;
        endpoint.hostState = encode(a.angle + (a.speed + w) * input.duration / 2, w);
        return {MovementStatus::ready, MovementRefusal::none, endpoint};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& work) override {
        return geometry(candidate, trajectory, work);
    }
    MovementBodyCheck validateSteering(const SteeringLocomotionInput& input,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       WorkContext& work) override {
        ++sweeps;
        const auto& request = candidate.request();
        require(input.guideEndpoint && request.terminal.position == input.guideEndpoint->position
                    && request.terminal.support == input.guideEndpoint->support
                    && request.initial == current.state,
                "steering check is bound to the guide");
        const auto angular = orientation(request);
        const auto linear = translation(request);
        if (input.angularVelocity
            && (!input.facing || (input.facing->forward + basis(angular.point)).length() > error
                || (input.facing->angularVelocity - normal * angular.rate).length() > error
                || (*input.angularVelocity - normal * angular.velocity(request.duration)).length()
                       > error))
            return check(MovementStatus::refused, MovementRefusal::capability);
        if (std::max(linear.acceleration(0).length(),
                     linear.acceleration(request.duration).length())
                > input.limits.maximumAcceleration
            || std::max(std::abs(angular.acceleration(0)),
                        std::abs(angular.acceleration(request.duration)))
                   > input.limits.facing->maximumAngularAcceleration)
            return check(MovementStatus::refused, MovementRefusal::acceleration);
        if (linear.speedBound(request.duration, [](Vec3 v) { return v.length(); })
                > input.limits.maximumSpeed
            || angular.speedBound(request.duration, [](double w) { return std::abs(w); })
                   > input.limits.facing->maximumAngularSpeed)
            return check(MovementStatus::refused, MovementRefusal::velocity);
        return geometry(candidate, trajectory, work);
    }
    MovementObservation observe(MovementBody, WorkContext&) override {
        return current;
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext&) override {
        if (receipt && receipt->sequence == command.sequence() && receipt->execution == grant)
            return *receipt;
        const auto& r = command.candidate().request();
        require(command.execution() == grant && command.before().owner == current.owner
                    && command.before().version == current.version
                    && command.before().source == source && command.before().state == current.state
                    && command.candidate().sourceRevision() == source
                    && command.candidate().modelRevision() == command.model()->revision(),
                "physical version and owner");
        if (command.kind() == MovementCommandKind::begin
            || command.kind() == MovementCommandKind::transition) {
            require(r.initial == current.state, "actual state starts each phase");
            if (command.kind() == MovementCommandKind::begin)
                require(!current.owner, "acquire only once");
            else
                require(current.owner == grant, "transitions retain the same grant");
            current.owner = grant;
            angle_ = decode(current.state.hostState).angle;
            angularSpeed_ = decode(current.state.hostState).speed;
        } else if (command.kind() == MovementCommandKind::advance) {
            require(current.owner == grant, "advance under grant");
            const auto linear = translation(r);
            const auto angular = orientation(r);
            const auto t = command.begin();
            const auto dt = command.end() - t;
            // Integrate the fixture's affine acceleration independently from
            // the model sampler. Never copy an endpoint into physical state.
            current.state.position = current.state.position + current.state.velocity * dt
                                     + linear.acceleration(t) * (dt * dt / 2)
                                     + linear.cubic * (dt * dt * dt);
            current.state.velocity =
                current.state.velocity + linear.acceleration(t) * dt + linear.cubic * (3 * dt * dt);
            angle_ += angularSpeed_ * dt + angular.acceleration(t) * (dt * dt / 2)
                      + angular.cubic * (dt * dt * dt);
            angularSpeed_ += angular.acceleration(t) * dt + angular.cubic * (3 * dt * dt);
            // Numerically indistinguishable signed zeros have one host ID.
            if (std::abs(angularSpeed_) < 1e-12)
                angularSpeed_ = 0;
            current.state.hostState = encode(angle_, angularSpeed_);
            current.time += dt;
            if (command.final())
                current.owner.reset();
        } else {
            current.state.velocity = {};
            current.state.hostState = encode(angle_, 0);
            current.owner.reset();
        }
        ++current.version;
        receipt = ExecutionReceipt{grant,
                                   command.sequence(),
                                   ExecutionReceiptStatus::applied,
                                   {},
                                   current,
                                   command.coordination()};
        return *receipt;
    }
    ExecutionReceipt reconcile(SourceRevision id, std::uint64_t sequence, WorkContext&) override {
        if (receipt && id == receipt->execution && sequence == receipt->sequence)
            return *receipt;
        return {id, sequence, ExecutionReceiptStatus::unknown, {}, {}};
    }

    Vec3 normal, center;
    MovementObservation current;
    SourceRevision activeFrame{frame};
    std::span<const MovementState> previewPath;
    std::optional<PathSteeringTargetObservation> facingTarget;
    std::optional<double> maximumFirstTrialSpeed;
    double previewHorizon{.375}, firstRequestedAngularSpeed{};
    unsigned stalePreviewAt{};
    double obstacleRadius{};
    unsigned observations{}, resolutions{}, sweeps{}, staleAt{}, expireAt{}, poseSamples{};
    bool allocate{};
    std::optional<ExecutionReceipt> receipt;

private:
    double angle_{}, angularSpeed_{};
    static MovementBodyCheck check(MovementStatus status, MovementRefusal refusal) {
        return {status, refusal, MovementCoverage::wholeMovement, source};
    }
    MovementBodyCheck geometry(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& work) const {
        const auto& r = candidate.request();
        const auto bounds = trajectory.bounds(0, r.duration);
        if (bounds.status != MovementStatus::ready)
            return check(bounds.status, MovementRefusal::none);
        if (r.initial.support
            && (bounds.bounds->minimum().y != 0 || bounds.bounds->maximum().y != 0))
            return check(MovementStatus::refused, MovementRefusal::support);
        if (obstacleRadius == 0)
            return check(MovementStatus::ready, MovementRefusal::none);
        const auto linear = translation(r);
        const auto angular = orientation(r);
        const auto speed = linear.speedBound(r.duration, [](Vec3 v) { return v.length(); })
                           + angular.speedBound(r.duration, [](double w) { return std::abs(w); });
        // Distance from the unit rod to the obstacle center is Lipschitz with
        // the maximum speed of its points. A midpoint and that bound certify
        // an entire interval. Depth D gives O(D) stack and O(2^D) work before
        // work-budget pruning; unresolved intervals never succeed.
        const auto inspect =
            [&](auto&& self, double a, double b, unsigned depth) -> MovementStatus {
            if (!work.work.consume(1))
                return MovementStatus::workLimit;
            const auto mid = std::midpoint(a, b);
            const auto tail = linear.position(mid) - center;
            const auto direction = basis(angular.position(mid));
            const auto distance =
                (tail - direction * std::clamp(dot(tail, direction), 0., 1.)).length();
            if (distance <= obstacleRadius)
                return MovementStatus::refused;
            if (distance - speed * ((b - a) / 2) > obstacleRadius)
                return MovementStatus::ready;
            if (!depth)
                return MovementStatus::unsupported;
            const auto first = self(self, a, mid, depth - 1);
            return first == MovementStatus::ready ? self(self, mid, b, depth - 1) : first;
        };
        const auto status = inspect(inspect, 0, r.duration, 16);
        return check(status,
                     status == MovementStatus::refused ? MovementRefusal::collision
                                                       : MovementRefusal::none);
    }
};

struct Fixture {
    explicit Fixture(bool ground = true, bool obstacle = false, bool direct = true)
        : world(std::make_shared<OrbitHost>(ground)), host(*world) {
        if (obstacle) {
            host.current.state.hostState = encode(-.55, 0);
            host.obstacleRadius = 3.10;
        }
        const std::array radii =
            obstacle ? std::array{4.4, 4.4, 4.4, 4.0, 4.4} : std::array{4.18, 4.10, 4.04, 4.0, 4.0};
        for (std::size_t i = 0; i < states.size(); ++i) {
            states[i] = host.current.state;
            const auto angle = .18 * double(i);
            states[i].position = host.center + host.basis(angle) * radii[i];
            states[i].velocity = cross(host.normal, host.basis(angle)) * 1.44;
        }
        host.current.state = states.front();
        if (!direct)
            return;
        std::array<MovementPhase, 4> phases;
        for (std::size_t i = 0; i < phases.size(); ++i)
            phases[i] = {models.front(), {}, interval, states[i + 1]};
        auto prepared = MovementSequenceBuilder()
                            .phases(phases)
                            .checks(checks)
                            .limits({phases.size(), 8192, 8192})
                            .prepare({states.front(), states.back(), host.current.body},
                                     host,
                                     nullptr,
                                     guideRevision,
                                     work,
                                     memory);
        require(prepared.status == MovementStatus::ready && prepared.sequence,
                "physical arc guide");
        guide = std::move(prepared.sequence);
    }
    PathFollowingBuild build(std::span<const std::size_t> fences = {},
                             bool lowMemory = false,
                             std::string_view facingKey = steeringAlgorithms::faceTarget,
                             std::size_t retained = 8192) {
        const PathFollowingSettings settings{"", 0, 1, 0, 1, 1, 1, 64, lowMemory ? 0U : 4096U, {}};
        const NavigationSettings common{"rgn.astar",
                                        {1, 1, 1},
                                        checks,
                                        {4, 8192, 8192},
                                        executionSettings,
                                        0,
                                        {},
                                        steering,
                                        {},
                                        {}};
        const auto configured = NavigationConfigurationBuilder()
                                    .common(common, {36, 1})
                                    .requestPolicy({})
                                    .resolve({36, 2}, 32);
        require(configured.configuration.has_value(), "resolve steering profile");
        return PathFollowingBuilder()
            .settings(settings)
            .permissions({{37, 1}, guideRevision, models, fences})
            .checks(checks)
            .steering(registry, *configured.configuration->values().steering)
            .oriented(host,
                      {steeringAlgorithms::maintainRange,
                       steeringAlgorithms::strafe,
                       facingKey,
                       host.normal,
                       host.normal,
                       {}})
            .build(*guide, host, {38, 1}, retained, work, memory);
    }
    void install(const PathFollowingBuild& policy) {
        require(policy.status == MovementStatus::ready && policy.policy,
                "oriented following builder");
        execution.emplace(std::move(guide),
                          host,
                          nullptr,
                          executionSettings,
                          checks,
                          grant,
                          work,
                          memory,
                          policy.policy);
    }
    void step(ExecutionEvent event) {
        const auto proposal = execution->propose(host.current, tick);
        if (!proposal.command)
            std::fprintf(stderr,
                         "phase=%zu issue=%d movement=%d refusal=%d\n",
                         proposal.update.report.movementIndex,
                         static_cast<int>(proposal.update.report.problem.issue),
                         static_cast<int>(proposal.update.report.problem.movement),
                         static_cast<int>(proposal.update.report.problem.refusal));
        require(proposal.command.has_value(), "publish physically checked command");
        const auto applied = host.submit(*proposal.command, physical);
        const auto acknowledged = execution->acknowledge(applied);
        require(acknowledged.event == event, "physical execution event");
    }
    void phase(bool final = false) {
        step(ExecutionEvent::began);
        step(ExecutionEvent::advanced);
        step(final ? ExecutionEvent::completed : ExecutionEvent::advanced);
    }
    std::shared_ptr<OrbitHost> world;
    OrbitHost& host;
    MovementChecks checks{8192, error, error};
    MovementExecutionSettings executionSettings{error, error, 0, tick, 8192};
    SteeringSettings steering{4,
                              32,
                              0,
                              1,
                              3,
                              0,
                              {},
                              {},
                              SteeringRangeSettings{3, 4, 5, .75},
                              SteeringTangentialSettings{-1.44},
                              SteeringFacingSettings{.6, 4, 12}};
    WorkBudget work{50000}, physicalWork{128};
    rgn_tests::TrackingResource memory;
    WorkContext physical{physicalWork, memory};
    std::shared_ptr<const SteeringRegistry> registry = std::make_shared<SteeringRegistry>();
    std::array<std::shared_ptr<const MovementModel>, 1> models{std::make_shared<BodyModel>()};
    std::array<MovementState, 5> states{};
    std::unique_ptr<MovementSequence> guide;
    std::optional<MovementExecution> execution;
};

template <class Route>
void verifyArc(Route& f, bool velocityFacing = false) {
    double maximumRadiusError{}, maximumFacingError{};
    bool changedHeading{};
    for (std::size_t i = 0; i < f.states.size() - 1; ++i) {
        f.step(ExecutionEvent::began);
        for (unsigned j = 0; j < 2; ++j) {
            const bool final = i + 2 == f.states.size() && j == 1;
            f.step(final ? ExecutionEvent::completed : ExecutionEvent::advanced);
            const auto offset = f.host.current.state.position - f.host.center;
            const auto direction =
                velocityFacing ? *f.host.current.state.velocity.unit() * -1 : *offset.unit();
            const auto heading = f.host.basis(decode(f.host.current.state.hostState).angle);
            changedHeading = changedHeading
                             || std::abs(decode(f.host.current.state.hostState).angle
                                         - decode(f.states.front().hostState).angle)
                                    > .03;
            maximumRadiusError = std::max(maximumRadiusError, std::abs(offset.length() - 4));
            maximumFacingError = std::max(maximumFacingError,
                                          std::acos(std::clamp(dot(direction, heading), -1., 1.)));
            require(f.host.current.owner == (final ? std::nullopt : std::optional{grant}),
                    "one grant through all arc phases");
        }
        if (i == 0)
            require(dot(f.host.current.state.velocity, radial) < -.2,
                    "radial correction participates alongside the lateral velocity");
    }
    std::printf("arc radius_error=%.6f facing_error=%.6f work=%llu\n",
                maximumRadiusError,
                maximumFacingError,
                static_cast<unsigned long long>(f.work.used()));
    require(maximumRadiusError < .20 && maximumFacingError < (velocityFacing ? .70 : .48)
                && changedHeading
                && (f.host.current.state.position - f.states.front().position).length() > 2
                && f.host.current.state.hostState == f.states.back().hostState
                && f.host.observations == 3 && f.host.sweeps == 4,
            "physical arc keeps measured range, facing, and the final fence");
}

void arc(bool ground) {
    Fixture f(ground);
    f.install(f.build());
    verifyArc(f);
}

void collision() {
    Fixture f(true, true);
    f.install(f.build());
    f.phase();
    f.phase();
    const auto before = f.host.current;
    const auto rejected = f.execution->propose(before, tick);
    require(!rejected.command
                && rejected.update.report.problem.refusal == MovementRefusal::collision
                && rejected.update.report.authority == ExecutionAuthority::owned
                && f.host.current.version == before.version && f.host.current.state == before.state
                && f.host.sweeps == 3 && f.execution->report().movementIndex == 1,
            "third oriented sweep refuses before replacing the current movement");
    f.step(ExecutionEvent::interrupted);
    require(!f.host.current.owner, "release after the stop receipt");
}

void fences() {
    Fixture f;
    const std::array<std::size_t, 1> fixed{1};
    f.install(f.build(fixed));
    f.phase();
    require(f.host.current.state.hostState == f.states[1].hostState
                && (f.host.current.state.velocity - f.states[1].velocity).length() < error
                && f.host.observations == 0 && f.host.sweeps == 0 && f.host.current.owner == grant,
            "a semantic fence retains the planned pose and velocity");
    f.phase();
    require(f.host.observations == 1 && f.host.sweeps == 1
                && f.host.current.state.hostState != f.states[2].hostState,
            "the following ordinary junction can adjust orientation");
    f.execution->requestInterruption();
    f.step(ExecutionEvent::interrupted);
}

void observations() {
    Fixture stale;
    stale.host.staleAt = 3;
    stale.install(stale.build());
    stale.phase();
    stale.phase();
    const auto rejected = stale.execution->propose(stale.host.current, tick);
    require(!rejected.command && rejected.update.report.problem.movement == MovementStatus::stale
                && stale.host.resolutions == 2 && stale.host.sweeps == 2
                && stale.host.current.owner == grant,
            "an older target snapshot cannot enter endpoint resolution or replace ownership");
    stale.step(ExecutionEvent::interrupted);

    Fixture expired;
    expired.host.expireAt = 1;
    expired.install(expired.build());
    const auto oldTarget = expired.execution->propose(expired.host.current, tick);
    require(!oldTarget.command && oldTarget.update.report.problem.movement == MovementStatus::stale
                && expired.host.resolutions == 0,
            "a fresh pose cannot revive an expired target");

    Fixture quota;
    require(quota.build({}, false, steeringAlgorithms::seek).status == MovementStatus::unsupported,
            "a linear strategy cannot occupy the facing axis");
    require(quota.build({}, false, steeringAlgorithms::faceTarget, 0).status
                == MovementStatus::memoryLimit,
            "oriented policy storage shares the retained quota");
    quota.host.allocate = true;
    quota.install(quota.build({}, true));
    const auto exhausted = quota.execution->propose(quota.host.current, tick);
    require(!exhausted.command
                && exhausted.update.report.problem.movement == MovementStatus::memoryLimit
                && quota.host.sweeps == 0 && !quota.host.current.owner,
            "swallowed scratch exhaustion prevents oriented admission");
}

class ArcSource final : public MovementSource {
public:
    ArcSource(const Fixture& fixture)
        : states_(fixture.states), model_(fixture.models.front()),
          body_(fixture.host.current.body) {}
    SourceRevision revision() const noexcept override {
        return {41, 1};
    }
    MovementNodeResult state(SearchState id, WorkContext& work) override {
        if (!work.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= states_.size())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, states_[id.value]};
    }
    MovementLookup describe(SearchAction action, WorkContext& work) override {
        if (!work.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        const auto i = action.value;
        if (i >= states_.size() - 1)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                MovementTransition{
                    {i}, {i + 1}, action, model_, {states_[i], states_[i + 1], body_, interval}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& sink, WorkContext& work) override {
        return id.value < states_.size() - 1 ? offer({id.value}, sink, work)
                                             : SearchSourceStatus::ready;
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& sink, WorkContext& work) override {
        return id.value ? offer({id.value - 1}, sink, work) : SearchSourceStatus::ready;
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value < states_.size()};
    }

private:
    SearchSourceStatus offer(SearchAction action, MovementTransitionSink& sink, WorkContext& work) {
        const auto edge = describe(action, work);
        if (edge.transition)
            sink.offer(*edge.transition);
        return edge.status;
    }
    std::array<MovementState, 5> states_;
    std::shared_ptr<const MovementModel> model_;
    MovementBody body_;
};

class PlanningWorld final : public MovementWorld {
public:
    explicit PlanningWorld(OrbitHost& host, bool poseAvailable = true)
        : host_(host), poseAvailable_(poseAvailable) {}
    SourceRevision revision() const noexcept override {
        return host_.revision();
    }
    Vec3 gravity() const noexcept override {
        return host_.gravity();
    }
    bool samplesPose() const noexcept override {
        return poseAvailable_;
    }
    MovementPoseSample samplePose(SourceRevision model,
                                  const MovementRequest& request,
                                  double elapsed,
                                  WorkContext& work) override {
        if (!poseAvailable_)
            return {MovementStatus::unsupported, {}};
        ++poseSamples;
        return host_.samplePose(model, request, elapsed, work);
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& work) override {
        ++validations;
        return host_.validate(candidate, trajectory, work);
    }
    unsigned validations{}, poseSamples{};

private:
    OrbitHost& host_;
    bool poseAvailable_;
};

constexpr NavigationResolutionLimits profileLimits{64, {0, 0, 0, 0}, 4, 8192};
constexpr SourceRevision effectiveProfile{44, 1};
NavigationSettings ownerSettings(const Fixture& f, bool persistent) {
    return {std::string(persistent ? searchAlgorithms::dStarLite : searchAlgorithms::aStar),
            {32, 64, 1 << 18},
            f.checks,
            {8, 1 << 16, 8192},
            f.executionSettings,
            8192,
            NavigationIncrementalResources{8192, 16},
            f.steering,
            {},
            {}};
}
NavigationFollowingSettings
orientedSettings(const Fixture& f, std::string_view facingKey, std::size_t policyBytes = 8192) {
    return {{"", 0, 1, 0, 1, 1, 1, 64, 4096, {}},
            {},
            policyBytes,
            PathSteeringAxes{steeringAlgorithms::maintainRange,
                             steeringAlgorithms::strafe,
                             facingKey,
                             f.host.normal,
                             f.host.normal,
                             {}}};
}

enum class FacingCase {
    target,
    velocity,
    pause,
    prediction,
    independent,
    independentCollision,
    adaptive,
    adaptiveCollision,
    adaptiveGuide
};
struct OwnerFixture : Fixture {
    explicit OwnerFixture(
        bool persistent,
        bool capable = true,
        std::size_t policyBytes = 8192,
        FacingCase facing = FacingCase::target,
        std::optional<std::size_t> maximumTerms = {},
        std::optional<PathAvoidanceSettings> avoidance = {},
        bool worldPose = false,
        bool capturedContext = false,
        std::optional<bool> ground = {},
        bool conditional = false,
        bool recipeFacing = false,
        std::string_view programFallback = steeringAlgorithms::matchAngularVelocity)
        : Fixture(ground.value_or(!persistent),
                  facing == FacingCase::independentCollision
                      || facing == FacingCase::adaptiveCollision,
                  false),
          snapshot(std::make_shared<PlanningWorld>(host)) {
        const bool automatic = facing == FacingCase::adaptiveGuide;
        const bool adaptive =
            automatic || facing == FacingCase::adaptive || facing == FacingCase::adaptiveCollision;
        const bool independent = adaptive || facing == FacingCase::independent
                                 || facing == FacingCase::independentCollision;
        if (maximumTerms)
            steering.maximumTerms = *maximumTerms;
        if (avoidance)
            checks.maximumBytes = 32768;
        if (!independent && facing != FacingCase::target) {
            for (auto& state : states)
                state.hostState = encode(facing == FacingCase::prediction ? -1.47 : -1.2, 0);
        }
        if (facing == FacingCase::prediction) {
            steering.prediction = SteeringPredictionSettings{interval};
            host.previewPath = states;
        }
        if (facing == FacingCase::pause) {
            states[0].position = {2, 0, 0};
            states[0].velocity = {0, 0, -2};
            states[1].position = states[0].position + states[0].velocity * (interval / 2);
            states[1].velocity = {};
            const Vec3 resumed{1, 0, -2};
            states[2].position = states[1].position + resumed * (interval / 2);
            states[2].velocity = resumed;
            for (std::size_t i = 3; i < states.size(); ++i) {
                states[i].position = states[i - 1].position + resumed * interval;
                states[i].velocity = resumed;
            }
            steering.facing->maximumAngularAcceleration = 24;
            // The final locked phase returns to the guide heading. Its
            // derivative control hull can exceed 4 even at finite rotation.
            steering.facing->maximumAngularSpeed = 5;
        }
        host.current.state = states.front();
        if (worldPose) {
            const auto support = host.current.state.support.has_value();
            const MovementDescription declaration{
                {100, 1000, 100, interval},
                MovementMetric::spatial,
                {0, 1, 0},
                support ? MovementContact::continuousSupport : MovementContact::endpointSupport,
                support ? EndpointSupport::required : EndpointSupport::forbidden,
                {},
                {},
                true};
            auto model = MovementBuilder(declaration).build({35, 1});
            require(bool(model.model), "world pose model");
            models.front() = std::move(model.model);
        }
        const auto common = ownerSettings(*this, persistent);
        const auto strategy = facing == FacingCase::prediction ? steeringAlgorithms::lookAhead
                              : independent || facing == FacingCase::target
                                  ? steeringAlgorithms::faceTarget
                                  : steeringAlgorithms::faceVelocity;
        std::string key(strategy);
        NavigationOverrides overrides{};
        overrides.following = orientedSettings(*this, key, policyBytes);
        if (independent)
            overrides.following->oriented->facingTarget = PathFacingTarget::independent;
        const std::array weights{.15, 0.};
        if (adaptive) {
            auto& following = *overrides.following;
            following.selection.strategy = steeringAlgorithms::seek;
            if (conditional) {
                const auto guards =
                    SteeringGuardBuilder({1, 1, 1, 4096}, work, memory)
                        .test(recipeFacing
                                  ? SteeringCondition{SteeringSupportCondition::any, 1.5}
                                  : SteeringCondition{SteeringSupportCondition::present, {}})
                        .build();
                SteeringRecipeBuilder first({128, 4096}, work, memory);
                SteeringRecipeBuilder last({128, 4096}, work, memory);
                first.linear(steeringAlgorithms::seek);
                if (!recipeFacing || programFallback.empty())
                    last.linear(steeringAlgorithms::seek);
                if (recipeFacing) {
                    first.facing(steeringAlgorithms::faceTarget);
                    if (!programFallback.empty())
                        last.facing(programFallback);
                }
                const auto recipe = first.build(*registry);
                const auto fallback = last.build(*registry);
                require(guards.guards && recipe.recipe && fallback.recipe,
                        "profile program recipes");
                const auto program = SteeringProgramBuilder(*guards.guards, {2, 4096}, work, memory)
                                         .when(*recipe.recipe)
                                         .otherwise(*fallback.recipe)
                                         .build();
                require(program.program.has_value(), "owned translation program");
                overrides.steeringChoice = *program.program;
                following.selection.strategy.clear();
                following.useSteeringProgram = true;
            }
            following.selection.lookAheadDistance = .25;
            following.selection.maximumLookAheadPhases = 1;
            if (automatic)
                following.selection.adaptive = AdaptiveFollowingSettings{.05, .12, 100};
            following.selection.maximumCandidates = weights.size();
            following.oriented->radial = {};
            following.oriented->tangential = {};
            following.oriented->tangentNormal.reset();
            following.weights = weights;
            following.selection.avoidance = avoidance;
            if (avoidance)
                following.selection.maximumScratchBytes = checks.maximumBytes;
            if (recipeFacing)
                following.oriented.reset();
        }
        if (facing == FacingCase::pause) {
            auto& axes = *overrides.following->oriented;
            axes.radial = {};
            axes.tangential = {};
            axes.tangentNormal.reset();
        }
        auto profile = NavigationConfigurationBuilder()
                           .common(common, {42, 1})
                           .profile(overrides, {43, 1})
                           .requestPolicy({})
                           .resolve(effectiveProfile, profileLimits, work, memory);
        require(profile.configuration.has_value(), "resolve the oriented profile");
        std::fill(key.begin(), key.end(), 'x');
        const auto arcSource = std::make_shared<ArcSource>(*this);
        const auto physicalWorld = capable ? std::shared_ptr<MovementWorld>(world) : snapshot;
        const auto planningWorld = capable ? std::shared_ptr<MovementWorld>(snapshot) : world;
        NavigationBuilder builder;
        builder.body(host.current.body, physicalWorld)
            .configuration(*profile.configuration)
            .source(arcSource, {0}, {states.size() - 1});
        if (capturedContext) {
            // The actual public context/request chain; no alternate motion path.
            // Geometry/models/worlds remain owned, while setup handles are retired
            // before opening. The fixture's upstream and work outlive the result.
            builder.search(std::make_shared<const SearchRegistry>())
                .repair(std::make_shared<const IncrementalSearchRegistry>());
            auto captured = builder.capture({0, 0, 0, 8192}, work, memory);
            require(bool(captured.context), "capture the oriented native context");
            auto request = captured.context->agent(host.current.body)
                               .usingProfile(NavigationProfile{*profile.configuration, {}})
                               .in(physicalWorld)
                               .from(states.front())
                               .goal(states.back());
            captured.context.reset();
            builder = NavigationBuilder{};
            if (persistent) {
                request.planning(planningWorld);
                session =
                    request.openSession({arcSource->revision(), {45, 1}, {46, 1}}, work, memory)
                        .session;
                require(bool(session), "open the captured oriented session");
            } else {
                plan = request.open({46, 1}, work, memory).plan;
                require(bool(plan), "open the captured oriented plan");
            }
        } else if (persistent) {
            session = builder.planning(planningWorld)
                          .search(incremental)
                          .buildSession(states.front(),
                                        states.back(),
                                        {arcSource->revision(), {45, 1}, {46, 1}},
                                        work,
                                        memory)
                          .session;
            require(bool(session), "build session for the arc");
        } else {
            plan = builder.search(search)
                       .build(states.front(), states.back(), {46, 1}, work, memory)
                       .plan;
            require(bool(plan), "build plan for the arc");
        }
        ready();
    }
    const MovementSequence* prepared() const {
        return plan ? plan->prepared() : session->prepared();
    }
    void ready() {
        for (unsigned slice = 0; slice < 16; ++slice) {
            if (prepared())
                return;
            if (plan)
                plan->advance(64);
            else
                session->advance(64);
        }
        require(prepared() != nullptr, "arc proposal is ready");
    }
    NavigationFollowingInput input(SourceRevision guide) const {
        return {registry, {{47, 1}, guide, models, {}}, {48, 1}};
    }
    NavigationAdmission follow(NavigationFollowingInput request) {
        return plan ? plan->follow(execution, grant, std::move(request), admission)
                    : session->follow(grant, std::move(request), admission);
    }
    void step(ExecutionEvent event, const AvoidancePhaseInput* avoidance = nullptr) {
        if (plan && !avoidance) {
            Fixture::step(event);
            return;
        }
        const auto proposal = plan
                                  ? std::optional{execution->propose(host.current, tick, avoidance)}
                                  : session->propose(host.current, tick, avoidance);
        require(proposal && proposal->command, "owner publishes an admitted command");
        settle(*proposal->command, event);
    }
    void settle(const MovementCommand& command, ExecutionEvent event) {
        const auto receipt = host.submit(command, physical);
        const auto result =
            plan ? std::optional{execution->acknowledge(receipt)} : session->acknowledge(receipt);
        require(result && result->event == event, "owner reconciles the physical effect");
    }
    std::shared_ptr<PlanningWorld> snapshot;
    WorkBudget admission{50000}, repair{50000};
    SearchRegistry search;
    IncrementalSearchRegistry incremental;
    std::unique_ptr<NavigationPlan> plan;
    std::unique_ptr<NavigationSession> session;
};

ExecutionProposal propose(OwnerFixture& f, const AvoidancePhaseInput* avoidance = nullptr) {
    if (f.plan)
        return f.execution->propose(f.host.current, tick, avoidance);
    return f.session->propose(f.host.current, tick, avoidance).value();
}

void independentArc(bool persistent) {
    OwnerFixture common(persistent);
    OwnerFixture separate(persistent, true, 8192, FacingCase::independent);
    separate.host.facingTarget = PathSteeringTargetObservation{
        separate.host.center - cross(separate.host.normal, radial) * 2.0};
    for (auto* fixture : {&common, &separate}) {
        require(fixture->follow(fixture->input(fixture->prepared()->revision())).committed,
                "admit the configured arc");
    }
    bool differentHeading{};
    for (std::size_t phase = 1; phase < common.states.size(); ++phase) {
        common.step(ExecutionEvent::began);
        separate.step(ExecutionEvent::began);
        for (unsigned step = 0; step < 2; ++step) {
            const bool final = phase + 1 == common.states.size() && step == 1;
            const auto event = final ? ExecutionEvent::completed : ExecutionEvent::advanced;
            common.step(event);
            separate.step(event);
            const auto& shared = common.host.current;
            const auto& other = separate.host.current;
            differentHeading |= shared.state.hostState != other.state.hostState;
            require(shared.state.position == other.state.position
                        && shared.state.velocity == other.state.velocity
                        && (other.state.position - separate.host.center).length() > 3.8
                        && other.owner == (final ? std::nullopt : std::optional{grant}),
                    "look target changes rotation while preserving the orbit and ownership");
        }
    }
    require(common.host.firstRequestedAngularSpeed < -.1
                && separate.host.firstRequestedAngularSpeed > .1 && differentHeading
                && separate.host.sweeps == 4 && separate.host.observations == 3
                && separate.host.current.state.hostState == separate.states.back().hostState,
            "separate look target reverses the turn with a checked sweep and final pose");
}

void independentObservations() {
    for (const bool persistent : {false, true}) {
        OwnerFixture f(persistent, true, 8192, FacingCase::independent);
        require(f.follow(f.input(f.prepared()->revision())).committed, "admit independent facing");
        const auto absent = propose(f);
        require(!absent.command
                    && absent.update.report.problem.movement == MovementStatus::missingData
                    && f.host.resolutions == 0 && !f.host.current.owner,
                "missing look target cannot fall back to the orbit center");

        OwnerFixture moving(persistent, true, 8192, FacingCase::independent);
        auto& host = moving.host;
        host.facingTarget =
            PathSteeringTargetObservation{host.center - cross(host.normal, radial) * 2.4};
        require(moving.follow(moving.input(moving.prepared()->revision())).committed,
                "admit independent facing with an observed target");
        moving.step(ExecutionEvent::began);
        moving.step(ExecutionEvent::advanced);
        moving.step(ExecutionEvent::advanced);
        const auto before = host.current;
        host.facingTarget->motion =
            SteeringTargetMotion{{}, frame, {39, 2}, before.time - 1, before.time - tick};
        const auto expired = propose(moving);
        require(!expired.command && expired.update.report.problem.movement == MovementStatus::stale
                    && host.resolutions == 1 && host.sweeps == 1
                    && host.current.version == before.version && host.current.owner == grant,
                "expired look target keeps authority and never reaches locomotion");
        moving.step(ExecutionEvent::interrupted);

        OwnerFixture mismatched(persistent, true, 8192, FacingCase::independent);
        auto& otherHost = mismatched.host;
        otherHost.facingTarget =
            PathSteeringTargetObservation{otherHost.center,
                                          SteeringTargetMotion{{},
                                                               {frame.identity, frame.revision + 1},
                                                               {39, 1},
                                                               otherHost.current.time,
                                                               otherHost.current.time + interval}};
        require(mismatched.follow(mismatched.input(mismatched.prepared()->revision())).committed,
                "admit the guide before reading its live look target");
        const auto wrongFrame = propose(mismatched);
        require(!wrongFrame.command
                    && wrongFrame.update.report.problem.movement == MovementStatus::invalidInput
                    && otherHost.resolutions == 0 && otherHost.sweeps == 0
                    && !otherHost.current.owner,
                "look target in another frame is refused before the first command");
    }
}

void independentCollision() {
    for (const bool persistent : {false, true}) {
        OwnerFixture f(persistent, true, 8192, FacingCase::independentCollision);
        f.host.facingTarget =
            PathSteeringTargetObservation{f.host.center + cross(f.host.normal, radial) * .01};
        require(f.follow(f.input(f.prepared()->revision())).committed,
                "admit the unobstructed guide");
        for (unsigned phase = 0; phase < 2; ++phase) {
            f.step(ExecutionEvent::began);
            f.step(ExecutionEvent::advanced);
            f.step(ExecutionEvent::advanced);
        }
        const auto before = f.host.current;
        const auto collision = propose(f);
        require(!collision.command
                    && collision.update.report.problem.refusal == MovementRefusal::collision
                    && f.host.sweeps == 3 && f.host.current.version == before.version
                    && f.host.current.owner == grant,
                "independent look still requires the entire turning body to clear");
        f.step(ExecutionEvent::interrupted);
        require(!f.host.current.owner, "the stop receipt releases authority");
    }
}

void independentLimits() {
    for (const bool persistent : {false, true}) {
        OwnerFixture f(persistent, true, 8192, FacingCase::independent);
        f.host.facingTarget =
            PathSteeringTargetObservation{f.host.center - cross(f.host.normal, radial) * 2.4};
        require(f.follow(f.input(f.prepared()->revision())).committed,
                "admit the arc with the original limits");
        for (unsigned phase = 0; phase < 3; ++phase) {
            f.step(ExecutionEvent::began);
            f.step(ExecutionEvent::advanced);
            f.step(ExecutionEvent::advanced);
        }
        const auto before = f.host.current;
        const auto exceedsLimit = propose(f);
        require(!exceedsLimit.command
                    && exceedsLimit.update.report.problem.refusal == MovementRefusal::acceleration
                    && f.host.sweeps == 4 && f.host.current.version == before.version
                    && f.host.current.owner == grant,
                "return to the fixed final pose cannot exceed angular acceleration");
        f.step(ExecutionEvent::interrupted);
        require(!f.host.current.owner, "the stop receipt releases authority");
    }
}

void adaptiveArc(bool persistent) {
    OwnerFixture f(persistent, true, 8192, FacingCase::adaptive);
    auto& host = f.host;
    host.facingTarget =
        PathSteeringTargetObservation{host.center - cross(host.normal, radial) * 2.0};
    if (persistent)
        host.maximumFirstTrialSpeed = 1.5;
    require(f.follow(f.input(f.prepared()->revision())).committed,
            "admit the combined profile through the navigation owner");
    for (std::size_t phase = 1; phase < f.states.size(); ++phase) {
        f.step(ExecutionEvent::began);
        f.step(ExecutionEvent::advanced);
        const bool final = phase + 1 == f.states.size();
        f.step(final ? ExecutionEvent::completed : ExecutionEvent::advanced);
        require((host.current.state.position - f.states[phase].position).length() < error
                    && host.current.owner == (final ? std::nullopt : std::optional{grant}),
                "combined following stays on the guide and preserves its authority");
        if (phase == 1) {
            const auto velocityChange =
                (host.current.state.velocity - f.states[phase].velocity).length();
            require((persistent ? velocityChange < error : velocityChange > .05)
                        && decode(host.current.state.hostState).angle > .36,
                    "selected speed and separate look are both physically observed");
            require(host.resolutions == (persistent ? 2 : 1) && host.observations == 1,
                    "fallback uses an explicit weight and the same look snapshot");
        }
    }
    require(host.current.state.hostState == f.states.back().hostState && host.observations == 3
                && host.sweeps == 7,
            "trial and command sweeps cover each edited phase and the fixed final pose");
}

void adaptiveGuideFacing(bool persistent) {
    OwnerFixture guide(persistent, true, 8192, FacingCase::adaptiveGuide);
    OwnerFixture passage(persistent, true, 8192, FacingCase::adaptiveGuide);
    passage.host.facingTarget = PathSteeringTargetObservation{
        passage.host.center - cross(passage.host.normal, radial) * 2.0};
    for (auto* route : {&guide, &passage}) {
        require(route->follow(route->input(route->prepared()->revision())).committed,
                "admit the automatic guide following option");
        const auto proposed = propose(*route);
        require(proposed.command && route->host.observations == 1 && route->host.sweeps >= 1,
                "one coherent observation and physical validation prepare the turning command");
        route->settle(*proposed.command, ExecutionEvent::began);
        route->step(ExecutionEvent::advanced);
        route->step(ExecutionEvent::advanced);
        require((route->host.current.state.position - route->states[1].position).length() < error,
                "automatic facing preserves the prepared junction");
    }
    require(guide.host.firstRequestedAngularSpeed < 0
                && passage.host.firstRequestedAngularSpeed > 0,
            "the observed passage target replaces the guide aim");
}

void adaptiveRefusals() {
    for (const bool persistent : {false, true}) {
        OwnerFixture missing(persistent, true, 8192, FacingCase::adaptive);
        require(missing.follow(missing.input(missing.prepared()->revision())).committed,
                "admit the configured adaptive policy");
        const auto absent = propose(missing);
        require(!absent.command
                    && absent.update.report.problem.movement == MovementStatus::missingData
                    && missing.host.resolutions == 0 && !missing.host.current.owner,
                "missing facing target prevents any candidate resolution");

        OwnerFixture incapable(persistent, false, 8192, FacingCase::adaptive);
        const auto* guide = incapable.prepared();
        const auto refused = incapable.follow(incapable.input(guide->revision()));
        require(!refused.committed && refused.problem.movement == MovementStatus::unsupported
                    && incapable.prepared() == guide && !incapable.host.current.owner,
                "combined following requires the capability on the live world");

        OwnerFixture bounded(persistent, true, 0, FacingCase::adaptive);
        const auto* saved = bounded.prepared();
        const auto noMemory = bounded.follow(bounded.input(saved->revision()));
        require(!noMemory.committed && noMemory.problem.movement == MovementStatus::memoryLimit
                    && bounded.prepared() == saved && bounded.host.observations == 0
                    && !bounded.host.current.owner,
                "the combined policy shares the existing retained quota");

        OwnerFixture oneTerm(persistent, true, 8192, FacingCase::adaptive, 1);
        require(oneTerm.follow(oneTerm.input(oneTerm.prepared()->revision())).committed,
                "the profile retains its configured term quota");
        const auto insufficient = propose(oneTerm);
        require(!insufficient.command
                    && insufficient.update.report.problem.movement == MovementStatus::phaseLimit
                    && oneTerm.host.observations == 0 && !oneTerm.host.current.owner,
                "two strategies cannot bypass a one-term grant");

        OwnerFixture blocked(persistent, true, 8192, FacingCase::adaptiveCollision);
        auto& host = blocked.host;
        host.facingTarget =
            PathSteeringTargetObservation{host.center + cross(host.normal, radial) * .01};
        require(blocked.follow(blocked.input(blocked.prepared()->revision())).committed,
                "admit the guide before testing the turning body");
        for (unsigned phase = 0; phase < 2; ++phase) {
            blocked.step(ExecutionEvent::began);
            blocked.step(ExecutionEvent::advanced);
            blocked.step(ExecutionEvent::advanced);
        }
        const auto before = host.current;
        const auto contact = propose(blocked);
        require(!contact.command
                    && contact.update.report.problem.refusal == MovementRefusal::collision
                    && host.observations == 3 && host.resolutions == 4
                    && host.current.version == before.version && host.current.owner == grant,
                "every configured weight is refused before publishing the colliding turn");
        blocked.step(ExecutionEvent::interrupted);
        require(!host.current.owner, "only the stop receipt releases the engaged body");
    }
}

AvoidancePopulation avoidancePopulation(OwnerFixture& f,
                                        std::optional<MovementObservation> peer = {},
                                        double coverageRadius = 32) {
    const auto& self = f.host.current;
    const auto box = [](Vec3 position, Vec3 extent) {
        return *Aabb::fromCorners(position - extent, position + extent);
    };
    std::array<NeighborObservation, 2> actors{{
        {self, box(self.state.position, {1, 1, 1}), NeighborKnowledge::linearVelocity, {}},
        {peer.value_or(self),
         box(peer ? peer->state.position : Vec3{}, {.2, .2, .2}),
         NeighborKnowledge::linearVelocity,
         {}},
    }};
    const Vec3 extent{coverageRadius, coverageRadius, coverageRadius};
    const auto snapshot =
        NeighborPopulationBuilder()
            .observations(std::span(actors).first(peer ? 2 : 1))
            .build(
                {{50, self.version}, frame, self.time, self.time, box(self.state.position, extent)},
                {2, 2, 8192},
                f.work,
                f.memory);
    require(snapshot.status == NeighborStatus::ready, "build the observed avoidance population");
    auto result = AvoidancePopulation::prepare(
        snapshot.source, {interval, 4, 2, .05, radial, 1e-8, 1e-8, 1e-9}, f.work);
    require(result.status == NeighborStatus::ready, "prepare the bounded avoidance population");
    return std::move(*result.population);
}

constexpr PathAvoidanceSettings facingAvoidance{frame, 0, 2, 5};

class OrientedGuideSource final : public PathSteeringProgramSource {
public:
    static constexpr double speedCap = 3;
    explicit OrientedGuideSource(SourceRevision revision, OrbitHost* host = nullptr) noexcept
        : revision_(revision), host_(host) {}

    SourceRevision frame() const noexcept override {
        return revision_;
    }
    PathSteeringRecipeObservation acquire(const PathSteeringRecipeQuery& query,
                                          const SteeringRecipe& recipe,
                                          WorkContext& work) override {
        ++calls;
        ++branches[query.branch];
        SteeringComposition composition{.target = {query.guidePoint},
                                        .terminalSpeedLimit = speedCap};
        if (!recipe.axes().linear)
            composition.terminalSpeedLimit.reset();
        std::optional<SteeringFacingObservation> facing;
        const SteeringAngularVelocityTarget angularTarget{{}, query.epoch};
        if (host_ && recipe.axes().facing) {
            const auto angular = decode(query.observed.state.hostState);
            facing = SteeringFacingObservation{
                host_->basis(angular.angle) * -1, host_->normal * angular.speed, query.epoch};
            if (staleFacing)
                facing->epoch.time -= tick;
            composition.facing = SteeringFacingRequest{
                *recipe.axes().facing,
                &*facing,
                host_->normal,
                {},
                host_->facingTarget ? std::optional{host_->facingTarget->view()} : std::nullopt};
            if (*recipe.axes().facing == steeringAlgorithms::matchAngularVelocity) {
                composition.facing->target.reset();
                composition.facing->planeNormal.reset();
                composition.facing->angularVelocityTarget = &angularTarget;
            }
        }
        if (host_ && changeFrame)
            ++host_->activeFrame.revision;
        return {recipe.bind(composition, work.work),
                query.observed.body,
                query.observed.source,
                query.observed.version,
                query.epoch};
    }
    std::size_t calls{};
    std::array<std::size_t, 2> branches{};
    bool staleFacing{}, changeFrame{};

private:
    SourceRevision revision_;
    OrbitHost* host_;
};

void programFacing(bool persistent, bool linearFallback = false) {
    OwnerFixture f(persistent,
                   true,
                   8192,
                   FacingCase::adaptive,
                   {},
                   {},
                   false,
                   false,
                   {},
                   true,
                   true,
                   linearFallback ? std::string_view{} : steeringAlgorithms::matchAngularVelocity);
    auto observations = std::make_shared<OrientedGuideSource>(frame, &f.host);
    f.host.facingTarget =
        PathSteeringTargetObservation{f.host.center - cross(f.host.normal, radial) * 2.0};
    auto admission = f.input(f.prepared()->revision());
    admission.programSource = observations;
    require(f.follow(std::move(admission)).committed, "admit program-chosen facing");
    for (std::size_t phase = 1; phase < f.states.size(); ++phase) {
        f.step(ExecutionEvent::began);
        f.step(ExecutionEvent::advanced);
        const bool final = phase + 1 == f.states.size();
        f.step(final ? ExecutionEvent::completed : ExecutionEvent::advanced);
        require((f.host.current.state.position - f.states[phase].position).length() < error
                    && f.host.current.owner == (final ? std::nullopt : std::optional{grant}),
                "program facing stays on the guide under one authority");
    }
    require(observations->branches[0] > 0 && observations->branches[1] > 0
                && observations->calls == 3 && f.host.observations == 0
                && f.host.current.state.hostState == f.states.back().hostState,
            "only selected recipes supply pose and the locked final pose is restored");
}

void programFacingRefusals() {
    for (const bool capable : {false, true}) {
        OwnerFixture f(false,
                       capable,
                       capable ? 0 : 8192,
                       FacingCase::adaptive,
                       {},
                       {},
                       false,
                       false,
                       {},
                       true,
                       true);
        auto input = f.input(f.prepared()->revision());
        input.programSource = std::make_shared<OrientedGuideSource>(frame, &f.host);
        const auto* before = f.prepared();
        const auto refused = f.follow(std::move(input));
        require(!refused.committed && f.prepared() == before && !f.host.current.owner
                    && refused.problem.movement
                           == (capable ? MovementStatus::memoryLimit : MovementStatus::unsupported),
                "program facing requires the live pose capability and its own policy quota");
    }
    for (const bool stalePose : {false, true}) {
        OwnerFixture f(
            false, true, 8192, FacingCase::adaptive, {}, {}, false, false, {}, true, true);
        auto source = std::make_shared<OrientedGuideSource>(frame, &f.host);
        source->staleFacing = stalePose;
        source->changeFrame = !stalePose;
        f.host.facingTarget = PathSteeringTargetObservation{f.host.center};
        auto input = f.input(f.prepared()->revision());
        input.programSource = source;
        require(f.follow(std::move(input)).committed, "admit before host epoch changes");
        const auto result = propose(f);
        require(!result.command && result.update.report.problem.movement == MovementStatus::stale
                    && !f.host.current.owner && f.host.resolutions == 0,
                "stale selected pose or changed frame cannot reach locomotion");
    }
    OwnerFixture impossible(false,
                            true,
                            8192,
                            FacingCase::adaptive,
                            {},
                            {},
                            false,
                            false,
                            {},
                            true,
                            true,
                            steeringAlgorithms::faceVelocity);
    auto source = std::make_shared<OrientedGuideSource>(frame, &impossible.host);
    impossible.host.facingTarget = PathSteeringTargetObservation{
        impossible.host.center - cross(impossible.host.normal, radial) * 2.0};
    auto input = impossible.input(impossible.prepared()->revision());
    input.programSource = source;
    require(impossible.follow(std::move(input)).committed, "admit before infeasible return");
    for (unsigned phase = 0; phase < 3; ++phase) {
        impossible.step(ExecutionEvent::began);
        impossible.step(ExecutionEvent::advanced);
        impossible.step(ExecutionEvent::advanced);
    }
    const auto version = impossible.host.current.version;
    const auto refused = propose(impossible);
    require(!refused.command && refused.update.report.problem.movement == MovementStatus::refused
                && refused.update.report.problem.refusal == MovementRefusal::acceleration
                && impossible.host.current.version == version
                && impossible.host.current.owner == grant,
            "an infeasible final pose retains authority without publishing a command");
    impossible.step(ExecutionEvent::interrupted);
    require(!impossible.host.current.owner, "the observed stop settles the infeasible return");
}

void adaptiveAvoidance(bool persistent,
                       bool planar = false,
                       bool conditional = false,
                       bool programFacing = false,
                       bool guideFollowing = false) {
    const auto mode = guideFollowing ? FacingCase::adaptiveGuide : FacingCase::adaptive;
    OwnerFixture f(persistent,
                   true,
                   8192,
                   mode,
                   {},
                   facingAvoidance,
                   false,
                   false,
                   {},
                   conditional || programFacing,
                   programFacing);
    OwnerFixture alone(persistent, true, 8192, mode);
    auto observations =
        conditional || programFacing
            ? std::make_shared<OrientedGuideSource>(frame, programFacing ? &f.host : nullptr)
            : nullptr;
    for (auto* route : {&f, &alone}) {
        auto& host = route->host;
        host.facingTarget =
            PathSteeringTargetObservation{host.center - cross(host.normal, radial) * 2.0};
        auto admission = route->input(route->prepared()->revision());
        if (route == &f)
            admission.programSource = observations;
        require(route->follow(std::move(admission)).committed,
                "admit the configured follow policy");
    }
    const auto unprojected = propose(alone);
    require(unprojected.command.has_value(), "comparison without a peer");
    const auto forward = cross(f.host.normal, radial);
    const auto initialTime = f.host.current.time;
    for (std::size_t phase = 1; phase < f.states.size(); ++phase) {
        const auto& self = f.host.current;
        const MovementObservation peer{
            {9},
            source,
            self.version,
            self.time,
            {f.states.front().position + forward * (4.96 + 2 * (self.time - initialTime)),
             forward * 2,
             self.state.support,
             {}},
            {}};
        const auto population = avoidancePopulation(f, peer);
        AvoidancePhaseInput input{population, 0, {}, nullptr, true};
        if (planar)
            input.velocityPlane = AvoidanceVelocityPlane{f.host.normal, 0, 0};
        const auto proposed = propose(f, &input);
        require(proposed.command.has_value(), "oriented and neighbor sweeps admit the command");
        if (conditional)
            require(proposed.command->candidate().request().terminal.velocity.length()
                        <= OrientedGuideSource::speedCap,
                    "projected and pose-resolved endpoint respects the source speed cap");
        if (planar)
            require(dot(proposed.command->candidate().request().terminal.velocity, f.host.normal)
                        == 0,
                    "the selected and resolved velocity stays in the guide's support plane");
        if (phase == 1) {
            const auto velocity = proposed.command->candidate().request().terminal.velocity;
            const auto baseline = unprojected.command->candidate().request().terminal.velocity;
            require(dot(velocity, forward) < dot(baseline, forward) - 1e-4,
                    "the neighbor constrains speed before the oriented phase is prepared");
        }
        f.settle(*proposed.command, ExecutionEvent::began);
        f.step(ExecutionEvent::advanced, &input);
        const bool final = phase + 1 == f.states.size();
        f.step(final ? ExecutionEvent::completed : ExecutionEvent::advanced, &input);
        require((self.state.position - f.states[phase].position).length() < error
                    && self.owner == (final ? std::nullopt : std::optional{grant}),
                "the projected and oriented movement follows the guide");
        if (phase == 1)
            require(decode(self.state.hostState).angle > .36,
                    "the look target still turns the body");
    }
    require(!observations || observations->calls > 0,
            "oriented avoidance consumes the admitted translation source");
}

void adaptiveAvoidanceRefusals() {
    OwnerFixture f(false, true, 8192, FacingCase::adaptive, {}, facingAvoidance);
    f.host.facingTarget =
        PathSteeringTargetObservation{f.host.center - cross(f.host.normal, radial) * 2.0};
    require(f.follow(f.input(f.prepared()->revision())).committed, "admit oriented avoidance");
    const auto population = avoidancePopulation(f);
    const AvoidancePhaseInput first{population, 0, {}, nullptr, true};
    f.step(ExecutionEvent::began, &first);
    f.step(ExecutionEvent::advanced, &first);
    f.step(ExecutionEvent::advanced, &first);
    const auto before = f.host.current;
    const auto fresh = avoidancePopulation(f);
    const AvoidancePhaseInput uncovered{fresh, 0};
    const auto refused = propose(f, &uncovered);
    require(!refused.command
                && refused.update.report.problem.movement == MovementStatus::unsupported
                && refused.update.report.problem.refusal == MovementRefusal::coverage
                && f.host.current.owner == grant && f.host.current.version == before.version
                && f.host.observations == 1,
            "a sampled shape alone cannot authorize the next turning phase");
    f.step(ExecutionEvent::interrupted);
    require(!f.host.current.owner, "the observed stop releases authority");

    OwnerFixture limited(true, true, 8192, FacingCase::adaptive, {}, facingAvoidance);
    limited.host.facingTarget = PathSteeringTargetObservation{limited.host.center};
    require(limited.follow(limited.input(limited.prepared()->revision())).committed,
            "admit the profile with a later limited snapshot");
    const auto narrow = avoidancePopulation(limited, {}, 1);
    const AvoidancePhaseInput input{narrow, 0, {}, nullptr, true};
    const auto outside = propose(limited, &input);
    require(!outside.command
                && outside.update.report.problem.movement == MovementStatus::unsupported
                && outside.update.report.problem.refusal == MovementRefusal::coverage
                && limited.host.resolutions == 0 && !limited.host.current.owner,
            "a covered turning body still needs a complete neighbor query");
}

void adaptiveAvoidancePermit(bool fresh) {
    OwnerFixture f(false, true, 8192, FacingCase::adaptive, {}, facingAvoidance);
    auto& host = f.host;
    host.facingTarget =
        PathSteeringTargetObservation{host.center - cross(host.normal, radial) * 2.0};
    require(f.follow(f.input(f.prepared()->revision())).committed, "admit coordinated facing");

    const auto& self = host.current;
    const SourceRevision peerGrant{51, 1};
    MovementObservation peer{{9},
                             source,
                             1,
                             self.time,
                             {self.state.position + cross(host.normal, radial) * 8,
                              {},
                              self.state.support,
                              self.state.hostState},
                             {}};
    const auto candidate = prepareMovement(*f.models.front(),
                                           {peer.state, peer.state, peer.body, interval},
                                           host,
                                           f.checks,
                                           f.work,
                                           f.memory);
    require(candidate.candidate.has_value(), "prepare a peer holding its observed pose");
    MovementExecution peerExecution(f.models.front(),
                                    *candidate.candidate,
                                    host,
                                    f.executionSettings,
                                    peerGrant,
                                    f.work,
                                    f.memory);
    const auto beginPeer = peerExecution.propose(peer, tick);
    require(beginPeer.command.has_value(), "publish the peer's hold");
    peer.owner = peerGrant;
    ++peer.version;
    const ExecutionReceipt observedHold{
        peerGrant, beginPeer.command->sequence(), ExecutionReceiptStatus::applied, {}, peer};
    require(peerExecution.acknowledge(observedHold).event == ExecutionEvent::began,
            "the stationary peer observes the claimed hold");
    const auto engagement = peerExecution.engagement();
    require(engagement.has_value(), "the peer commitment is backed by the hold receipt");

    const auto population = avoidancePopulation(f, peer);
    const std::array commitments{AvoidanceCommitment{1, *engagement, 0}};
    const std::array peers{
        MovementPhasePeer{peer.body, peerGrant, peer.version, engagement->receiptSequence(), 0}};
    const SourceRevision permitRevision{52, 1};
    const MovementPhasePermit permit{permitRevision,
                                     population.source()->description().revision,
                                     frame,
                                     self.body,
                                     self.version + !fresh,
                                     self.time,
                                     interval,
                                     peers};
    const AvoidancePhaseInput input{population, 0, commitments, &permit, true};
    const auto proposal = propose(f, &input);
    if (!fresh) {
        require(!proposal.command
                    && proposal.update.report.problem.movement == MovementStatus::stale
                    && host.observations == 0 && !self.owner,
                "a permit for another body version refuses before steering or publication");
        return;
    }
    require(proposal.command && proposal.command->coordination() == permitRevision,
            "the checked permit is carried by the oriented command");
    f.settle(*proposal.command, ExecutionEvent::began);
    f.step(ExecutionEvent::advanced, &input);
    f.step(ExecutionEvent::advanced, &input);
    require(host.receipt->coordination == permitRevision && host.sweeps == 2
                && decode(self.state.hostState).angle > .36 && self.owner == grant,
            "oriented trial and command use the commitment and echo the same permit");
}

void ownerArc(bool persistent,
              bool velocityFacing = false,
              bool worldPose = false,
              bool capturedContext = false,
              std::optional<bool> ground = {}) {
    OwnerFixture f(persistent,
                   true,
                   8192,
                   velocityFacing ? FacingCase::velocity : FacingCase::target,
                   {},
                   {},
                   worldPose,
                   capturedContext,
                   ground);
    const auto* guide = f.prepared();
    const auto revision = guide->revision();
    if (persistent)
        require(f.session->admit(grant, f.admission).problem.issue
                    == NavigationIssue::invalidSettings,
                "plain session admission cannot bypass the oriented policy");
    else
        require(!f.plan->execution(grant) && !f.plan->execution(f.execution, grant),
                "plain plan transfer cannot bypass the oriented policy");
    require(f.prepared() == guide && !f.host.current.owner, "a refused bypass leaves the guide");
    const auto admitted = f.follow(f.input(revision));
    require(admitted.committed && admitted.following && admitted.following->input == revision
                && admitted.following->configuration == effectiveProfile && !f.prepared()
                && !f.host.current.owner && f.host.observations == 0,
            "the oriented transfer commits planning data without physical effects");
    const auto planned = f.snapshot->validations;
    const auto plannedPoses = f.snapshot->poseSamples;
    const auto poseSamples = f.host.poseSamples;
    require(!persistent || planned > 0, "session has a distinct physical planning snapshot");
    verifyArc(f, velocityFacing);
    require(f.snapshot->validations == planned, "runtime never queries the planning snapshot");
    if (worldPose)
        require(f.host.poseSamples > poseSamples && f.snapshot->poseSamples == plannedPoses,
                "oriented execution resolves changing pose on the live world");
}

void velocityStop() {
    OwnerFixture f(false, true, 8192, FacingCase::pause);
    require(f.follow(f.input(f.prepared()->revision())).committed, "velocity facing is admitted");
    f.phase();
    const auto moving = decode(f.host.current.state.hostState);
    require(f.host.current.state.velocity == Vec3{} && std::abs(moving.speed) > .1
                && f.host.current.owner == grant,
            "linear stop leaves a finite angular rate to brake");
    f.phase();
    const auto braked = decode(f.host.current.state.hostState);
    require(braked.speed == 0 && braked.angle < moving.angle
                && f.host.current.state.velocity == f.states[2].velocity
                && f.host.current.owner == grant,
            "zero observed velocity brakes rotation while the guide resumes translation");
    f.phase();
    const auto resumed = decode(f.host.current.state.hostState);
    require(resumed.speed < -.1 && resumed.angle < braked.angle && f.host.current.owner == grant,
            "the next phase aims from the new observed velocity");
    f.phase(true);
    require(!f.host.current.owner && f.host.sweeps == 4
                && f.host.current.state.hostState == f.states.back().hostState,
            "orientation changes are all swept and the final pose is preserved");
}

void lookAheadArc(bool persistent) {
    OwnerFixture f(persistent, true, 8192, FacingCase::prediction);
    const auto admitted = f.follow(f.input(f.prepared()->revision()));
    require(admitted.committed && !f.host.current.owner,
            "forecast policy is admitted before motion");
    const auto actualHeading = f.host.basis(decode(f.host.current.state.hostState).angle) * -1;
    require(dot(f.host.normal, cross(actualHeading, f.host.current.state.velocity)) < 0,
            "instantaneous velocity would request a negative turn");
    verifyArc(f, true);
    require(f.host.firstRequestedAngularSpeed > .05,
            "physical preview requests the positive turn before the velocity changes");
}

void lookAheadEpochs() {
    OwnerFixture stale(false, true, 8192, FacingCase::prediction);
    stale.host.stalePreviewAt = 2;
    require(stale.follow(stale.input(stale.prepared()->revision())).committed, "forecast policy");
    stale.phase();
    const auto version = stale.host.current.version;
    const auto rejected = stale.execution->propose(stale.host.current, tick);
    require(!rejected.command && rejected.update.report.problem.movement == MovementStatus::stale
                && stale.host.resolutions == 1 && stale.host.sweeps == 1
                && stale.host.current.owner == grant && stale.host.current.version == version,
            "stale forecast with fresh body observation refuses before the next sweep");
    stale.step(ExecutionEvent::interrupted);
    require(!stale.host.current.owner, "only the stop receipt releases the authority");

    OwnerFixture missing(false, true, 8192, FacingCase::prediction);
    missing.host.previewPath = {};
    require(missing.follow(missing.input(missing.prepared()->revision())).committed,
            "forecast policy");
    const auto absent = missing.execution->propose(missing.host.current, tick);
    require(!absent.command && absent.update.report.problem.movement == MovementStatus::missingData
                && missing.host.sweeps == 0,
            "missing forecast cannot fall back to velocity facing");
}

void ownerProfile() {
    Fixture f(true, false, false);
    auto common = ownerSettings(f, false);
    std::string key(steeringAlgorithms::faceTarget);
    common.following = orientedSettings(f, key);
    const auto builder = NavigationConfigurationBuilder().common(common, {42, 1}).requestPolicy({});
    auto profile = builder.resolve(effectiveProfile, profileLimits, f.work, f.memory);
    require(profile.configuration.has_value(), "oriented common section is valid");
    std::fill(key.begin(), key.end(), 'x');
    const auto keys = profile.configuration->values().following->oriented->facing;
    require(keys == steeringAlgorithms::faceTarget && keys.data() != key.data()
                && profile.configuration->followingStatistics().candidates == 1,
            "the resolved block owns oriented keys and counts one candidate");
    const auto copied = NavigationConfigurationBuilder()
                            .base(*profile.configuration)
                            .resolve({44, 2}, profileLimits, f.work, f.memory);
    require(copied.configuration && copied.configuration->followingStatistics().sharedTable
                && copied.configuration->values().following->oriented->facing.data() == keys.data(),
            "derivations share the immutable oriented block");
    NavigationOverrides request{};
    request.following = orientedSettings(f, steeringAlgorithms::faceTarget);
    const auto forbidden = NavigationConfigurationBuilder()
                               .base(*profile.configuration)
                               .request(request, {49, 1})
                               .resolve({44, 3}, profileLimits, f.work, f.memory);
    require(forbidden.status == ConfigurationStatus::forbiddenOverride,
            "request mode is authorized");
    auto bounded = profileLimits;
    bounded.maximumFollowingBytes = 0;
    require(builder.resolve({44, 4}, bounded, f.work, f.memory).status
                == ConfigurationStatus::memoryLimit,
            "oriented keys share the configuration byte cap");
    bounded = profileLimits;
    bounded.maximumFollowingCandidates = 0;
    require(builder.resolve({44, 4}, bounded, f.work, f.memory).status
                == ConfigurationStatus::collectionLimit,
            "the single oriented candidate still needs capacity");
    const std::array weights{1.};
    common.following->weights = weights;
    require(builder.resolve({44, 4}, profileLimits, f.work, f.memory).status
                == ConfigurationStatus::invalidSettings,
            "an oriented profile cannot carry linear weights");
}

void orientedOpening() {
    Fixture fixture(true, false, false);
    auto settings = ownerSettings(fixture, true);
    settings.following = orientedSettings(fixture, steeringAlgorithms::faceTarget);
    const auto frame = fixture.host.activeFrame;
    settings.following->oriented->frame = frame;
    auto configuration =
        NavigationConfigurationBuilder()
            .common(settings, {42, 1})
            .requestPolicy({})
            .resolve(effectiveProfile, profileLimits, fixture.work, fixture.memory);
    require(configuration.configuration.has_value(), "resolve a pinned orientation frame");
    require(configuration.configuration->values().following->oriented->frame == frame,
            "resolved frame belongs to the owned axes");

    const auto source = std::make_shared<ArcSource>(fixture);
    NavigationBuilder builder;
    builder.configuration(*configuration.configuration)
        .source(source, {0}, {fixture.states.size() - 1})
        .search(std::make_shared<const SearchRegistry>())
        .repair(std::make_shared<const IncrementalSearchRegistry>());
    auto captured = builder.capture({0, 0, 0, 8192}, fixture.work, fixture.memory);
    require(captured.context.has_value(), "capture a source for oriented opening");
    auto request = captured.context->agent(fixture.host.current.body)
                       .from(fixture.states.front())
                       .goal(fixture.states.back());
    const auto origin = fixture.work.used();
    const auto currentWithoutFollowing = std::make_shared<PlanningWorld>(fixture.host);
    request.in(currentWithoutFollowing);
    const auto missingWorld = request.open({46, 1}, fixture.work, fixture.memory);
    require(!missingWorld.plan && missingWorld.problem.issue == NavigationIssue::unsupported,
            "required oriented host checked at plan opening");
    request.in(fixture.world);
    ++fixture.host.activeFrame.revision;
    const auto stale = request.open({46, 1}, fixture.work, fixture.memory);
    require(!stale.plan && stale.problem.issue == NavigationIssue::stale,
            "plan refuses a different revision of the same frame");
    fixture.host.activeFrame = frame;
    request.planning(std::make_shared<PlanningWorld>(fixture.host, false));
    const NavigationSessionRevisions revisions{source->revision(), {45, 1}, {46, 1}};
    const auto missingPose = request.openSession(revisions, fixture.work, fixture.memory);
    require(!missingPose.session && missingPose.problem.issue == NavigationIssue::unsupported
                && fixture.work.used() == origin && fixture.host.poseSamples == 0,
            "required snapshot sampler checked before source work");
    request.planning(currentWithoutFollowing);
    const auto ready = request.openSession(revisions, fixture.work, fixture.memory);
    if (!ready.session)
        std::fprintf(
            stderr, "oriented session opening issue: %d\n", static_cast<int>(ready.problem.issue));
    require(ready.session && ready.problem.issue == NavigationIssue::none,
            "matching live frame and a separate pose snapshot open a session");
}

void ownerCapability(bool capturedContext = false) {
    for (const bool persistent : {false, true}) {
        OwnerFixture missing(
            persistent, false, 8192, FacingCase::target, {}, {}, false, capturedContext);
        const auto* guide = missing.prepared();
        const auto refused = missing.follow(missing.input(guide->revision()));
        require(!refused.committed && refused.problem.movement == MovementStatus::unsupported
                    && missing.prepared() == guide && !missing.host.current.owner
                    && missing.host.observations == 0,
                "capability must belong to the current world, not the planning snapshot");
        OwnerFixture quota(persistent, true, 0, FacingCase::target, {}, {}, false, capturedContext);
        const auto* before = quota.prepared();
        const auto bounded = quota.follow(quota.input(before->revision()));
        require(!bounded.committed && bounded.problem.movement == MovementStatus::memoryLimit
                    && quota.prepared() == before && !quota.host.current.owner,
                "policy quota refusal preserves the guide on either entry point");
    }
}

void ownerEpochs(bool capturedContext = false) {
    OwnerFixture f(true, true, 8192, FacingCase::target, {}, {}, false, capturedContext);
    const auto old = f.input(f.prepared()->revision());
    require(f.session->reanchor({1}, {46, 2}, f.repair).accepted(), "edit the canonical departure");
    f.ready();
    const auto* changed = f.prepared();
    require(changed->revision() != old.permissions.input, "new guide revision");
    const auto stale = f.follow(old);
    require(!stale.committed && stale.problem.movement == MovementStatus::stale
                && f.prepared() == changed,
            "stale admission leaves the edited guide available");
    f.host.current.state = f.states[1];
    ++f.host.current.version;
    require(f.follow(f.input(changed->revision())).committed, "bind edited guide explicitly");
    f.step(ExecutionEvent::began);
    const auto used = f.admission.used();
    require(f.follow(old).status == NavigationAdmissionStatus::authorityUnresolved
                && f.admission.used() == used && f.host.current.owner == grant,
            "active authority rejects a second admission before preparation");
    f.step(ExecutionEvent::advanced);
    f.step(ExecutionEvent::advanced);
    ++f.host.activeFrame.revision;
    const auto revoked = f.session->propose(f.host.current, tick);
    require(revoked && !revoked->command
                && revoked->update.report.problem.movement == MovementStatus::stale
                && f.host.current.owner == grant,
            "an admitted policy cannot reuse its axes in another frame");
    f.step(ExecutionEvent::interrupted);
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "choose a contract");
        const std::string_view category(argv[1]);
        if (category == "ground")
            arc(true);
        else if (category == "volume")
            arc(false);
        else if (category == "collision")
            collision();
        else if (category == "fences")
            fences();
        else if (category == "observations")
            observations();
        else if (category == "context-journeys") {
            for (const bool persistent : {false, true})
                for (const bool ground : {false, true})
                    ownerArc(persistent, false, true, true, ground);
        } else if (category == "context-capabilities") {
            ownerCapability(true);
            orientedOpening();
        } else if (category == "context-epochs")
            ownerEpochs(true);
        else if (category == "owner-plan")
            ownerArc(false);
        else if (category == "owner-session")
            ownerArc(true);
        else if (category == "owner-world-pose") {
            ownerArc(false, false, true);
            ownerArc(true, false, true);
        } else if (category == "owner-profile")
            ownerProfile();
        else if (category == "owner-capability")
            ownerCapability();
        else if (category == "owner-epochs")
            ownerEpochs();
        else if (category == "velocity-plan")
            ownerArc(false, true);
        else if (category == "velocity-session")
            ownerArc(true, true);
        else if (category == "velocity-stop")
            velocityStop();
        else if (category == "look-ahead-plan")
            lookAheadArc(false);
        else if (category == "look-ahead-session")
            lookAheadArc(true);
        else if (category == "look-ahead-epochs")
            lookAheadEpochs();
        else if (category == "independent-plan")
            independentArc(false);
        else if (category == "independent-session")
            independentArc(true);
        else if (category == "independent-observations")
            independentObservations();
        else if (category == "independent-collision")
            independentCollision();
        else if (category == "independent-limits")
            independentLimits();
        else if (category == "adaptive-facing-plan")
            adaptiveArc(false);
        else if (category == "adaptive-facing-session")
            adaptiveArc(true);
        else if (category == "adaptive-facing-refusals")
            adaptiveRefusals();
        else if (category == "adaptive-guide-facing") {
            adaptiveGuideFacing(false);
            adaptiveGuideFacing(true);
        } else if (category == "adaptive-guide-avoidance") {
            adaptiveAvoidance(false, true, false, false, true);
            adaptiveAvoidance(true, false, false, false, true);
        } else if (category == "adaptive-avoidance-plan")
            adaptiveAvoidance(false);
        else if (category == "adaptive-avoidance-session")
            adaptiveAvoidance(true);
        else if (category == "adaptive-avoidance-refusals")
            adaptiveAvoidanceRefusals();
        else if (category == "adaptive-avoidance-planar")
            adaptiveAvoidance(false, true);
        else if (category == "conditional-avoidance") {
            adaptiveAvoidance(false, true, true);
            adaptiveAvoidance(true, false, true);
        } else if (category == "program-facing") {
            programFacing(false);
            programFacing(true);
            programFacing(false, true);
            programFacing(true, true);
        } else if (category == "program-facing-refusals") {
            programFacingRefusals();
        } else if (category == "program-facing-avoidance") {
            adaptiveAvoidance(false, true, false, true);
            adaptiveAvoidance(true, false, false, true);
        } else if (category == "adaptive-avoidance-permits") {
            adaptiveAvoidancePermit(true);
            adaptiveAvoidancePermit(false);
        } else
            require(false, "unknown contract");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
