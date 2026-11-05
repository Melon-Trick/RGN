// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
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
        return frame;
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    PathSteeringObservationResult observeSteering(const MovementObservation& o,
                                                  WorkContext&) override {
        ++observations;
        require(o.state == current.state && o.version == current.version, "observe physical state");
        const auto angle = decode(o.state.hostState);
        const auto motion =
            expireAt == observations
                ? std::optional{SteeringTargetMotion{{}, frame, {39, 1}, o.time - 1, o.time - tick}}
                : std::nullopt;
        return {MovementStatus::ready,
                PathSteeringObservation{
                    o.body,
                    source,
                    o.version - (staleAt == observations),
                    {basis(angle.angle) * -1, normal * angle.speed, {frame, o.time}},
                    center,
                    motion}};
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
        require(input.guideEndpoint && input.velocity && input.angularVelocity && input.facing,
                "all steering axes are resolved with the fixed guide endpoint");
        auto endpoint = *input.guideEndpoint;
        const auto a = decode(input.observation.state.hostState);
        const auto w = dot(*input.angularVelocity, normal);
        require((*input.angularVelocity - normal * w).length() < error, "angular frame");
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
        receipt = ExecutionReceipt{
            grant, command.sequence(), ExecutionReceiptStatus::applied, {}, current};
        return *receipt;
    }
    ExecutionReceipt reconcile(SourceRevision id, std::uint64_t sequence, WorkContext&) override {
        if (receipt && id == receipt->execution && sequence == receipt->sequence)
            return *receipt;
        return {id, sequence, ExecutionReceiptStatus::unknown, {}, {}};
    }

    Vec3 normal, center;
    MovementObservation current;
    double obstacleRadius{};
    unsigned observations{}, resolutions{}, sweeps{}, staleAt{}, expireAt{};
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
    explicit Fixture(bool ground = true, bool obstacle = false) : host(ground) {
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
    OrbitHost host;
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

void arc(bool ground) {
    Fixture f(ground);
    f.install(f.build());
    double maximumRadiusError{}, maximumFacingError{};
    for (std::size_t i = 0; i < f.states.size() - 1; ++i) {
        f.step(ExecutionEvent::began);
        for (unsigned j = 0; j < 2; ++j) {
            const bool final = i + 2 == f.states.size() && j == 1;
            f.step(final ? ExecutionEvent::completed : ExecutionEvent::advanced);
            const auto offset = f.host.current.state.position - f.host.center;
            const auto direction = *offset.unit();
            const auto heading = f.host.basis(decode(f.host.current.state.hostState).angle);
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
    require(maximumRadiusError < .20 && maximumFacingError < .48
                && (f.host.current.state.position - f.states.front().position).length() > 2
                && f.host.current.state.hostState == f.states.back().hostState
                && f.host.observations == 3 && f.host.sweeps == 4,
            "physical arc keeps measured range, facing, and the final fence");
    std::printf("arc radius_error=%.6f facing_error=%.6f work=%llu\n",
                maximumRadiusError,
                maximumFacingError,
                static_cast<unsigned long long>(f.work.used()));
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
        else
            require(false, "unknown contract");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
