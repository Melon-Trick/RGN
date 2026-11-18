// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include "box_world.h"
#include "force_trace_guard.h"
#include "player_input.h"
#include <rgn/motion/avoidance.h>
#include <rgn/movement/engagement.h>
#include <rgn/support/interval_arithmetic.h>
#include <algorithm>

namespace rgn::studio::simulation {
class GroundContacts {
public:
    virtual ~GroundContacts() = default;
    virtual double plane() const noexcept = 0;
    virtual std::optional<MovementSupport> contact(Vec3 position, Vec3 velocity) const = 0;
    virtual bool covers(const Aabb&) const = 0;
};
enum class ForceConstraint {
    support,
    freeSpace,
    mixedContacts
};
struct ForceBodySettings {
    ForceBodySettings(double mass,
                      double force,
                      double impulse,
                      double braking,
                      double contactTime,
                      double contactPosition,
                      double impulseError,
                      std::size_t samplingBytes,
                      ForceConstraint constraint,
                      double settlingError)
        : mass(mass), maximumForce(force), maximumImpulseSpeed(impulse),
          brakingAcceleration(braking), contactTimeTolerance(contactTime),
          contactPositionTolerance(contactPosition), impulseSpeedTolerance(impulseError),
          samplingBytes(samplingBytes), constraint(constraint),
          settlingSpeedTolerance(settlingError) {}
    double mass, maximumForce, maximumImpulseSpeed, brakingAcceleration, contactTimeTolerance,
        contactPositionTolerance, impulseSpeedTolerance;
    std::size_t samplingBytes;
    ForceConstraint constraint;
    double settlingSpeedTolerance;
    bool valid() const noexcept {
        const auto nonnegative = [](double v) { return std::isfinite(v) && v >= 0; };
        return std::isfinite(mass) && mass > 0 && nonnegative(maximumForce)
               && nonnegative(maximumImpulseSpeed) && std::isfinite(brakingAcceleration)
               && brakingAcceleration > 0 && nonnegative(contactTimeTolerance)
               && nonnegative(contactPositionTolerance) && nonnegative(impulseSpeedTolerance)
               && nonnegative(settlingSpeedTolerance)
               && (constraint == ForceConstraint::support
                   || constraint == ForceConstraint::freeSpace
                   || constraint == ForceConstraint::mixedContacts);
    }
};
// Independent physical trajectory: integrals of actual acceleration/jerk from
// actual initial state, NEVER model positions/velocities. Bounds use scalar
// interval arithmetic over Newton's polynomial, not the model's Bezier kernel.
struct ForceMotion {
    Vec3 position, velocity, acceleration, jerk;
    double originTime{};
    bool stationary() const noexcept {
        return velocity == Vec3{} && acceleration == Vec3{} && jerk == Vec3{};
    }
    MovementSample sample(double time) const {
        // Exact constant polynomial, never a tolerance-based frozen body. Fixed
        // 3D data: O(1) time/temporary/retained storage, no allocations. World,
        // body sweep and budget checks still belong to the caller and are not
        // cached/skipped. Excludes those callback/allocator costs.
        if (stationary() && std::isfinite(time) && std::isfinite(originTime))
            return {position, {}, {}, 0};
        const auto t = time - originTime, t2 = t * t * .5, t3 = t * t * t * (1. / 6);
        return {position + velocity * t + acceleration * t2 + jerk * t3,
                velocity + acceleration * t + jerk * (t * t * .5),
                acceleration + jerk * t,
                0};
    }
    std::optional<Aabb> bounds(double begin, double end) const {
        if (!std::isfinite(begin) || !std::isfinite(end) || !std::isfinite(originTime)
            || begin > end)
            return {};
        if (stationary())
            return Aabb::fromCorners(
                position,
                position); // Exact whole-interval bound; body extent is added by geometry queries.
        using namespace rgn::interval_detail;
        const Interval t{down(begin - originTime), up(end - originTime)};
        if (!t.valid())
            return {};
        // Square extrema come from the closest/farthest endpoints from
        // zero, and the cube is monotone. Share two endpoint squares and
        // round each product outwards. O(1) time and scratch for a 3D
        // polynomial, no retained state. Sweep and contact checks are
        // separate. Overflow still refuses an enclosure.
        const auto leftSquare = t.lo * t.lo;
        const auto rightSquare = t.hi * t.hi;
        const Interval square{t.lo > 0   ? std::max(0., down(leftSquare))
                              : t.hi < 0 ? std::max(0., down(rightSquare))
                                         : 0.,
                              up(std::max(leftSquare, rightSquare))};
        const Interval cube{t.lo == 0 ? 0. : down(t.lo * (t.lo < 0 ? up(leftSquare) : square.lo)),
                            t.hi == 0 ? 0. : up(t.hi * (t.hi < 0 ? square.lo : up(rightSquare)))};
        const auto t2 = scale(square, .5), t3 = scale(cube, 1. / 6);
        const auto axis = [&](double p, double v, double a, double j) {
            return translated(add(add(scale(t, v), scale(t2, a)), scale(t3, j)), p);
        };
        const auto x = axis(position.x, velocity.x, acceleration.x, jerk.x),
                   y = axis(position.y, velocity.y, acceleration.y, jerk.y),
                   z = axis(position.z, velocity.z, acceleration.z, jerk.z);
        if (!x.valid() || !y.valid() || !z.valid())
            return {};
        return Aabb::fromCorners({x.lo, y.lo, z.lo}, {x.hi, y.hi, z.hi});
    }

private:
    static rgn::interval_detail::Interval scale(rgn::interval_detail::Interval value,
                                                double coefficient) {
        using namespace rgn::interval_detail;
        if (!value.valid() || !std::isfinite(coefficient))
            return invalid();
        if (coefficient == 0 || zero(value))
            return {0, 0};
        // Fixed coefficient: two endpoint products and O(1) space. A
        // negative coefficient reverses endpoint order.
        if (coefficient < 0)
            std::swap(value.lo, value.hi);
        return {down(value.lo * coefficient), up(value.hi * coefficient)};
    }
};
struct ForceTrajectory final : MovementTrajectory, YawSweep {
    const ForceMotion& motion;
    double first, last;
    const YawPhase* yaw;
    ForceTrajectory(const ForceMotion& motion,
                    double first,
                    double last,
                    const YawPhase* yaw = nullptr)
        : motion(motion), first(first), last(last), yaw(yaw) {}
    double duration() const noexcept override {
        return last - first;
    }
    MovementSampleResult sample(double time) override {
        return {MovementStatus::ready, sampleAt(absoluteTime(time))};
    }
    MovementBoundsResult bounds(double a, double b) override {
        return {MovementStatus::ready, motion.bounds(absoluteTime(a), absoluteTime(b))};
    }
    MovementSample sampleAt(double time) const noexcept {
        auto sample = motion.sample(time);
        if (yaw)
            sample.hostState = yaw->stateAt(time);
        return sample;
    }
    std::optional<YawRange> yawRange(double begin, double end) const noexcept override {
        if (!yaw || !(begin >= 0 && begin <= end && end <= duration()))
            return {};
        return yaw->yawRange(absoluteTime(begin), absoluteTime(end));
    }

private:
    double absoluteTime(double time) const noexcept {
        return yaw && time == duration() ? last : first + time;
    }
};
// A prepared brake and its stationary continuation use the same force
// polynomial for the proof and the actual brake ticks.
class ForceStop final : public MovementContingency {
public:
    const MovementContingencyDescription& description() const noexcept override {
        return description_;
    }
    MovementBoundsResult bounds(double begin, double end, WorkContext& work) const override {
        if (!std::isfinite(begin) || !std::isfinite(end) || begin < description_.switchOffset
            || end < begin || end > description_.coverage)
            return {MovementStatus::invalidInput, {}};
        if (!work.work.consume(1))
            return {MovementStatus::workLimit, {}};
        // After the analytic braking event the center is constant. Clamping
        // to that event includes the hold in O(1) time and scratch, no storage
        // per time slab. The caller still adds geometry and tracking margin.
        auto bound = envelope(interval_detail::down(begin - description_.switchOffset),
                              interval_detail::up(end - description_.switchOffset));
        return {bound ? MovementStatus::ready : MovementStatus::numericRange, bound};
    }

private:
    friend class ForceHost;
    friend class ForceGroup;
    ForceStop(MovementContingencyDescription description,
              MovementState start,
              ForceMotion motion,
              Vec3 force,
              double duration)
        : description_(std::move(description)), start_(start), motion_(motion), force_(force),
          duration_(duration) {}
    std::optional<Aabb> envelope(double begin, double end) const {
        return envelope(motion_, duration_, begin, end);
    }
    MovementSample sample(double offset) const {
        return sample(motion_, duration_, offset);
    }
    static std::optional<Aabb>
    envelope(const ForceMotion& motion, double duration, double begin, double end) {
        return motion.bounds(std::clamp(begin, 0., duration), std::clamp(end, 0., duration));
    }
    static MovementSample sample(const ForceMotion& motion, double duration, double offset) {
        auto state = motion.sample(std::min(offset, duration));
        if (offset >= duration) {
            state.velocity = {};
            state.acceleration = {};
        }
        return state;
    }
    struct Window final : MovementTrajectory {
        Window(const ForceStop& stop, double first, double last, double step)
            : Window(stop.motion_, stop.duration_, first, last, step) {}
        Window(const ForceMotion& motion, double rest, double first, double last, double step)
            : motion(motion), rest(rest), first(first), last(last), step(step) {}
        double duration() const noexcept override {
            return step;
        }
        MovementSampleResult sample(double time) override {
            return {MovementStatus::ready,
                    ForceStop::sample(motion, rest, time == step ? last : first + time)};
        }
        MovementBoundsResult bounds(double begin, double end) override {
            auto box = ForceStop::envelope(motion,
                                           rest,
                                           interval_detail::down(first + begin),
                                           interval_detail::up(end == step ? last : first + end));
            return {box ? MovementStatus::ready : MovementStatus::numericRange, box};
        }
        const ForceMotion& motion;
        double rest, first, last, step;
    };
    MovementContingencyDescription description_;
    MovementState start_;
    ForceMotion motion_;
    Vec3 force_;
    double duration_;
};

// The caller owns the immutable stops and pointer array through the permit's
// physical release. A window stores no copies and makes no allocation.
class ForceStopWindow final : public MovementContingencyWindow {
public:
    static std::optional<ForceStopWindow> build(SourceRevision revision,
                                                std::span<const ForceStop* const> stops,
                                                WorkBudget& work) noexcept {
        if (!revision.identity || !revision.revision || stops.empty())
            return {};
        std::optional<double> previous;
        // S declared stops: O(S) validation, O(1) storage, no allocation.
        for (const auto* stop : stops) {
            if (!work.consume(1) || !stop)
                return {};
            const auto& description = stop->description();
            const auto time = switchTime(*stop);
            if (description.revision == revision || !std::isfinite(time)
                || time - description.observation.time != description.switchOffset
                || (previous && time <= *previous))
                return {};
            previous = time;
        }
        return ForceStopWindow(revision, stops);
    }

