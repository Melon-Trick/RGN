// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include "box_world.h"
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
    freeSpace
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
                   || constraint == ForceConstraint::freeSpace);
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
        const auto t2 = mul(mul(t, t), {.5, .5}), t3 = mul(mul(mul(t, t), t), {1. / 6, 1. / 6});
        const auto axis = [&](double p, double v, double a, double j) {
            return translated(add(add(mul({v, v}, t), mul({a, a}, t2)), mul({j, j}, t3)), p);
        };
        const auto x = axis(position.x, velocity.x, acceleration.x, jerk.x),
                   y = axis(position.y, velocity.y, acceleration.y, jerk.y),
                   z = axis(position.z, velocity.z, acceleration.z, jerk.z);
        if (!x.valid() || !y.valid() || !z.valid())
            return {};
        return Aabb::fromCorners({x.lo, y.lo, z.lo}, {x.hi, y.hi, z.hi});
    }
};
struct ForceTrajectory final : MovementTrajectory {
    const ForceMotion& motion;
    double first, last;
    ForceTrajectory(const ForceMotion& motion, double first, double last)
        : motion(motion), first(first), last(last) {}
    double duration() const noexcept override {
        return last - first;
    }
    MovementSampleResult sample(double time) override {
        return {MovementStatus::ready, motion.sample(first + time)};
    }
    MovementBoundsResult bounds(double a, double b) override {
        return {MovementStatus::ready, motion.bounds(first + a, first + b)};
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
    ForceStop(MovementContingencyDescription description,
              MovementState start,
              ForceMotion motion,
              Vec3 force,
              double duration)
        : description_(std::move(description)), start_(start), motion_(motion), force_(force),
          duration_(duration) {}
    std::optional<Aabb> envelope(double begin, double end) const {
        return motion_.bounds(std::clamp(begin, 0., duration_), std::clamp(end, 0., duration_));
    }
    MovementSample sample(double offset) const {
        auto state = motion_.sample(std::min(offset, duration_));
        if (offset >= duration_) {
            state.velocity = {};
            state.acceleration = {};
        }
        return state;
    }
    struct Window final : MovementTrajectory {
        Window(const ForceStop& stop, double first, double last, double step)
            : stop(stop), first(first), last(last), step(step) {}
        double duration() const noexcept override {
            return step;
        }
        MovementSampleResult sample(double time) override {
            return {MovementStatus::ready, stop.sample(time == step ? last : first + time)};
        }
        MovementBoundsResult bounds(double begin, double end) override {
            auto box = stop.envelope(interval_detail::down(first + begin),
                                     interval_detail::up(end == step ? last : first + end));
            return {box ? MovementStatus::ready : MovementStatus::numericRange, box};
        }
        const ForceStop& stop;
        double first, last, step;
    };
    MovementContingencyDescription description_;
    MovementState start_;
    ForceMotion motion_;
    Vec3 force_;
    double duration_;
};
// Owner-thread hooks. An accepted phase retains its dependencies before the
// effect. Advance checks run after physical preparation, immediately before
// writing state. Hooks must not reenter the host or change the world.
class ForceCoordination {
public:
    virtual ~ForceCoordination() = default;
    virtual ExecutionProblem
    admit(const MovementCommand&, const MovementObservation&, WorkContext&) = 0;
    virtual ExecutionProblem
    advance(const MovementCommand&, const MovementObservation&, double, WorkContext&) = 0;
    virtual std::optional<double> protectUntil(const MovementObservation&) const noexcept = 0;
    virtual const ForceStop* contingency(const MovementObservation&) const noexcept {
        return nullptr;
    }
    virtual void completed(const MovementCommand&, const MovementObservation&) noexcept = 0;
};

class ForceHost final : public MovementCommandTarget {
public:
    ForceHost(ForceWorld& scene,
              const GroundContacts& contacts,
              MovementBody body,
              MovementState initial,
              ForceBodySettings settings,
              ForceCoordination* coordination = nullptr)
        : scene_(scene), contacts_(contacts), identity_(body), body_(initial), settings_(settings),
          coordination_(coordination) {}
    double horizontalGain{1}; // Explicit test fault injection, not product configuration.
    std::uint64_t appliedCommands{}, physicsSteps{}, normalContacts{};
    MovementObservation snapshot() const {
        return {identity_, scene_.revision(), version_, clock_, body_, owner_};
    }
    Vec3 appliedForce() const noexcept {
        return appliedForce_;
    }
    ExecutionProblem physicsProblem() const noexcept {
        return lastPhysicsProblem_;
    }
    std::optional<ForceStop> prepareStop(const MovementEngagement& engagement,
                                         SourceRevision revision,
                                         double switchOffset,
                                         double coverage,
                                         WorkContext& context) {
        const auto observed = snapshot();
        const auto& anchor = engagement.observation();
        if (!context.work.consume(1) || !active_ || stop_ || !settings_.valid()
            || !revision.identity || !revision.revision || !std::isfinite(switchOffset)
            || !std::isfinite(coverage) || switchOffset < 0 || switchOffset >= coverage
            || coverage > engagement.remaining() || anchor.body.value != observed.body.value
            || anchor.owner != observed.owner || anchor.source != observed.source
            || anchor.version != observed.version || anchor.time != observed.time
            || anchor.state != observed.state || engagement.receiptSequence() != lastSequence_
            || active_->candidate().program().contact == MovementContact::takeoffAndLanding)
            return {};
        const auto switchTime = clock_ + switchOffset, phaseTime = elapsed_ + switchOffset;
        if (!std::isfinite(switchTime) || switchTime - clock_ != switchOffset
            || phaseTime - elapsed_ != switchOffset)
            return {};
        const auto sample = motion_.sample(phaseTime);
        const MovementState initial{sample.position,
                                    sample.velocity,
                                    support(sample.position, sample.velocity),
                                    sample.hostState};
        if (settings_.constraint == ForceConstraint::support && !initial.support)
            return {};
        const auto available = coverage - switchOffset;
        const auto plan = prepareBrake(initial, switchTime, available, context);
        if (plan.duration > available || switchTime + plan.duration <= switchTime)
            return {};
        const auto last = plan.motion.sample(plan.duration);
        ForceMotion rest{last.position, {}, {}, {}, 0};
        ForceTrajectory hold(rest, 0, 0);
        if (!checkTrace(hold, nullptr, context)
            || (settings_.constraint == ForceConstraint::support && !support(last.position, {}))
            || version_ != observed.version || scene_.revision() != observed.source)
            return {};
        return ForceStop({revision, observed, engagement.receiptSequence(), switchOffset, coverage},
                         initial,
                         plan.motion,
                         plan.force,
                         plan.duration);
    }
    // Owner-thread scene publication only, after independently admitting the
    // unchanged physical body in the replacement world. No pose/time reset and
    // no active command can cross that boundary. Support IDs are world-local.
    bool canPublishScene() const noexcept {
        return !owner_ && !active_ && !stop_ && !protection() && body_.velocity == Vec3{}
               && version_ != std::numeric_limits<std::uint64_t>::max();
    }
    void publishedScene(std::optional<MovementSupport> support,
                        ForceBodySettings settings) noexcept {
        body_.support = support;
        settings_ = settings;
        receipt_.reset();
        brake_.reset();
        ++version_;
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
        if (receipt_ && receipt_->execution == execution && receipt_->sequence == sequence)
            return *receipt_;
        return {execution, sequence, ExecutionReceiptStatus::unknown, {}, {}};
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& context) override {
        const auto before = version_;
        try {
            return dispatch(command, context);
        } catch (const std::bad_alloc&) {
            if (version_ == before)
                return declined(
                    command, {ExecutionIssue::movementFailure, MovementStatus::allocationFailure});
        } catch (...) {
            if (version_ == before)
                return declined(command,
                                {ExecutionIssue::movementFailure,
                                 context.work.exhausted() ? MovementStatus::workLimit
                                                          : MovementStatus::callbackFailure});
        }
        // Effects occurred before failure: no rollback/no-effects claim.
        receipt_ = ExecutionReceipt{
            command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
        return *receipt_;
    }
    ExecutionReceipt dispatch(const MovementCommand& command, WorkContext& context) {
        if (receipt_ && receipt_->execution == command.execution()
            && receipt_->sequence == command.sequence())
            return *receipt_;
        // One retained receipt, O(1) time/storage. An older command of this
        // grant has no cached outcome: report unknown WITHOUT replacing the
        // current receipt or reapplying effects. No unbounded command history.
        if ((owner_ == command.execution()
             || (receipt_ && receipt_->execution == command.execution()))
            && command.sequence() <= lastSequence_)
            return {
                command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
        if (command.before().body.value != identity_.value)
            return declined(command, {ExecutionIssue::invalidInput});
        if (command.kind() == MovementCommandKind::begin)
            return begin(command, context);
        if (owner_ != command.execution())
            return declined(command, {ExecutionIssue::ownership});
        if (command.sequence() != lastSequence_ + 1)
            return declined(command, {ExecutionIssue::invalidInput});
        lastSequence_ =
            command.sequence(); // Ordered refusal consumes a message, not a physical effect.
        if (!context.work.consume(1))
            return declined(command, {ExecutionIssue::movementFailure, MovementStatus::workLimit});
        if (command.kind() == MovementCommandKind::interrupt) {
            if (!active_ || command.coordination() != active_->coordination())
                return declined(command, {ExecutionIssue::invalidInput});
            stop_ = command;
            receipt_ = ExecutionReceipt{
                command.execution(), command.sequence(), ExecutionReceiptStatus::unknown, {}, {}};
            return *receipt_;
        }
        if (command.kind() == MovementCommandKind::transition) {
            if (!active_ || elapsed_ != active_->candidate().request().duration)
                return declined(command, {ExecutionIssue::invalidInput});
            return begin(command, context, true);
        }
        if (command.kind() != MovementCommandKind::advance)
            return declined(command, {ExecutionIssue::invalidInput});
        if (command.before().version != version_)
            return declined(command, {ExecutionIssue::staleObservation});
        if (scene_.revision() != command.candidate().sourceRevision()
            || command.model()->revision() != command.candidate().modelRevision())
            return declined(command, {ExecutionIssue::movementFailure, MovementStatus::stale});
        if (!active_ || command.coordination() != active_->coordination()
            || command.begin() != elapsed_ || command.end() <= elapsed_
            || command.end() > active_->candidate().request().duration)
            return declined(command, {ExecutionIssue::invalidInput});
        auto end = command.end();
        if (command.phaseFinal() && !landingTime(end))
            return declined(command, {ExecutionIssue::movementFailure, MovementStatus::refused});
        if (!advance(motion_, elapsed_, end, &command.candidate(), context, &command))
            return declined(command, lastPhysicsProblem_);
        elapsed_ = command.end();
        lastSequence_ = command.sequence();
        ++appliedCommands;
        if (command.phaseFinal() && !finishContact(command.candidate()))
            return appliedProblem(command, {ExecutionIssue::deviation});
        if (command.phaseFinal() && coordination_)
            coordination_->completed(command, snapshot());
        if (command.final()) {
            if (settings_.constraint == ForceConstraint::freeSpace)
                appliedForce_ = holdingForce();
            owner_.reset();
            active_.reset();
        }
        receipt_ = ExecutionReceipt{command.execution(),
                                    command.sequence(),
                                    ExecutionReceiptStatus::applied,
                                    {},
                                    snapshot(),
                                    command.coordination()};
        return *receipt_;
    }
    // Host-owned physical continuation while cancellation is pending. It may
    // finish an airborne committed primitive, then brake on a supported surface.
    // No kernel grant renewal, target-position snap or instantaneous zero speed.
    void safetyTick(double step, WorkContext& context) {
        lastPhysicsProblem_ = {};
        checkPhysical(stop_ && active_ && std::isfinite(step) && step > 0,
                      {ExecutionIssue::invalidInput},
                      "pending physical interruption");
        checkPhysical(context.work.consume(1),
                      {ExecutionIssue::movementFailure, MovementStatus::workLimit},
                      "physical safety budget");
        const auto held = protection();
        const auto duration = active_->candidate().request().duration;
        if (held || (active_->coordination() && elapsed_ < duration)) {
            const auto interval = held ? std::min(step, *held - clock_) : step;
            if (interval > 0) {
                const auto* branch = held ? coordination_->contingency(snapshot()) : nullptr;
                if (!continueContingency(branch, held.value_or(clock_), interval, context)
                    && elapsed_ < duration)
                    continueForStop(interval, context);
            }
            return;
        }
        if (settings_.constraint == ForceConstraint::freeSpace) {
            if (body_.velocity != Vec3{})
                brakeStep(step, context);
            else
                validateRest(context);
        } else if (!body_.support) {
            continueForStop(step, context);
        } else if (body_.velocity.length() > 0) {
            const auto speed = body_.velocity.length();
            const auto direction = body_.velocity.unit();
            requirePhysics(bool(direction), "physical braking direction");
            const auto time = std::min(step, speed / settings_.brakingAcceleration);
            ForceMotion brake{body_.position,
                              body_.velocity,
                              *direction * (-settings_.brakingAcceleration),
                              {},
                              0};
            const auto envelope = brake.bounds(0, time);
            requirePhysics(envelope && contacts_.covers(*envelope), "braking support coverage");
            requirePhysics(advance(brake, 0, time, active_->candidate(), context),
                           "braking collision");
            if (time == speed / settings_.brakingAcceleration)
                body_.velocity = {}; // Analytic zero-speed event, after finite deceleration.
        }
        if ((body_.support || settings_.constraint == ForceConstraint::freeSpace)
            && body_.velocity == Vec3{}) {
            if (settings_.constraint == ForceConstraint::freeSpace)
                appliedForce_ = holdingForce();
            checkPhysical(version_ != std::numeric_limits<std::uint64_t>::max(),
                          {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                          "physical version exhausted");
            owner_.reset();
            ++version_;
            receipt_ = ExecutionReceipt{stop_->execution(),
                                        stop_->sequence(),
                                        ExecutionReceiptStatus::applied,
                                        {},
                                        snapshot(),
                                        stop_->coordination()};
            stop_.reset();
            active_.reset();
            brake_.reset();
            branch_.reset();
        }
    }
    // Explicit host simulation, not a hidden navigation command or timer.
    // The free actuator stabilizes after arrival/release using bounded real
    // forces; callers choose every tick and supply the same physical grant.
    void idleTick(double step, WorkContext& context) {
        lastPhysicsProblem_ = {};
        checkPhysical(!owner_ && !active_ && !stop_ && std::isfinite(step) && step > 0,
                      {ExecutionIssue::invalidInput},
                      "idle physical state/step");
        checkPhysical(settings_.constraint == ForceConstraint::freeSpace && settings_.valid(),
                      {ExecutionIssue::invalidSettings},
                      "idle actuator capability");
        checkPhysical(context.work.consume(1),
                      {ExecutionIssue::movementFailure, MovementStatus::workLimit},
                      "physical idle budget");
        if (protection())
            return;
        if (body_.velocity != Vec3{}) {
            brakeStep(step, context);
            return;
        }
        const auto force = holdingForce();
        ForceMotion hold{body_.position,
                         body_.velocity,
                         (scene_.gravity() * settings_.mass + force) / settings_.mass,
                         {},
                         0};
        checkPhysical(advance(hold, 0, step, nullptr, context),
                      lastPhysicsProblem_,
                      "physical idle collision/coverage");
        appliedForce_ = force;
    }
    void impulse(Vec3 impulse) {
        body_.velocity = body_.velocity + impulse;
        ++version_;
    }
    bool stopping() const noexcept {
        return bool(stop_);
    }

private:
    std::optional<double> protection() const noexcept {
        return coordination_ ? coordination_->protectUntil(snapshot()) : std::nullopt;
    }

    bool
    continueContingency(const ForceStop* stop, double deadline, double step, WorkContext& context) {
        if (!stop) {
            requirePhysics(!branch_, "active contingency disappeared");
            return false;
        }
        const auto& description = stop->description();
        const auto switchTime = description.observation.time + description.switchOffset;
        if (clock_ < switchTime) {
            // The scheduler must publish this boundary to the other actors
            // before giving the host another tick.
            continueForStop(std::min(step, switchTime - clock_), context);
            return true;
        }
        if (branch_) {
            requirePhysics(*branch_ == description.revision
                               && scene_.revision() == description.observation.source
                               && deadline <= description.observation.time + description.coverage,
                           "active contingency changed");
        } else if (clock_ != switchTime || body_ != stop->start_
                   || scene_.revision() != description.observation.source
                   || deadline - switchTime < stop->duration_
                   || deadline > description.observation.time + description.coverage) {
            return false; // Missed the boundary: continue the nominal protected program.
        }
        const auto target = std::min(deadline, clock_ + step);
        checkPhysical(target > clock_,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "contingency clock interval");
        ForceStop::Window path(*stop, clock_ - switchTime, target - switchTime, target - clock_);
        checkPhysical(applyTrace(path, stop->sample(path.last), nullptr, context, &*active_),
                      lastPhysicsProblem_,
                      "contingency brake or hold refused");
        branch_ = description.revision;
        appliedForce_ = path.last < stop->duration_                        ? stop->force_
                        : settings_.constraint == ForceConstraint::support ? Vec3{}
                                                                           : holdingForce();
        return true;
    }

    void continueForStop(double step, WorkContext& context) {
        const auto requested = std::min(active_->candidate().request().duration, elapsed_ + step);
        auto end = requested;
        const bool final = requested == active_->candidate().request().duration;
        if (final)
            requirePhysics(landingTime(end), "physical interruption landing");
        checkPhysical(advance(motion_, elapsed_, end, &active_->candidate(), context, &*active_),
                      lastPhysicsProblem_,
                      "physical interruption path");
        elapsed_ = requested;
        if (final) {
            requirePhysics(finishContact(active_->candidate()), "physical interruption contact");
            if (coordination_)
                coordination_->completed(*active_, snapshot());
        }
    }

    void checkPhysical(bool value, const ExecutionProblem& problem, const char* message) {
        if (value)
            return;
        lastPhysicsProblem_ = problem;
        if (stop_)
            receipt_ = ExecutionReceipt{stop_->execution(),
                                        stop_->sequence(),
                                        ExecutionReceiptStatus::unknown,
                                        problem,
                                        {}};
        throw std::runtime_error(message);
    }
    Vec3 holdingForce() {
        checkPhysical(settings_.valid() && body_.hostState == 0,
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
    bool
    checkTrace(MovementTrajectory& path, const MovementCandidate* candidate, WorkContext& context) {
        const auto source = scene_.revision();
        const auto version = version_;
        MovementBodyCheck checked;
        try {
            checked = candidate ? scene_.validate(*candidate, path, context)
                                : scene_.validateActual(identity_, path, context);
        } catch (const std::bad_alloc&) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure,
                                   MovementStatus::allocationFailure};
            return false;
        } catch (...) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure,
                                   MovementStatus::callbackFailure};
            return false;
        }
        if (context.work.exhausted()) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure, MovementStatus::workLimit};
            return false;
        }
        if (scene_.revision() != source || checked.source != source) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure, MovementStatus::stale};
            return false;
        }
        if (version_ != version) {
            lastPhysicsProblem_ = {ExecutionIssue::staleObservation};
            return false;
        }
        if (checked.status != MovementStatus::ready) {
            lastPhysicsProblem_ = {
                ExecutionIssue::movementFailure, checked.status, checked.refusal};
            return false;
        }
        if (checked.coverage != MovementCoverage::wholeMovement) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure,
                                   MovementStatus::unsupported,
                                   MovementRefusal::coverage};
            return false;
        }
        if (checked.refusal != MovementRefusal::none) {
            lastPhysicsProblem_ = {ExecutionIssue::invalidInput};
            return false;
        }
        return true;
    }
    void validateRest(WorkContext& context) {
        const auto force = holdingForce();
        ForceMotion hold{body_.position, body_.velocity, {}, {}, 0};
        ForceTrajectory actual(hold, 0, 0);
        checkPhysical(checkTrace(actual, nullptr, context),
                      lastPhysicsProblem_,
                      "rest body collision/coverage");
        appliedForce_ = force;
    }
    struct Brake {
        ForceMotion motion;
        double duration, elapsed;
        SourceRevision source;
        std::uint64_t version;
        Vec3 force;
    };
    Brake
    prepareBrake(const MovementState& initial, double time, double step, WorkContext& context) {
        const auto supported = settings_.constraint == ForceConstraint::support;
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
        if (time + duration == time) {
            // Positive motion must advance the published clock. Choose a
            // representable physical interval, then REDUCE braking force;
            // never increment the clock independently or erase the initial
            // velocity. Fixed 3D: O(1) arithmetic/storage, no allocation.
            // Full sweep/step validation and callback costs remain below.
            duration = std::nextafter(time, std::numeric_limits<double>::infinity()) - time;
            acceleration = speed / duration;
            checkPhysical(std::isfinite(duration) && duration > 0 && duration <= step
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
        checkPhysical((!supported || (envelope && contacts_.covers(*envelope)))
                          && checkTrace(whole, nullptr, context),
                      lastPhysicsProblem_,
                      "complete stopping sweep refused");
        return {motion, duration, 0, scene_.revision(), version_, force};
    }
    void brakeStep(double step, WorkContext& context) {
        // One cached control profile, O(1) retained state/epoch lookup. Reuse its
        // complete-sweep proof only while world/body versions stay unchanged;
        // EVERY published step is still checked. A real perturbation/edition
        // recomputes from actual state, never from a predicted destination.
        if (!brake_ || brake_->source != scene_.revision() || brake_->version != version_)
            brake_ = prepareBrake(body_, clock_, step, context);
        const auto end = std::min(brake_->duration, brake_->elapsed + step);
        checkPhysical(end > brake_->elapsed,
                      {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                      "stopping step range");
        checkPhysical(advance(brake_->motion, brake_->elapsed, end, nullptr, context),
                      lastPhysicsProblem_,
                      "stopping physical step");
        brake_->elapsed = end;
        brake_->version = version_;
        appliedForce_ = brake_->force;
        if (end == brake_->duration) {
            // Finite analytic zero-speed event, NOT an instant stop command.
            // Only roundoff already bounded by the explicit event tolerance is
            // projected; position remains the independent force integral.
            checkPhysical(body_.velocity.length() <= settings_.settlingSpeedTolerance,
                          {ExecutionIssue::movementFailure, MovementStatus::numericRange},
                          "stopping event residual");
            const auto restingSupport = support(body_.position, {});
            body_.velocity = {};
            body_.support = restingSupport;
            brake_.reset();
        }
    }
    ExecutionReceipt declined(const MovementCommand& c, ExecutionProblem problem) {
        ExecutionReceipt result{
            c.execution(), c.sequence(), ExecutionReceiptStatus::declined, problem, snapshot()};
        if (!owner_ || owner_ == c.execution())
            receipt_ = result;
        return result;
    }
    ExecutionReceipt appliedProblem(const MovementCommand& c, ExecutionProblem problem) {
        receipt_ = ExecutionReceipt{c.execution(),
                                    c.sequence(),
                                    ExecutionReceiptStatus::applied,
                                    problem,
                                    snapshot(),
                                    c.coordination()};
        return *receipt_;
    }
    std::optional<MovementSupport> support(Vec3 position, Vec3 velocity) const {
        return contacts_.contact(position, velocity);
    }
    ExecutionReceipt
    begin(const MovementCommand& c, WorkContext& context, bool transition = false) {
        if (transition ? owner_ != c.execution() : bool(owner_))
            return declined(c, {ExecutionIssue::ownership});
        if (!transition && !context.work.consume(1))
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::workLimit});
        if ((!transition && c.sequence() != 1) || c.before().version != version_
            || c.candidate().request().initial != body_)
            return declined(c, {ExecutionIssue::staleObservation});
        if (scene_.revision() != c.candidate().sourceRevision()
            || c.model()->revision() != c.candidate().modelRevision())
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::stale});
        if (!settings_.valid())
            return declined(c, {ExecutionIssue::invalidSettings});
        if (settings_.constraint == ForceConstraint::support
            && !c.candidate().request().terminal.support)
            return declined(c,
                            {ExecutionIssue::movementFailure,
                             MovementStatus::unsupported,
                             MovementRefusal::capability});
        if (settings_.constraint == ForceConstraint::freeSpace) {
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
        if (c.before().version != version_ || c.candidate().request().initial != body_)
            return declined(c, {ExecutionIssue::staleObservation});
        auto f0 = (a.sample.acceleration - scene_.gravity()) * settings_.mass,
             f1 = (b.sample.acceleration - scene_.gravity()) * settings_.mass;
        f0.x *= horizontalGain;
        f0.z *= horizontalGain;
        f1.x *= horizontalGain;
        f1.z *= horizontalGain;
        if (!f0.finite() || !f1.finite() || f0.length() > settings_.maximumForce
            || f1.length() > settings_.maximumForce
            || c.candidate().program().initialVelocityChange.length()
                   > settings_.maximumImpulseSpeed
            || c.candidate().program().terminalVelocityChange.length()
                   > settings_.maximumImpulseSpeed)
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::unsupported});
        const auto initial = body_.velocity + c.candidate().program().initialVelocityChange;
        const auto acceleration = scene_.gravity() + f0 / settings_.mass;
        const auto jerk = (f1 - f0) / (settings_.mass * c.candidate().request().duration);
        // Integral coefficients come from actual force/mass/gravity and actual
        // body state; model position/velocity samples are deliberately unused.
        const auto initialSupport = support(body_.position, initial);
        if (c.before().version != version_ || scene_.revision() != c.candidate().sourceRevision()
            || c.model()->revision() != c.candidate().modelRevision())
            return declined(c, {ExecutionIssue::staleObservation});
        if (protection())
            return declined(c, {ExecutionIssue::movementFailure, MovementStatus::stale});
        if (coordination_) {
            const auto admitted = coordination_->admit(c, snapshot(), context);
            if (admitted.issue != ExecutionIssue::none)
                return declined(c, admitted);
        } else if (c.coordination())
            return declined(c,
                            {ExecutionIssue::movementFailure,
                             MovementStatus::unsupported,
                             MovementRefusal::capability});
        motion_ = {body_.position, initial, acceleration, jerk, 0};
        body_.velocity = initial;
        body_.support = initialSupport;
        appliedForce_ = f0;
        owner_ = c.execution();
        active_ = c;
        brake_.reset();
        elapsed_ = 0;
        lastSequence_ = c.sequence();
        ++version_;
        ++appliedCommands;
        receipt_ = ExecutionReceipt{c.execution(),
                                    c.sequence(),
                                    ExecutionReceiptStatus::applied,
                                    {},
                                    snapshot(),
                                    c.coordination()};
        return *receipt_;
    }
    bool landingTime(double& end) const {
        if (!active_
            || active_->candidate().program().contact != MovementContact::takeoffAndLanding)
            return true;
        // This host's supports are horizontal, gravity uniform and vertical
        // control acceleration constant. Solve the actual descending contact.
        if (motion_.position.y != contacts_.plane() || motion_.jerk.y != 0
            || motion_.acceleration.y >= 0)
            return false;
        const auto contact = -2 * motion_.velocity.y / motion_.acceleration.y;
        if (!std::isfinite(contact)
            || std::abs(contact - active_->candidate().request().duration)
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
                 const MovementCommand* scheduled = nullptr) {
        if (!std::isfinite(begin) || !std::isfinite(end) || end < begin) {
            lastPhysicsProblem_ = {ExecutionIssue::invalidInput};
            return false;
        }
        ForceTrajectory actual(motion, begin, end);
        return applyTrace(actual, motion.sample(end), candidate, context, scheduled);
    }
    bool applyTrace(MovementTrajectory& actual,
                    const MovementSample& state,
                    const MovementCandidate* candidate,
                    WorkContext& context,
                    const MovementCommand* scheduled) {
        const auto source = scene_.revision();
        const auto version = version_;
        const auto gravity = scene_.gravity();
        if (!context.work.consume(1)) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure, MovementStatus::workLimit};
            return false;
        }
        if (!checkTrace(actual, candidate, context))
            return false;
        if (!state.position.finite() || !state.velocity.finite()) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure, MovementStatus::numericRange};
            return false;
        }
        const auto next = clock_ + actual.duration();
        if (!std::isfinite(next) || (actual.duration() > 0 && next <= clock_)
            || version_ == std::numeric_limits<std::uint64_t>::max()) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure, MovementStatus::numericRange};
            return false;
        }
        const auto currentSupport = support(state.position, state.velocity);
        if (scene_.revision() != source || version_ != version) {
            lastPhysicsProblem_ = {ExecutionIssue::movementFailure, MovementStatus::stale};
            return false;
        }
        if (scheduled && coordination_) {
            lastPhysicsProblem_ = coordination_->advance(*scheduled, snapshot(), next, context);
            if (lastPhysicsProblem_.issue != ExecutionIssue::none)
                return false;
        }
        body_ = {state.position, state.velocity, currentSupport, state.hostState};
        clock_ = next;
        appliedForce_ = (state.acceleration - gravity) * settings_.mass;
        ++version_;
        ++physicsSteps;
        return true;
    }
    bool finishContact(const MovementCandidate& candidate) {
        if (candidate.program().contact == MovementContact::takeoffAndLanding) {
            // Contact constraint projection is onto the PHYSICAL floor plane,
            // not the destination. Its impact time was solved from dynamics.
            if (std::abs(body_.position.y - contacts_.plane()) > settings_.contactPositionTolerance
                || body_.velocity.y > 0)
                return false;
            const auto impulse = -body_.velocity.y;
            if (impulse > settings_.maximumImpulseSpeed
                || std::abs(impulse - candidate.program().terminalVelocityChange.y)
                       > settings_.impulseSpeedTolerance)
                return false;
            body_.position.y = contacts_.plane();
            body_.velocity.y = 0;
            ++normalContacts;
        } else
            body_.velocity = body_.velocity + candidate.program().terminalVelocityChange;
        body_.support = support(body_.position, body_.velocity);
        return !candidate.request().terminal.support || body_.support.has_value();
    }
    ForceWorld& scene_;
    const GroundContacts& contacts_;
    MovementBody identity_;
    MovementState body_;
    ForceBodySettings settings_;
    ForceCoordination* coordination_;
    ForceMotion motion_{};
    std::optional<SourceRevision> owner_;
    std::optional<MovementCommand> active_, stop_;
    std::optional<ExecutionReceipt> receipt_;
    ExecutionProblem lastPhysicsProblem_{};
    std::optional<Brake> brake_;
    std::optional<SourceRevision> branch_;
    Vec3 appliedForce_{};
    double clock_{}, elapsed_{};
    std::uint64_t version_{1}, lastSequence_{};
};
} // namespace rgn::studio::simulation