    SourceRevision revision() const noexcept override {
        return revision_;
    }
    std::size_t size() const noexcept override {
        return stops_.size();
    }
    const ForceStop& branch(std::size_t index) const noexcept override {
        return *stops_[index];
    }

    const ForceStop*
    select(double clock, std::optional<double> selected, WorkBudget& work) const noexcept {
        const auto target = selected.value_or(clock);
        if (!std::isfinite(target))
            return nullptr;
        // Lower bound over S verified clock boundaries. O(log(S+1)) charged
        // comparisons and O(1) scratch. An active branch requires an exact key.
        std::size_t first = 0, end = stops_.size();
        while (first < end) {
            if (!work.consume(1))
                return nullptr;
            const auto middle = first + (end - first) / 2;
            if (switchTime(*stops_[middle]) < target)
                first = middle + 1;
            else
                end = middle;
        }
        if (first == stops_.size() || (selected && switchTime(*stops_[first]) != target))
            return nullptr;
        return stops_[first];
    }

private:
    ForceStopWindow(SourceRevision revision, std::span<const ForceStop* const> stops)
        : revision_(revision), stops_(stops) {}
    static double switchTime(const ForceStop& stop) noexcept {
        const auto& description = stop.description();
        return description.observation.time + description.switchOffset;
    }
    SourceRevision revision_;
    std::span<const ForceStop* const> stops_;
};

// Owner-thread hooks. An accepted phase retains its dependencies before the
// effect. Advance checks run after physical preparation, immediately before
// writing state. Hooks must not reenter the host or change the world.
class ForceCoordination {
public:
    virtual ~ForceCoordination() = default;
    virtual ExecutionProblem
    admit(const MovementCommand&, const MovementObservation&, WorkContext&) = 0;
    // A composed regional transfer needs a proof over the actual force trace.
    // Implementations commit only after all trace and freshness checks pass.
    virtual ExecutionProblem admitRegional(const MovementCommand&,
                                           const MovementObservation&,
                                           MovementTrajectory&,
                                           WorkContext&) {
        return {ExecutionIssue::movementFailure,
                MovementStatus::unsupported,
                MovementRefusal::capability};
    }
    virtual ExecutionProblem advance(const MovementCommand&,
                                     const MovementObservation&,
                                     double,
                                     WorkContext&,
                                     const MovementObservation* preparedPeer = nullptr) = 0;
    virtual std::optional<double> protectUntil(const MovementObservation&) const noexcept = 0;
    virtual const ForceStop*
    contingency(const MovementObservation&, std::optional<double>, WorkBudget&) const noexcept {
        return nullptr;
    }
    virtual void completed(const MovementCommand&, const MovementObservation&) noexcept = 0;
};

class ForceGroup;
class ForcePermitCoordination;
class ForceSteeringWorld;
struct ForceLocalSettings {
    SourceRevision frame;
    std::uint64_t boundaryIdentity;
    double maximumBrakeDuration;
};
class ForceRegionalCoverage {
public:
    virtual ~ForceRegionalCoverage() = default;
    // Owner-thread, read-only. A live revision certifies the corresponding
    // host coverage lease; scene_ still validates whole-body trajectories.
    virtual bool current(SourceRevision) const noexcept = 0;
};
struct ForceRegionalSettings {
    const ForceRegionalCoverage& coverage;
    std::uint64_t permitIdentity;
    double maximumBrakeDuration;
    double frontierPositionTolerance, frontierVelocityTolerance;
    enum class Mode {
        direct,
        coordinatedRest
    };
    Mode mode{Mode::direct};
};
struct ForceRegionalPassage {
    SourceRevision permit, execution, from, to;
    MovementState frontier;
};
class ForceHost final : public MovementCommandTarget {
    struct RegionalBoundary {
        SourceRevision permit, from, to;
        MovementObservation observation;
    };
    struct StepPreparation {
        const MovementObservation* peer{};
        std::optional<MovementObservation> completion;
    };

public:
    ForceHost(ForceWorld& scene,
              const GroundContacts& contacts,
              MovementBody body,
              MovementState initial,
              ForceBodySettings settings,
              ForceCoordination* coordination = nullptr,
              const ForceGroup* group = nullptr,
              const ForceTraceGuard* traceGuard = nullptr,
              std::optional<ForceLocalSettings> local = {},
              const PlanarPlayerInput* playerInput = nullptr,
              std::optional<ForceRegionalSettings> regional = {})
        : scene_(scene), contacts_(contacts), identity_(body), settings_(settings),
          coordination_(coordination), group_(group), traceGuard_(traceGuard), local_(local),
          playerInput_(playerInput), regional_(regional), state_{initial} {}
    double horizontalGain{1}; // Explicit test fault injection, not product configuration.
    std::uint64_t appliedCommands{}, physicsSteps{}, normalContacts{};
    MovementObservation snapshot() const {
        return {
            identity_, scene_.revision(), state_.version, state_.clock, state_.body, state_.owner};
    }
    Vec3 appliedForce() const noexcept {
        return state_.appliedForce;
    }
    PlayerKeys playerKeys() const noexcept {
        return state_.playerKeys;
    }
    ExecutionProblem physicsProblem() const noexcept {
        return state_.lastPhysicsProblem;
    }
    const std::optional<ExecutionReceipt>& latestReceipt() const noexcept {
        return state_.receipt;
    }
    std::optional<SourceRevision>
    externalDepartureRefusal(const ExecutionReceipt& receipt) const noexcept {
        const auto& cached = state_.receipt;
        if (receipt.status != ExecutionReceiptStatus::declined || !cached
            || cached->status != receipt.status || cached->execution != receipt.execution
            || cached->sequence != receipt.sequence || !traceGuard_
            || traceGuard_->boundsRevision() != state_.externalDepartureRefusal)
            return {};
        return state_.externalDepartureRefusal;
    }
    // Register only one staged successor. A new proof at an observed
    // frontier replaces the old permission after the new brake is validated.
    ExecutionProblem offerRegionalContinuation(const ForceRegionalPassage&, WorkContext&);
    bool revokeRegionalContinuation(SourceRevision) noexcept;
    std::optional<ForceStop> prepareStop(const MovementEngagement& engagement,
                                         SourceRevision revision,
                                         double switchOffset,
                                         double coverage,
                                         WorkContext& context) {
        const auto observed = snapshot();
        const auto& anchor = engagement.observation();
        if (!context.work.consume(1) || !state_.active || state_.stop || traceGuard_
            || !settings_.valid() || settings_.constraint == ForceConstraint::mixedContacts
            || !revision.identity || !revision.revision || !std::isfinite(switchOffset)
            || !std::isfinite(coverage) || switchOffset < 0 || switchOffset >= coverage
            || coverage > engagement.remaining() || anchor.body.value != observed.body.value
            || anchor.owner != observed.owner || anchor.source != observed.source
            || anchor.version != observed.version || anchor.time != observed.time
            || anchor.state != observed.state || engagement.receiptSequence() != state_.lastSequence
            || state_.active->candidate().program().contact == MovementContact::takeoffAndLanding)
            return {};
        const auto switchTime = state_.clock + switchOffset,
                   phaseTime = state_.elapsed + switchOffset;
        if (!std::isfinite(switchTime) || switchTime - state_.clock != switchOffset
            || phaseTime - state_.elapsed != switchOffset)
            return {};
        const auto sample = state_.motion.sample(phaseTime);
        const MovementState initial{sample.position,
                                    sample.velocity,
                                    support(sample.position, sample.velocity),
                                    sample.hostState};
        const auto available = coverage - switchOffset;
        const auto plan = prepareHeldBrake(initial, switchTime, available, context);
        if (!plan || state_.version != observed.version || scene_.revision() != observed.source)
            return {};
        return ForceStop({revision, observed, engagement.receiptSequence(), switchOffset, coverage},
                         initial,
                         plan->motion,
                         plan->force,
                         plan->duration);
    }
    // Owner-thread scene publication only, after independently admitting the
    // unchanged physical body in the replacement world. No pose/time reset and
    // no active command can cross that boundary. Support IDs are world-local.
    bool canPublishScene() const noexcept {
        return !state_.owner && !state_.active && !state_.stop && !protection()
               && state_.body.velocity == Vec3{}
               && state_.version != std::numeric_limits<std::uint64_t>::max();
    }
    void publishedScene(std::optional<MovementSupport> support,
                        ForceBodySettings settings) noexcept {
        state_.body.support = support;
        settings_ = settings;
        state_.receipt.reset();
        state_.brake.reset();
        state_.nominal.reset();
        state_.playerKeys = {};
        ++state_.version;
    }
    MovementObservation observe(MovementBody body, WorkContext& context) override {
        requirePhysics(body.value == identity_.value && context.work.consume(1),
                       "physical observation budget/body");
        return snapshot();
    }
    ExecutionReceipt
    reconcile(SourceRevision execution, std::uint64_t sequence, WorkContext& context) override {
        if (!context.work.consume(1))
            return {execution,
                    sequence,
                    ExecutionReceiptStatus::unknown,
                    {ExecutionIssue::movementFailure, MovementStatus::workLimit},
                    {}};
        if (state_.receipt && state_.receipt->execution == execution
            && state_.receipt->sequence == sequence)
            return *state_.receipt;
        return {execution, sequence, ExecutionReceiptStatus::unknown, {}, {}};
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& context) override {
        const auto before = state_.version;
        try {
            return dispatch(command, context);
        } catch (const std::bad_alloc&) {
            if (state_.version == before)
                return declined(
                    command, {ExecutionIssue::movementFailure, MovementStatus::allocationFailure});
        } catch (...) {
            if (state_.version == before)
                return declined(command,
                                {ExecutionIssue::movementFailure,
                                 context.work.exhausted() ? MovementStatus::workLimit
                                                          : MovementStatus::callbackFailure});
        }
        // Effects occurred before failure: no rollback/no-effects claim.
        state_.receipt = ExecutionReceipt{
            command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
        return *state_.receipt;
    }

private:
    ExecutionReceipt dispatch(const MovementCommand& command,
                              WorkContext& context,
                              StepPreparation* preparation = nullptr) {
        if (state_.receipt && state_.receipt->execution == command.execution()
            && state_.receipt->sequence == command.sequence())
            return *state_.receipt;
        if (group_)
            return {command.execution(),
                    command.sequence(),
                    ExecutionReceiptStatus::unknown,
                    {ExecutionIssue::movementFailure,
                     MovementStatus::unsupported,
                     MovementRefusal::capability},
                    {}};
        // One retained receipt, O(1) time/storage. An older command of this
        // grant has no cached outcome: report unknown WITHOUT replacing the
        // current receipt or reapplying effects. No unbounded command history.
        if ((state_.owner == command.execution()
             || (state_.receipt && state_.receipt->execution == command.execution()))
            && command.sequence() <= state_.lastSequence)
            return {
                command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
        if (command.before().body.value != identity_.value)
            return declined(command, {ExecutionIssue::invalidInput});
        if (command.steeringBoundary() && !local_)
            return declined(command,
                            {ExecutionIssue::movementFailure,
                             MovementStatus::unsupported,
                             MovementRefusal::capability});
        if (command.kind() == MovementCommandKind::begin)
            return begin(command, context);
        if (state_.owner != command.execution())
            return declined(command, {ExecutionIssue::ownership});
        if (command.sequence() != state_.lastSequence + 1)
            return declined(command, {ExecutionIssue::invalidInput});
        state_.lastSequence =
            command.sequence(); // Ordered refusal consumes a message, not a physical effect.
        state_.playerKeys = {};
        if (!context.work.consume(1))
            return declined(command, {ExecutionIssue::movementFailure, MovementStatus::workLimit});
        if (command.kind() == MovementCommandKind::interrupt) {
            if (!state_.active || command.coordination() != state_.active->coordination()
                || command.steeringBoundary() != state_.active->steeringBoundary())
                return declined(command, {ExecutionIssue::invalidInput});
            state_.stop = command;
            state_.receipt = ExecutionReceipt{
                command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
            return *state_.receipt;
        }
        if (const auto problem = regionalCommandProblem(command);
            problem.issue != ExecutionIssue::none)
            return declined(command, problem);
        if (command.kind() == MovementCommandKind::retarget) {
            if (!state_.active || state_.stop || protection() || coordination_ || local_
                || traceGuard_ || group_ || scene_.yawActuator() || command.coordination()
                || command.regionalRevision() || command.regionalContinuation()
                || command.steeringBoundary())
                return declined(command,
                                {ExecutionIssue::movementFailure,
                                 MovementStatus::unsupported,
                                 MovementRefusal::capability});
            const auto& old = *state_.active;
            if (command.model() != old.model() || command.begin() != state_.elapsed
                || command.end() != 0 || command.before().time != state_.clock
                || command.before().owner != state_.owner
                || command.releasesAtPhaseEnd() != old.releasesAtPhaseEnd()
                || state_.elapsed >= old.candidate().request().duration
                || !command.model()->permitsRetarget(
                    old.candidate(), state_.elapsed, command.candidate()))
                return declined(command,
                                {ExecutionIssue::movementFailure,
                                 MovementStatus::unsupported,
                                 MovementRefusal::capability});
            // O(1) transaction metadata, with no replay of elapsed effects.
            // begin performs the existing force/model/body checks before the
            // replacement is applied; refusal leaves old motion/owner intact.
            return begin(command, context, true);
        }
        if (command.kind() == MovementCommandKind::transition) {
            if (!state_.active || state_.elapsed != state_.active->candidate().request().duration)
                return declined(command, {ExecutionIssue::invalidInput});
            return begin(command, context, true);
        }
        if (command.kind() != MovementCommandKind::advance)
            return declined(command, {ExecutionIssue::invalidInput});
        if (command.before().version != state_.version)
            return declined(command, {ExecutionIssue::staleObservation});
        if (scene_.revision() != command.candidate().sourceRevision()
            || command.model()->revision() != command.candidate().modelRevision())
            return declined(command, {ExecutionIssue::movementFailure, MovementStatus::stale});
        if (!state_.active || command.coordination() != state_.active->coordination()
            || command.steeringBoundary() != state_.active->steeringBoundary()
            || command.begin() != state_.elapsed || command.end() <= state_.elapsed
            || command.end() > state_.active->candidate().request().duration)
            return declined(command, {ExecutionIssue::invalidInput});
        auto end = command.end();
        if (command.phaseFinal() && !landingTime(end))
            return declined(command, {ExecutionIssue::movementFailure, MovementStatus::refused});
        std::optional<Brake> regionalBrake;
        if (command.regionalContinuation()) {
            regionalBrake = prepareRegionalFrontier(command, end, context);
            if (!regionalBrake)
                return declined(command, state_.lastPhysicsProblem);
        }
        const auto advanced = playerInput_ ? advancePlayer(command, end, context)
                                           : advance(state_.motion,
                                                     state_.elapsed,
                                                     end,
                                                     &command.candidate(),
                                                     context,
                                                     &command,
                                                     {},
                                                     preparation);
        if (!advanced)
            return declined(command, state_.lastPhysicsProblem);
        state_.elapsed = command.end();
        if (state_.nominal)
            state_.nominal->version = state_.version;
        state_.lastSequence = command.sequence();
        ++appliedCommands;
        if (regionalBrake) {
            regionalBrake->version = state_.version;
            state_.brake = std::move(regionalBrake);
            const auto& offer = *state_.regionalOffer;
            state_.regionalBoundary.emplace(
                RegionalBoundary{offer.permit, offer.from, offer.to, snapshot()});
        }
        if (command.phaseFinal() && !finishContact(command.candidate()))
            return appliedProblem(command, {ExecutionIssue::deviation});
        if (command.phaseFinal() && traceGuard_ && !local_) {
            // The admitted analytic rest event, within settling tolerance.
            state_.body.velocity = {};
        }
        if (command.phaseFinal() && coordination_) {
            if (preparation)
                preparation->completion = snapshot();
            else
                coordination_->completed(command, snapshot());
        }
        if (command.final()) {
            settleForce();
            state_.owner.reset();
            state_.active.reset();
            state_.yaw.reset();
            state_.nominal.reset();
            state_.localProof.reset();
            if (regional_)
                clearRegional();
        }
        if (regionalBrake)
            state_.regionalBoundary->observation = snapshot();
        return appliedProblem(command, {});
    }

public:
    // Host-owned physical continuation while cancellation is pending. It may
    // finish an airborne committed primitive, then brake on a supported surface.
    // No kernel grant renewal, target-position snap or instantaneous zero speed.
    void safetyTick(double step, WorkContext& context) {
        requirePhysics(!group_, "group interruption requires a synchronized tick");
        state_.lastPhysicsProblem = {};
        checkPhysical(state_.stop && state_.active && std::isfinite(step) && step > 0,
                      {ExecutionIssue::invalidInput},
                      "pending physical interruption");
        checkPhysical(context.work.consume(1),
                      {ExecutionIssue::movementFailure, MovementStatus::workLimit},
                      "physical safety budget");
        if (state_.yaw) {
            continueYawStop(step, context);
            return;
        }
        if (local_) {
            continueLocalStop(step, context);
            return;
        }
        const auto held = protection();
        if (state_.regionalBoundary && !held) {
            continueRegionalStop(step, context);
            return;
        }
        if (traceGuard_ && !traceGuard_->observationsAvailable(state_.clock)) {
            continueRetainedNominal(step, context);
            return;
        }
        const bool mixed = settings_.constraint == ForceConstraint::mixedContacts;
        if (mixed)
            checkPhysical(scene_.revision() == state_.active->candidate().sourceRevision()
                              && state_.active->model()->revision()
                                     == state_.active->candidate().modelRevision(),
                          {ExecutionIssue::movementFailure, MovementStatus::stale},
                          "mixed interruption source changed");
        const auto duration = state_.active->candidate().request().duration;
        if (held || (state_.active->coordination() && state_.elapsed < duration)) {
            const auto interval = held ? std::min(step, *held - state_.clock) : step;
            if (interval > 0) {
                checkPhysical(scene_.revision() == state_.active->candidate().sourceRevision()
                                  && state_.active->model()->revision()
                                         == state_.active->candidate().modelRevision(),
                              {ExecutionIssue::movementFailure, MovementStatus::stale},
                              "protected interruption source changed");
                const auto selected =
                    state_.branch ? std::optional(state_.branch->switchTime) : std::nullopt;
                const auto* branch =
                    held ? coordination_->contingency(snapshot(), selected, context.work) : nullptr;
                checkPhysical(!context.work.exhausted(),
                              {ExecutionIssue::movementFailure, MovementStatus::workLimit},
                              "contingency selection budget");
                if (!continueContingency(branch, held.value_or(state_.clock), interval, context)
                    && state_.elapsed < duration)
                    continueForStop(interval, context);
            }
            return;
        }
        const auto wasMoving = state_.body.velocity != Vec3{};
        // A committed descent may finish only from its proved state. One
        // polynomial evaluation is O(1) work and scratch. If an impulse
        // changed the state, the brake validates a new sweep from observation.
        bool continueDescent = false;
        if (mixed && !state_.body.support && state_.active->candidate().request().terminal.support
            && state_.elapsed < duration) {
            const auto nominal = state_.motion.sample(state_.elapsed);
            continueDescent = nominal.position == state_.body.position
                              && nominal.velocity == state_.body.velocity
                              && nominal.hostState == state_.body.hostState;
        }
        if (continueDescent) {
            continueForStop(step, context);
        } else if (settings_.constraint == ForceConstraint::freeSpace || mixed) {
            if (wasMoving)
                brakeStep(step, context);
            else
                validateRest(context);
        } else if (!state_.body.support) {
            continueForStop(step, context);
        } else if (state_.body.velocity.length() > 0) {
            const auto speed = state_.body.velocity.length();
            const auto direction = state_.body.velocity.unit();
            requirePhysics(bool(direction), "physical braking direction");
            const auto time = std::min(step, speed / settings_.brakingAcceleration);
            ForceMotion brake{state_.body.position,
                              state_.body.velocity,
                              *direction * (-settings_.brakingAcceleration),
                              {},
                              0};
            const auto envelope = brake.bounds(0, time);
            requirePhysics(envelope && contacts_.covers(*envelope), "braking support coverage");
            requirePhysics(advance(brake, 0, time, state_.active->candidate(), context),
                           "braking collision");
            if (time == speed / settings_.brakingAcceleration)
                state_.body.velocity = {}; // Analytic zero-speed event, after finite deceleration.
        }
        if ((state_.body.support || usesAirControl(state_.body))
            && state_.body.velocity == Vec3{}) {
            if (traceGuard_ && wasMoving) {
                const ForceMotion rest{state_.body.position, {}, {}, {}};
                checkPhysical(checkTraceWithHold(rest, 0, context),
                              state_.lastPhysicsProblem,
                              "observed stop hold unproved");
            }
            completeStop();
        }
    }
    // Explicit host simulation, not a hidden navigation command or timer.
    // The free actuator stabilizes after arrival/release using bounded real
    // forces; callers choose every tick and supply the same physical grant.
    void idleTick(double step, WorkContext& context) {
        state_.lastPhysicsProblem = {};
        checkPhysical(!state_.owner && !state_.active && !state_.stop && std::isfinite(step)
                          && step > 0,
                      {ExecutionIssue::invalidInput},
                      "idle physical state/step");
        checkPhysical(usesAirControl(state_.body) && settings_.valid(),
                      {ExecutionIssue::invalidSettings},
                      "idle actuator capability");
        checkPhysical(context.work.consume(1),
                      {ExecutionIssue::movementFailure, MovementStatus::workLimit},
                      "physical idle budget");
        if (protection())
            return;
        if (state_.body.velocity != Vec3{}) {
            brakeStep(step, context);
            return;
        }
        const auto force = holdingForce();
        ForceMotion hold{state_.body.position,
                         state_.body.velocity,
                         (scene_.gravity() * settings_.mass + force) / settings_.mass,
                         {},
                         0};
        checkPhysical(advance(hold, 0, step, nullptr, context),
                      state_.lastPhysicsProblem,
                      "physical idle collision/coverage");
        state_.appliedForce = force;
    }
    void impulse(Vec3 impulse) {
        requirePhysics(!scene_.yawActuator(), "angular actuator does not admit external impulses");
        state_.body.velocity = state_.body.velocity + impulse;
        state_.nominal.reset();
        ++state_.version;
    }
    bool stopping() const noexcept {
        return bool(state_.stop);
    }

private:
    friend class ForceGroup;
    friend class ForcePermitCoordination;
    friend class ForceSteeringWorld;
    std::optional<double> protection() const noexcept {
        return coordination_ ? coordination_->protectUntil(snapshot()) : std::nullopt;
    }

    bool
    continueContingency(const ForceStop* stop, double deadline, double step, WorkContext& context) {
        if (!stop) {
            checkPhysical(!state_.branch,
                          {ExecutionIssue::movementFailure, MovementStatus::stale},
                          "active contingency disappeared");
            return false;
        }
        const auto& description = stop->description();
        const auto switchTime = description.observation.time + description.switchOffset;
        if (state_.branch) {
            checkPhysical(state_.branch->revision == description.revision
                              && state_.branch->switchTime == switchTime
                              && scene_.revision() == description.observation.source
                              && deadline <= description.observation.time + description.coverage,
                          {ExecutionIssue::movementFailure, MovementStatus::stale},
                          "active contingency changed");
        } else {
            if (state_.clock < switchTime) {
                // The scheduler must publish this boundary to the other actors
                // before giving the host another tick.
                continueForStop(std::min(step, switchTime - state_.clock), context);
                return true;
            }
            if (state_.clock > switchTime)
                return false; // The nominal protected program still covers a missed boundary.
            checkPhysical(
                state_.body == stop->start_ && scene_.revision() == description.observation.source
                    && deadline - switchTime >= stop->duration_
                    && deadline <= description.observation.time + description.coverage,
                {ExecutionIssue::movementFailure, MovementStatus::stale, MovementRefusal::coverage},
                "contingency boundary no longer matches");
        }
        const auto target = std::min(deadline, state_.clock + step);
        checkPhysical(target > state_.clock,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "contingency clock interval");
        ForceStop::Window path(
            *stop, state_.clock - switchTime, target - switchTime, target - state_.clock);
        checkPhysical(applyTrace(path, stop->sample(path.last), nullptr, context, &*state_.active),
                      state_.lastPhysicsProblem,
                      "contingency brake or hold refused");
        state_.branch = ActiveBranch{description.revision, switchTime};
        state_.appliedForce = path.last < stop->duration_                        ? stop->force_
                              : settings_.constraint == ForceConstraint::support ? Vec3{}
                                                                                 : holdingForce();
        return true;
    }

    void continueForStop(double step, WorkContext& context) {
        continueForStopUntil(
            std::min(state_.active->candidate().request().duration, state_.elapsed + step),
            context);
    }

    void continueForStopUntil(double requested, WorkContext& context) {
        auto end = requested;
        const bool final = requested == state_.active->candidate().request().duration;
        if (final)
            requirePhysics(landingTime(end), "physical interruption landing");
        checkPhysical(advance(state_.motion,
                              state_.elapsed,
                              end,
                              &state_.active->candidate(),
                              context,
                              &*state_.active),
                      state_.lastPhysicsProblem,
                      "physical interruption path");
        state_.elapsed = requested;
        if (final) {
            requirePhysics(finishContact(state_.active->candidate()),
                           "physical interruption contact");
            if (coordination_)
                coordination_->completed(*state_.active, snapshot());
        }
    }

    bool nominalMatches(double elapsed, double clock) const noexcept {
        if (!state_.nominal || state_.brake || !state_.active || !state_.owner
            || state_.nominal->version != state_.version
            || state_.active->candidate().sourceRevision() != scene_.revision()
            || state_.active->candidate().modelRevision() != state_.active->model()->revision()
            || traceGuard_->boundsRevision() != state_.nominal->bounds)
            return false;
        const auto sum = body_detail::sumBounds(state_.nominal->startedAt, elapsed);
        return sum.lo == clock && sum.hi == clock;
    }

    void continueRetainedNominal(double step, WorkContext& context) {
        checkPhysical(nominalMatches(state_.elapsed, state_.clock),
                      {ExecutionIssue::movementFailure, MovementStatus::stale},
                      "retained nominal proof invalid");
        const auto& candidate = state_.active->candidate();
        const auto duration = candidate.request().duration;
        if (state_.elapsed < duration) {
            const auto end = std::min(duration, state_.elapsed + step);
            const auto final = end == duration;
            checkPhysical(
                end > state_.elapsed
                    && (!final || state_.version < std::numeric_limits<std::uint64_t>::max() - 1),
                {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                "retained nominal interval exhausted");
            checkPhysical(
                advance(state_.motion, state_.elapsed, end, &candidate, context, nullptr, end),
                state_.lastPhysicsProblem,
                "retained nominal interval refused");
            state_.elapsed = end;
            state_.nominal->version = state_.version;
            if (!final)
                return;
            state_.body.velocity = {}; // Same analytic rest event as an ordinary final advance.
        }
        checkPhysical(state_.body.velocity == Vec3{},
                      {ExecutionIssue::deviation},
                      "retained nominal did not reach rest");
        completeStop();
    }

    void continueYawStop(double step, WorkContext& context) {
        const auto& candidate = state_.active->candidate();
        checkPhysical(scene_.revision() == candidate.sourceRevision()
                          && state_.active->model()->revision() == candidate.modelRevision(),
                      {ExecutionIssue::movementFailure, MovementStatus::stale},
                      "angular interruption source changed");
        const auto duration = candidate.request().duration;
        if (state_.elapsed < duration) {
            const auto end = std::min(duration, state_.elapsed + step);
            const auto final = end == duration;
            checkPhysical(
                end > state_.elapsed
                    && (!final || state_.version < std::numeric_limits<std::uint64_t>::max() - 1),
                {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                "angular interruption interval exhausted");
            checkPhysical(advance(state_.motion, state_.elapsed, end, candidate, context),
                          state_.lastPhysicsProblem,
                          "angular interruption sweep refused");
            state_.elapsed = end;
            if (!final)
                return;
        }
        checkPhysical(finishContact(candidate) && state_.body.velocity == Vec3{}
                          && state_.body.hostState == candidate.request().terminal.hostState,
                      {ExecutionIssue::deviation},
                      "angular interruption did not reach the admitted rest");
        completeStop();
    }

    void completeStop() {
        settleForce();
        checkPhysical(state_.version != std::numeric_limits<std::uint64_t>::max(),
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "physical version exhausted");
        state_.owner.reset();
        ++state_.version;
        state_.receipt = ExecutionReceipt{state_.stop->execution(),
                                          state_.stop->sequence(),
                                          ExecutionReceiptStatus::applied,
                                          {},
                                          snapshot(),
                                          state_.stop->coordination(),
                                          {},
                                          {},
                                          state_.stop->steeringBoundary()};
        state_.stop.reset();
        state_.active.reset();
        state_.yaw.reset();
        state_.brake.reset();
        state_.nominal.reset();
        state_.localProof.reset();
        if (regional_)
            clearRegional();
        state_.branch.reset();
    }

    void checkPhysical(bool value, const ExecutionProblem& problem, const char* message) {
        if (value)
            return;
        state_.lastPhysicsProblem = problem;
        if (state_.stop)
            state_.receipt = ExecutionReceipt{state_.stop->execution(),
                                              state_.stop->sequence(),
                                              ExecutionReceiptStatus::unknown,
                                              problem,
                                              {}};
        throw std::runtime_error(message);
    }
    Vec3 holdingForce() {
        checkPhysical(settings_.valid() && (state_.body.hostState == 0 || scene_.yawActuator()),
                      {ExecutionIssue::invalidSettings},
                      "physical actuator settings/state");
        const auto force = scene_.gravity() * (-settings_.mass);
        checkPhysical(force.finite() && force.length() <= settings_.maximumForce,
                      {ExecutionIssue::movementFailure,
                       MovementStatus::unsupported,
                       MovementRefusal::capability},
                      "gravity hold exceeds actuator");
        return force;
    }
    bool usesAirControl(const MovementState& state) const noexcept {
        return settings_.constraint == ForceConstraint::freeSpace
               || (settings_.constraint == ForceConstraint::mixedContacts && !state.support);
    }
    void settleForce() {
        if (usesAirControl(state_.body))
            state_.appliedForce = holdingForce();
        else if (settings_.constraint == ForceConstraint::mixedContacts)
            state_.appliedForce = {};
    }
    template <class Verify>
    bool checkTraceProof(Verify verify, WorkContext& context) {
        const auto source = scene_.revision();
        const auto version = state_.version;
        MovementBodyCheck checked;
        try {
            checked = verify();
        } catch (const std::bad_alloc&) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::allocationFailure};
            return false;
        } catch (...) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::callbackFailure};
            return false;
        }
        if (context.work.exhausted()) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::workLimit};
            return false;
        }
        if (scene_.revision() != source || checked.source != source) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure, MovementStatus::stale};
            return false;
        }
        if (state_.version != version) {
            state_.lastPhysicsProblem = {ExecutionIssue::staleObservation};
            return false;
        }
        if (checked.status != MovementStatus::ready) {
            state_.lastPhysicsProblem = {
                ExecutionIssue::movementFailure, checked.status, checked.refusal};
            return false;
        }
        if (checked.coverage != MovementCoverage::wholeMovement) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::unsupported,
                                         MovementRefusal::coverage};
            return false;
        }
        if (checked.refusal != MovementRefusal::none) {
            state_.lastPhysicsProblem = {ExecutionIssue::invalidInput};
            return false;
        }
        return true;
    }
    bool
    checkTrace(MovementTrajectory& path, const MovementCandidate* candidate, WorkContext& context) {
        return checkTraceProof(
            [&] {
                return candidate ? scene_.validate(*candidate, path, context)
                                 : scene_.validateActual(identity_, path, context);
            },
            context);
    }
    bool checkObservedTrace(MovementTrajectory& trace, WorkContext& context) {
        if (settings_.constraint != ForceConstraint::freeSpace || coordination_ || group_
            || !std::isfinite(traceGuard_->holdDuration()) || traceGuard_->holdDuration() <= 0) {
            state_.lastPhysicsProblem = {ExecutionIssue::invalidSettings};
            return false;
        }
        return checkTraceProof([&] { return traceGuard_->verify(snapshot(), trace, context); },
                               context);
    }
    bool checkTraceWithHold(const ForceMotion& motion, double duration, WorkContext& context) {
        const auto end = body_detail::sumBounds(duration, traceGuard_->holdDuration()).hi;
        if (!std::isfinite(end) || end <= duration) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::unsupported,
                                         MovementRefusal::duration};
            return false;
        }
        // The same force polynomial drives the applied movement and brake.
        // Extending its endpoint with a fixed pose costs O(1) state and
        // arithmetic per bounds query, excluding the separation proof.
        ForceStop::Window trace(motion, duration, 0, end, end);
        return checkObservedTrace(trace, context);
    }
    void validateRest(WorkContext& context) {
        const auto force = usesAirControl(state_.body) ? holdingForce() : Vec3{};
        ForceMotion hold{state_.body.position, state_.body.velocity, {}, {}, 0};
        ForceTrajectory actual(hold, 0, 0);
        checkPhysical(checkTrace(actual, nullptr, context),
                      state_.lastPhysicsProblem,
                      "rest body collision/coverage");
        if (traceGuard_)
            checkPhysical(checkTraceWithHold(hold, 0, context),
                          state_.lastPhysicsProblem,
                          "observed stop hold unproved");
        state_.appliedForce = force;
    }
    struct Brake {
        ForceMotion motion;
        double duration, elapsed;
        SourceRevision source;
        std::uint64_t version;
        Vec3 force;
    };
    struct ForceProgram {
        ForceMotion motion;
        Vec3 initialForce;
    };
    struct LocalProof {
        SourceRevision bounds;
        double startedAt, boundary, deadline;
        std::uint64_t version;
        Brake brake;
    };
    bool regionalAvailable() const noexcept;
    bool regionalRest(const MovementState&) const noexcept;
    bool regionalContact(MovementContact) const noexcept;
    bool coordinatedRegional() const noexcept;
    bool retainsRest(double duration) const noexcept;
    ExecutionProblem regionalCommandProblem(const MovementCommand&) const noexcept;
    std::optional<Brake> prepareRegionalBrake(const MovementState&, double, WorkContext&);
    std::optional<Brake> prepareRegionalFrontier(const MovementCommand&, double, WorkContext&);
    void continueRegionalStop(double step, WorkContext&);
    void clearRegional() noexcept;
    std::optional<ForceProgram> forceProgram(const MovementCandidate&, Vec3, Vec3) const;
    std::optional<LocalProof> prepareLocalProof(const MovementCandidate&,
                                                const ForceMotion&,
                                                std::optional<SourceRevision>,
                                                WorkContext&);
    bool localProofCurrent(double time) const noexcept;
    bool localClockMatches(double begin, double end, bool nominal) const noexcept;
    void continueLocalStop(double step, WorkContext&);
    enum class BrakeProof {
        currentObservation,
        enclosingPhase
    };
    std::optional<Brake> prepareHeldBrake(const MovementState& initial,
                                          double time,
                                          double coverage,
                                          WorkContext& context,
                                          BrakeProof proof = BrakeProof::currentObservation) {
        if (settings_.constraint == ForceConstraint::mixedContacts
            || (settings_.constraint == ForceConstraint::support && !initial.support))
            return {};
        const auto observed = snapshot();
        const auto plan = initial.velocity == Vec3{}
                              ? Brake{ForceMotion{initial.position, {}, {}, {}, 0},
                                      0,
                                      0,
                                      observed.source,
                                      observed.version,
                                      usesAirControl(initial) ? holdingForce() : Vec3{}}
                              : prepareBrake(initial, time, coverage, context, proof);
        if (plan.duration > coverage || (plan.duration > 0 && time + plan.duration <= time)) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::refused,
                                         MovementRefusal::duration};
            return {};
        }
        const auto last = plan.motion.sample(plan.duration);
        ForceMotion rest{last.position, {}, {}, {}, 0};
        ForceTrajectory hold(rest, 0, 0);
        if (!checkTrace(hold, nullptr, context)
            || (settings_.constraint == ForceConstraint::support && !support(last.position, {}))
            || state_.version != observed.version || scene_.revision() != observed.source)
            return {};
        return plan;
    }
    Brake prepareBrake(const MovementState& initial,
                       double time,
                       double step,
                       WorkContext& context,
                       BrakeProof proof = BrakeProof::currentObservation) {
        const auto supported = !usesAirControl(initial);
        const auto hold = supported ? Vec3{} : holdingForce();
        const auto direction = initial.velocity.unit();
        const auto speed = initial.velocity.length();
        checkPhysical(direction && std::isfinite(speed) && speed > 0,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "physical stopping velocity");
        auto acceleration = settings_.brakingAcceleration;
        const auto gravity = supported ? Vec3{} : scene_.gravity();
        auto force = *direction * (-acceleration * settings_.mass) + hold;
        // Fixed 3D vectors, O(1) arithmetic/temporary/retained state, no heap.
        // Constant mass/gravity, isotropic force ball, no jerk/orientation
        // limits. Solve b^2+2(d.g)b+|g|^2 <= (F/m)^2 for the largest allowed
        // braking magnitude. Normalize to avoid squared overflow; rationalize
        // the positive-q root to avoid cancellation near the hover limit.
        // Geometry validation, allocator and callback costs are excluded.
        if (!force.finite() || force.length() > settings_.maximumForce) {
            const auto radius = settings_.maximumForce / settings_.mass, g = gravity.length(),
                       q = dot(*direction, gravity);
            const auto scale = std::max({radius, g, std::abs(q)});
            checkPhysical(std::isfinite(scale) && scale > 0 && radius >= g,
                          {ExecutionIssue::movementFailure,
                           MovementStatus::unsupported,
                           MovementRefusal::capability},
                          "no free braking force");
            const auto r = radius / scale, n = g / scale, t = q / scale,
                       product = (r - n) * (r + n), discriminant = t * t + product;
            checkPhysical(std::isfinite(discriminant) && discriminant >= 0,
                          {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                          "stopping force range");
            const auto root = std::sqrt(discriminant);
            const auto limit = scale * (t > 0 ? product / (root + t) : root - t);
            acceleration = std::nextafter(std::min(acceleration, limit), 0.);
            checkPhysical(std::isfinite(acceleration) && acceleration > 0,
                          {ExecutionIssue::movementFailure,
                           MovementStatus::unsupported,
                           MovementRefusal::capability},
                          "no positive stopping force");
            force = *direction * (-acceleration * settings_.mass) + hold;
        }
        checkPhysical(force.finite() && force.length() <= settings_.maximumForce,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "stopping force bound");
        auto duration = speed / acceleration;
        checkPhysical(std::isfinite(duration) && duration > 0,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "stopping time range");
        const auto event = body_detail::sumBounds(time, duration);
        if (time + duration == time
            || (proof == BrakeProof::enclosingPhase && event.lo != event.hi)) {
            // Positive motion must advance the published clock. Choose a
            // representable physical interval, then REDUCE braking force;
            // never increment the clock independently or erase the initial
            // velocity. Fixed 3D: O(1) arithmetic/storage, no allocation.
            // Full sweep/step validation and callback costs remain below.
            const auto target = time + duration == time
                                    ? std::nextafter(time, std::numeric_limits<double>::infinity())
                                    : event.hi;
            const auto priorDuration = duration;
            duration = target - time;
            acceleration = speed / duration;
            checkPhysical(std::isfinite(duration) && duration >= priorDuration && duration <= step
                              && std::isfinite(acceleration) && acceleration > 0,
                          {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                          "representable stopping interval");
            force = *direction * (-acceleration * settings_.mass) + hold;
            checkPhysical(force.finite() && force.length() <= settings_.maximumForce,
                          {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                          "representable stopping force bound");
        }
        ForceMotion motion{initial.position,
                           initial.velocity,
                           (gravity * settings_.mass + force) / settings_.mass,
                           {},
                           0};
        const auto last = motion.sample(duration);
        checkPhysical(last.position.finite() && last.velocity.finite()
                          && last.velocity.length() <= settings_.settlingSpeedTolerance,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "stopping event precision");
        ForceTrajectory whole(motion, 0, duration);
        const auto envelope = supported ? motion.bounds(0, duration) : std::nullopt;
        checkPhysical(!supported || (envelope && contacts_.covers(*envelope)),
                      {ExecutionIssue::movementFailure,
                       MovementStatus::unsupported,
                       MovementRefusal::coverage},
                      "complete stopping support unproved");
        checkPhysical(checkTrace(whole, nullptr, context),
                      state_.lastPhysicsProblem,
                      "complete stopping sweep refused");
        if (traceGuard_ && proof == BrakeProof::currentObservation)
            checkPhysical(checkTraceWithHold(motion, duration, context),
                          state_.lastPhysicsProblem,
                          "observed braking sweep refused");
        return {motion, duration, 0, scene_.revision(), state_.version, force};
    }
    void brakeStep(double step, WorkContext& context) {
        // One cached control profile, O(1) retained state/epoch lookup. Reuse its
        // complete-sweep proof only while world/body versions stay unchanged;
        // EVERY published step is still checked. A real perturbation/edition
        // recomputes from actual state, never from a predicted destination.
        if (!state_.brake || state_.brake->source != scene_.revision()
            || state_.brake->version != state_.version)
            state_.brake = prepareBrake(state_.body, state_.clock, step, context);
        const auto end = std::min(state_.brake->duration, state_.brake->elapsed + step);
        checkPhysical(end > state_.brake->elapsed,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "stopping step range");
        checkPhysical(advance(state_.brake->motion, state_.brake->elapsed, end, nullptr, context),
                      state_.lastPhysicsProblem,
                      "stopping physical step");
        state_.nominal.reset();
        state_.brake->elapsed = end;
        state_.brake->version = state_.version;
        state_.appliedForce = state_.brake->force;
        if (end == state_.brake->duration) {
            // Finite analytic zero-speed event, NOT an instant stop command.
            // Only roundoff already bounded by the explicit event tolerance is
            // projected; position remains the independent force integral.
            checkPhysical(state_.body.velocity.length() <= settings_.settlingSpeedTolerance,
                          {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                          "stopping event residual");
            const auto restingSupport = support(state_.body.position, {});
            state_.body.velocity = {};
            state_.body.support = restingSupport;
            state_.brake.reset();
        }
    }
    ExecutionReceipt declined(const MovementCommand& c, ExecutionProblem problem) {
        ExecutionReceipt result{
            c.execution(), c.sequence(), ExecutionReceiptStatus::declined, problem, snapshot()};
        if (!state_.owner || state_.owner == c.execution()) {
            state_.externalDepartureRefusal.reset();
            state_.receipt = result;
        }
        return result;
    }
    ExecutionReceipt appliedProblem(const MovementCommand& c, ExecutionProblem problem) {
        state_.receipt = ExecutionReceipt{c.execution(),
                                          c.sequence(),
                                          ExecutionReceiptStatus::applied,
                                          problem,
                                          snapshot(),
                                          c.coordination(),
                                          c.regionalRevision(),
                                          c.regionalContinuation(),
                                          c.steeringBoundary()};
        return *state_.receipt;
    }
    std::optional<MovementSupport> support(Vec3 position, Vec3 velocity) const {
        return contacts_.contact(position, velocity);
    }
    ExecutionReceipt
    begin(const MovementCommand& c, WorkContext& context, bool transition = false) {
        if (const auto problem = regionalCommandProblem(c); problem.issue != ExecutionIssue::none)
            return declined(c, problem);
        if (c.model()->passiveTranslation())
            return declined(c,
                            {ExecutionIssue::movementFailure,
                             MovementStatus::unsupported,
                             MovementRefusal::capability});
        if (transition ? state_.owner != c.execution() : bool(state_.owner))
            return declined(c, {ExecutionIssue::ownership});
        if (!transition && !context.work.consume(1))
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::workLimit});
        if ((!transition && c.sequence() != 1) || c.before().version != state_.version
            || c.candidate().request().initial != state_.body)
            return declined(c, {ExecutionIssue::staleObservation});
        if (scene_.revision() != c.candidate().sourceRevision()
            || c.model()->revision() != c.candidate().modelRevision())
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::stale});
        if (!settings_.valid())
            return declined(c, {ExecutionIssue::invalidSettings});
        if (playerInput_) {
            const auto problem = playerCapability(c);
            if (problem.issue != ExecutionIssue::none)
                return declined(c, problem);
        }
        if (settings_.constraint == ForceConstraint::support
            && !c.candidate().request().terminal.support)
            return declined(c,
                            {ExecutionIssue::movementFailure,
                             MovementStatus::unsupported,
                             MovementRefusal::capability});
        if (settings_.constraint == ForceConstraint::mixedContacts) {
            const auto gravity = scene_.gravity();
            if (coordination_ || group_ || c.coordination() || !gravity.finite() || gravity.x != 0
                || gravity.y >= 0 || gravity.z != 0)
                return declined(c,
                                {ExecutionIssue::movementFailure,
                                 MovementStatus::unsupported,
                                 MovementRefusal::capability});
        }
        auto yaw = scene_.yawProgram(c.candidate());
        if (yaw.status != MovementStatus::ready)
            return declined(c, {ExecutionIssue::movementFailure, yaw.status, yaw.refusal});
        if (yaw.phase
            && (coordination_ || group_ || traceGuard_ || local_ || playerInput_ || regional_
                || c.coordination() || c.regionalRevision()
                || settings_.constraint == ForceConstraint::mixedContacts
                || c.candidate().program().initialVelocityChange != Vec3{}
                || c.candidate().program().terminalVelocityChange != Vec3{}
                || c.candidate().program().contact == MovementContact::takeoffAndLanding
                || c.candidate().request().terminal.velocity != Vec3{}))
            return declined(c,
                            {ExecutionIssue::movementFailure,
                             MovementStatus::unsupported,
                             MovementRefusal::capability});
        if (usesAirControl(c.candidate().request().initial)
            || usesAirControl(c.candidate().request().terminal)) {
            const auto hold = scene_.gravity() * (-settings_.mass);
            if (!hold.finite() || hold.length() > settings_.maximumForce)
                return declined(c,
                                {ExecutionIssue::movementFailure,
                                 MovementStatus::unsupported,
                                 MovementRefusal::capability});
        }
        const auto a = sampleMovement(*c.model(),
                                      c.candidate(),
                                      0,
                                      scene_,
                                      settings_.samplingBytes,
                                      context.work,
                                      context.memory);
        const auto b = sampleMovement(*c.model(),
                                      c.candidate(),
                                      c.candidate().request().duration,
                                      scene_,
                                      settings_.samplingBytes,
                                      context.work,
                                      context.memory);
        if (a.status != MovementStatus::ready || b.status != MovementStatus::ready)
            return declined(c,
                            {ExecutionIssue::movementFailure,
                             a.status != MovementStatus::ready ? a.status : b.status});
        if (c.before().version != state_.version || c.candidate().request().initial != state_.body)
            return declined(c, {ExecutionIssue::staleObservation});
        const auto program =
            forceProgram(c.candidate(), a.sample.acceleration, b.sample.acceleration);
        if (!program)
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::unsupported});
        const auto& motion = program->motion;
        if (yaw.phase) {
            // The actuator can stop at the admitted terminal rest. Check
            // the independently integrated reference and the angular law
            // together before publishing the begin receipt.
            const auto duration = c.candidate().request().duration;
            ForceTrajectory actual(motion, 0, duration, &*yaw.phase);
            if (actual.sampleAt(duration).velocity != Vec3{})
                return declined(c,
                                {ExecutionIssue::movementFailure,
                                 MovementStatus::unsupported,
                                 MovementRefusal::endpoint});
            if (!checkTrace(actual, &c.candidate(), context))
                return declined(c, state_.lastPhysicsProblem);
        }
        const auto initial = motion.velocity;
        // Integral coefficients come from actual force/mass/gravity and actual
        // body state; model position/velocity samples are deliberately unused.
        const auto initialSupport = support(state_.body.position, initial);
        if (c.before().version != state_.version
            || scene_.revision() != c.candidate().sourceRevision()
            || c.model()->revision() != c.candidate().modelRevision())
            return declined(c, {ExecutionIssue::staleObservation});
        if (protection())
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::stale});
        if (state_.version == std::numeric_limits<std::uint64_t>::max())
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::numericRange});
        std::optional<LocalProof> localProof;
        std::optional<SourceRevision> observedBounds;
        if (local_) {
            if (transition && !localProofCurrent(state_.clock))
                return declined(c, {ExecutionIssue::movementFailure, MovementStatus::stale});
            localProof = prepareLocalProof(c.candidate(), motion, c.steeringBoundary(), context);
            if (!localProof)
                return declined(c, state_.lastPhysicsProblem);
            if (c.model()->revision() != c.candidate().modelRevision()
                || c.candidate().sourceRevision() != scene_.revision()
                || c.before().version != state_.version)
                return declined(c, {ExecutionIssue::staleObservation});
        } else if (traceGuard_) {
            const auto& request = c.candidate().request();
            if (settings_.constraint != ForceConstraint::freeSpace || coordination_ || group_
                || c.coordination() || request.initial.support || request.terminal.support
                || c.candidate().program().initialVelocityChange != Vec3{}
                || c.candidate().program().terminalVelocityChange != Vec3{}
                || request.terminal.velocity != Vec3{})
                return declined(c,
                                {ExecutionIssue::movementFailure,
                                 MovementStatus::unsupported,
                                 MovementRefusal::capability});
            const auto end = motion.sample(request.duration);
            if (!end.position.finite() || !end.velocity.finite()
                || end.velocity.length() > settings_.settlingSpeedTolerance)
                return declined(c, {ExecutionIssue::deviation});
            ForceTrajectory whole(motion, 0, request.duration);
            observedBounds = traceGuard_->boundsRevision();
            if (!observedBounds || !observedBounds->identity || !observedBounds->revision)
                return declined(c, {ExecutionIssue::movementFailure, MovementStatus::stale});
            if (!checkTrace(whole, &c.candidate(), context))
                return declined(c, state_.lastPhysicsProblem);
            if (!checkTraceWithHold(motion, request.duration, context)) {
                const auto problem = state_.lastPhysicsProblem;
                const auto receipt = declined(c, problem);
                if (traceGuard_->boundsRevision() == observedBounds
                    && (problem.movement == MovementStatus::refused
                        || (problem.movement == MovementStatus::unsupported
                            && problem.refusal == MovementRefusal::coverage)))
                    state_.externalDepartureRefusal = observedBounds;
                return receipt;
            }
            if (traceGuard_->boundsRevision() != observedBounds)
                return declined(c, {ExecutionIssue::movementFailure, MovementStatus::stale});
        }
        // Admission may commit peer protection. Everything below a successful
        // admission publishes the command and receipt without fallible checks.
        const bool coordinatedTransfer = c.regionalContinuation() && coordinatedRegional();
        ForceTrajectory transferTrace(motion, 0, c.candidate().request().duration);
        if (coordinatedTransfer) {
            const auto& request = c.candidate().request();
            const auto& movement = c.candidate().program();
            if (!regionalRest(request.initial) || !regionalRest(request.terminal)
                || !regionalContact(movement.contact) || movement.initialVelocityChange != Vec3{}
                || movement.terminalVelocityChange != Vec3{}
                || motion.sample(request.duration).velocity != Vec3{})
                return declined(c,
                                {ExecutionIssue::movementFailure,
                                 MovementStatus::unsupported,
                                 MovementRefusal::capability});
            if (!checkTrace(transferTrace, &c.candidate(), context))
                return declined(c, state_.lastPhysicsProblem);
        }
        if (const auto problem = regionalCommandProblem(c); problem.issue != ExecutionIssue::none)
            return declined(c, problem);
        if (coordination_) {
            const auto admitted =
                coordinatedTransfer
                    ? coordination_->admitRegional(c, snapshot(), transferTrace, context)
                    : coordination_->admit(c, snapshot(), context);
            if (admitted.issue != ExecutionIssue::none)
                return declined(c, admitted);
        } else if (c.coordination())
            return declined(c,
                            {ExecutionIssue::movementFailure,
                             MovementStatus::unsupported,
                             MovementRefusal::capability});
        state_.motion = motion;
        state_.yaw = std::move(yaw.phase);
        state_.playerKeys = {};
        state_.body.velocity = initial;
        state_.body.support = initialSupport;
        state_.appliedForce = program->initialForce;
        state_.owner = c.execution();
        state_.active = c;
        state_.brake.reset();
        if (c.regionalContinuation())
            clearRegional();
        state_.elapsed = 0;
        state_.lastSequence = c.sequence();
        ++state_.version;
        state_.localProof = std::move(localProof);
        if (state_.localProof)
            state_.localProof->version = state_.version;
        if (observedBounds)
            state_.nominal = NominalProof{*observedBounds, state_.clock, state_.version};
        ++appliedCommands;
        return appliedProblem(c, {});
    }
    ExecutionProblem playerCapability(const MovementCommand&) const noexcept;
    bool advancePlayer(const MovementCommand&, double end, WorkContext&);
    bool landingTime(double& end) const {
        if (!state_.active
            || state_.active->candidate().program().contact != MovementContact::takeoffAndLanding)
            return true;
        // This host's supports are horizontal, gravity uniform and vertical
        // control acceleration constant. Solve the actual descending contact.
        if (state_.motion.position.y != contacts_.plane() || state_.motion.jerk.y != 0
            || state_.motion.acceleration.y >= 0)
            return false;
        const auto contact = -2 * state_.motion.velocity.y / state_.motion.acceleration.y;
        if (!std::isfinite(contact)
            || std::abs(contact - state_.active->candidate().request().duration)
                   > settings_.contactTimeTolerance)
            return false;
        end = contact;
        return true;
    }
    bool advance(const ForceMotion& motion,
                 double begin,
                 double end,
                 const MovementCandidate& candidate,
                 WorkContext& context) {
        return advance(motion, begin, end, &candidate, context);
    }
    bool advance(const ForceMotion& motion,
                 double begin,
                 double end,
                 const MovementCandidate* candidate,
                 WorkContext& context,
                 const MovementCommand* scheduled = nullptr,
                 std::optional<double> retainedEnd = {},
                 StepPreparation* preparation = nullptr) {
        if (!std::isfinite(begin) || !std::isfinite(end) || end < begin) {
            state_.lastPhysicsProblem = {ExecutionIssue::invalidInput};
            return false;
        }
        if (local_ && state_.active && !localClockMatches(begin, end, candidate != nullptr)) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::numericRange};
            return false;
        }
        // O(1) borrowed phase for an active step. Idle translation retains
        // the observed angle with an allocation-free constant phase.
        std::optional<YawPhase> held;
        if (!state_.active) {
            if (const auto* profile = scene_.yawActuator()) {
                auto pose =
                    YawPhase::build({state_.body, state_.body, identity_, end}, profile->settings);
                if (!pose.phase) {
                    state_.lastPhysicsProblem = {
                        ExecutionIssue::movementFailure, pose.status, pose.refusal};
                    return false;
                }
                held = std::move(pose.phase);
            }
        }
        const auto* orientation = state_.yaw ? &*state_.yaw : held ? &*held : nullptr;
        ForceTrajectory actual(motion, begin, end, orientation);
        return applyTrace(
            actual, actual.sampleAt(end), candidate, context, scheduled, retainedEnd, preparation);
    }
    bool applyTrace(MovementTrajectory& actual,
                    const MovementSample& state,
                    const MovementCandidate* candidate,
                    WorkContext& context,
                    const MovementCommand* scheduled,
                    std::optional<double> retainedEnd = {},
                    StepPreparation* preparation = nullptr) {
        const auto source = scene_.revision();
        const auto version = state_.version;
        const auto gravity = scene_.gravity();
        if (!context.work.consume(1)) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::workLimit};
            return false;
        }
        if (!checkTrace(actual, candidate, context))
            return false;
        if (traceGuard_ && (!local_ || !state_.active) && !retainedEnd
            && !checkObservedTrace(actual, context))
            return false;
        if (!state.position.finite() || !state.velocity.finite()) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::numericRange};
            return false;
        }
        const auto next = state_.clock + actual.duration();
        if (!std::isfinite(next) || (actual.duration() > 0 && next <= state_.clock)
            || state_.version == std::numeric_limits<std::uint64_t>::max()) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure,
                                         MovementStatus::numericRange};
            return false;
        }
        const auto currentSupport = support(state.position, state.velocity);
        if (local_ && state_.active && !localProofCurrent(next)) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure, MovementStatus::stale};
            return false;
        }
        if (scene_.revision() != source || state_.version != version) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure, MovementStatus::stale};
            return false;
        }
        if (retainedEnd
            && (!nominalMatches(state_.elapsed, state_.clock)
                || !nominalMatches(*retainedEnd, next))) {
            state_.lastPhysicsProblem = {ExecutionIssue::movementFailure, MovementStatus::stale};
            return false;
        }
        if (scheduled && coordination_) {
            state_.lastPhysicsProblem = coordination_->advance(
                *scheduled, snapshot(), next, context, preparation ? preparation->peer : nullptr);
            if (state_.lastPhysicsProblem.issue != ExecutionIssue::none)
                return false;
        }
        if (scheduled && !state_.stop
            && (scheduled->regionalRevision()
                || (state_.active && state_.active->regionalRevision()))) {
            state_.lastPhysicsProblem = regionalCommandProblem(*scheduled);
            if (state_.lastPhysicsProblem.issue != ExecutionIssue::none)
                return false;
        }
        state_.body = {state.position, state.velocity, currentSupport, state.hostState};
        state_.clock = next;
        state_.appliedForce = (state.acceleration - gravity) * settings_.mass;
        ++state_.version;
        if (state_.localProof)
            state_.localProof->version = state_.version;
        ++physicsSteps;
        return true;
    }
    bool finishContact(const MovementCandidate& candidate) {
        if (candidate.program().contact == MovementContact::takeoffAndLanding) {
            // Contact constraint projection is onto the PHYSICAL floor plane,
            // not the destination. Its impact time was solved from dynamics.
            if (std::abs(state_.body.position.y - contacts_.plane())
                    > settings_.contactPositionTolerance
                || state_.body.velocity.y > 0)
                return false;
            const auto impulse = -state_.body.velocity.y;
            if (impulse > settings_.maximumImpulseSpeed
                || std::abs(impulse - candidate.program().terminalVelocityChange.y)
                       > settings_.impulseSpeedTolerance)
                return false;
            state_.body.position.y = contacts_.plane();
            state_.body.velocity.y = 0;
            ++normalContacts;
        } else {
            const auto impulse = candidate.program().terminalVelocityChange;
            state_.body.velocity = state_.body.velocity + impulse;
            const auto expected = candidate.request().terminal.support;
            if (settings_.constraint == ForceConstraint::mixedContacts && expected
                && state_.body.position.y == contacts_.plane() && state_.body.velocity.y != 0
                && std::abs(state_.body.velocity.y) <= settings_.settlingSpeedTolerance) {
                // Force integration can leave a residual normal speed after
                // an admitted terminal impulse. Settle it only on the observed
                // plane and support, within the actuator's impulse limit.
                // O(1) scratch and arithmetic, plus the contact query.
                auto resting = state_.body.velocity;
                resting.y = 0;
                const auto applied = impulse + (resting - state_.body.velocity);
                if (const auto contact = support(state_.body.position, resting);
                    contact == expected && applied.length() <= settings_.maximumImpulseSpeed) {
                    state_.body.velocity = resting;
                    state_.body.support = contact;
                    return true;
                }
            }
        }
        state_.body.support = support(state_.body.position, state_.body.velocity);
        if (settings_.constraint == ForceConstraint::mixedContacts)
            return state_.body.support == candidate.request().terminal.support;
        return !candidate.request().terminal.support || state_.body.support.has_value();
    }
    ForceWorld& scene_;
    const GroundContacts& contacts_;
    MovementBody identity_;
    ForceBodySettings settings_;
    ForceCoordination* coordination_;
    const ForceGroup* group_;
    const ForceTraceGuard* traceGuard_;
    std::optional<ForceLocalSettings> local_;
    const PlanarPlayerInput* playerInput_;
    std::optional<ForceRegionalSettings> regional_;
    struct ActiveBranch {
        SourceRevision revision;
        double switchTime;
    };
    // One O(1) retained proof marker. Its polynomial remains state_.motion.
    struct NominalProof {
        SourceRevision bounds;
        double startedAt;
        std::uint64_t version;
    };
    struct State {
        MovementState body;
        ForceMotion motion{};
        std::optional<YawPhase> yaw{};
        std::optional<SourceRevision> owner{};
        std::optional<MovementCommand> active{}, stop{};
        std::optional<ExecutionReceipt> receipt{};
        std::optional<SourceRevision> externalDepartureRefusal{};
        ExecutionProblem lastPhysicsProblem{};
        std::optional<Brake> brake{};
        std::optional<NominalProof> nominal{};
        std::optional<LocalProof> localProof{};
        std::optional<ActiveBranch> branch{};
        PlayerKeys
            playerKeys{}; // Applied keys for the most recent command interval, never latched.
        Vec3 appliedForce{};
        double clock{}, elapsed{};
        std::uint64_t version{1}, lastSequence{};
        std::uint64_t settledBeginVersion{};
        std::optional<ForceRegionalPassage> regionalOffer{};
        std::optional<RegionalBoundary> regionalBoundary{};
        std::uint64_t lastRegionalPermit{};
    } state_;
};
} // namespace rgn::studio::simulation
#include "force_local_phase.h"
#include "force_regional_handoff.h"
