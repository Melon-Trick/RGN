// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/path_following.h>
#include "detail/oriented_following.h"
#include "detail/phase_world.h"
#include "phase_semantics.h"
#include "steering_status.h"
#include "../motion/avoidance/detail/orca_population.h"
#include "../support/quota_resource.h"
#include "../support/shared_resource_allocator.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace rgn {
namespace {
struct Failure {
    MovementStatus status;
    MovementRefusal refusal{MovementRefusal::none};
};
void require(bool value, MovementStatus status) {
    if (!value)
        throw Failure{status};
}
bool nonnegative(double v) {
    return std::isfinite(v) && v >= 0;
}
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
struct Model {
    std::shared_ptr<const MovementModel> value;
    SourceRevision revision;
};
using navigation_detail::movementStatus;
Failure avoidanceFailure(avoidance_detail::OrcaPopulationStatus status) {
    using Status = avoidance_detail::OrcaPopulationStatus;
    switch (status) {
        case Status::stale:
            return {MovementStatus::stale};
        case Status::workLimit:
            return {MovementStatus::workLimit};
        case Status::numericRange:
            return {MovementStatus::numericRange};
        case Status::neighborLimit:
            return {MovementStatus::phaseLimit};
        case Status::missingCoverage:
        case Status::notSeparated:
            return {MovementStatus::unsupported, MovementRefusal::coverage};
        case Status::noCandidate:
            return {MovementStatus::refused, MovementRefusal::velocity};
        default:
            return {MovementStatus::invalidInput};
    }
}

std::size_t neighborCapacity(const AvoidancePhaseInput& input,
                             const PathAvoidanceSettings& settings) {
    // Exact observation matching established a valid self index. Bound storage
    // by both the profile grant and the number of other observed bodies.
    return std::min(settings.maximumNeighbors,
                    input.population.source()->observations().size() - 1);
}

MovementStatus validatePermit(const AvoidancePhaseInput& input,
                              const MovementObservation& observation,
                              double duration,
                              WorkBudget& work) {
    const auto* permit = input.permit;
    if (input.commitments.empty())
        return permit ? MovementStatus::invalidInput : MovementStatus::ready;
    if (!permit)
        return MovementStatus::missingData;
    if (!permit->revision.identity || !permit->revision.revision
        || permit->peers.size() != input.commitments.size())
        return MovementStatus::invalidInput;
    const auto& source = input.population.source()->description();
    if (permit->population != source.revision || permit->frame != source.frame
        || permit->body.value != observation.body.value
        || permit->observationVersion != observation.version
        || permit->sampledAt != observation.time || permit->duration != duration)
        return MovementStatus::stale;
    // Both lists are borrowed. Compare C peers with O(C) charged work and O(1)
    // scratch after the caller has matched the snapshot and bounded its size.
    for (std::size_t i = 0; i < permit->peers.size(); ++i) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        const auto& peer = permit->peers[i];
        const auto& commitment = input.commitments[i];
        const auto& applied = commitment.engagement.observation();
        if (peer.body.value != applied.body.value || peer.execution != applied.owner
            || peer.observationVersion != applied.version
            || peer.receiptSequence != commitment.engagement.receiptSequence()
            || peer.trackingError != commitment.trackingError
            || peer.contingency != commitment.contingencyRevision())
            return MovementStatus::stale;
    }
    return MovementStatus::ready;
}

class Following final : public PathFollowingPolicy {
public:
    Following(std::shared_ptr<const SteeringRegistry> registry,
              const PathFollowingSettings& s,
              PathFollowingPermissions p,
              SteeringSettings steering,
              MovementChecks checks,
              MovementWorld& world,
              SourceRevision revision,
              std::pmr::memory_resource& memory)
        : registry_(std::move(registry)), key_(s.strategy, &memory), steering_(steering),
          distance_(s.lookAheadDistance), cost_(s.maximumPhaseCost),
          scan_(s.maximumLookAheadPhases), scratch_(s.maximumScratchBytes), checks_(checks),
          world_(world), revision_(revision), input_(p.input), source_(world.revision()),
          permission_(p.revision), avoidance_(s.avoidance), models_(&memory), fixed_(&memory),
          weights_(&memory) {}
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    SourceRevision inputRevision() const noexcept override {
        return input_;
    }
    SourceRevision permissionsRevision() const noexcept override {
        return permission_;
    }
    MovementBodyCheck validatePrepared(const MovementPhaseContext& c,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       WorkContext& work) const override {
        if (!avoidance_)
            return MovementPhasePolicy::validatePrepared(c, candidate, trajectory, work);
        const auto finish = [&](MovementStatus status) {
            return MovementBodyCheck{status,
                                     MovementRefusal::none,
                                     MovementCoverage::wholeMovement,
                                     candidate.sourceRevision()};
        };
        if (!c.avoidance)
            return finish(MovementStatus::missingData);
        const auto& input = *c.avoidance;
        if (oriented_ && !input.selfHullCoversPhase)
            return {MovementStatus::unsupported,
                    MovementRefusal::coverage,
                    MovementCoverage::wholeMovement,
                    candidate.sourceRevision()};
        const auto matched =
            avoidance_detail::matchAvoidanceObservation(input, avoidance_->frame, c.observation);
        if (matched != MovementStatus::ready)
            return finish(matched);
        const auto capacity = neighborCapacity(input, *avoidance_);
        if (input.commitments.size() > capacity)
            return finish(MovementStatus::phaseLimit);
        const auto admitted =
            validatePermit(input, c.observation, trajectory.duration(), work.work);
        if (admitted != MovementStatus::ready)
            return finish(admitted);
        if (!work.work.consume(capacity))
            return finish(MovementStatus::workLimit);
        std::pmr::vector<std::size_t> indices(capacity, &work.memory);
        return avoidance_detail::verifyAvoidancePhase(
            input.population,
            {input.population.source()->description().revision,
             avoidance_->frame,
             input.selfIndex,
             avoidance_->trackingError,
             avoidance_->maximumSubdivision},
            c.observation,
            candidate,
            trajectory,
            indices,
            work,
            input.commitments);
    }
    PathFollowingEvaluation evaluate(const MovementPhaseContext& c,
                                     WorkContext& context) const override {
        PathFollowingEvaluation out{
            {{MovementStatus::invalidInput, MovementRefusal::none, {}}, cost_}, {}, {}, {}};
        if (busy_) {
            fault_ = true;
            return out;
        }
        busy_ = true;
        fault_ = false;
        Leave leave{busy_};
        const auto before = context.work.used();
        detail::QuotaResource memory(scratch_, context.memory);
        const auto health = [&] {
            require(!fault_, MovementStatus::invalidInput);
            require(!context.work.exhausted(), MovementStatus::workLimit);
            require(!memory.exhausted(), MovementStatus::memoryLimit);
            require(!memory.allocationFailed(), MovementStatus::allocationFailure);
            require(world_.revision() == source_ && c.guide.revision() == input_
                        && c.guide.sourceRevision() == source_,
                    MovementStatus::stale);
        };
        const auto charge = [&] {
            require(context.work.consume(1), MovementStatus::workLimit);
            health();
        };
        const auto epochs = [&] {
            for (const auto& model : models_) {
                charge();
                require(model.value->revision() == model.revision, MovementStatus::stale);
            }
        };
        try {
            health();
            charge();
            epochs();
            const auto phases = c.guide.phases();
            require(c.phase < phases.size()
                        && c.observation.body.value == c.guide.request().body.value,
                    MovementStatus::invalidInput);
            require(c.observation.source == source_, MovementStatus::stale);
            require(c.observation.state.position.finite() && c.observation.state.velocity.finite(),
                    MovementStatus::invalidInput);
            const auto& current = phases[c.phase];
            auto endpoint = current.candidate.request().terminal;
            if (avoidance_) {
                charge();
                require(c.avoidance != nullptr, MovementStatus::missingData);
                const auto& input = *c.avoidance;
                const auto matched = avoidance_detail::matchAvoidanceObservation(
                    input, avoidance_->frame, c.observation);
                require(matched == MovementStatus::ready, matched);
                if (oriented_ && !input.selfHullCoversPhase)
                    throw Failure{MovementStatus::unsupported, MovementRefusal::coverage};
                const auto duration = current.candidate.request().duration;
                if (duration > input.population.settings().horizon)
                    throw Failure{MovementStatus::unsupported, MovementRefusal::duration};
                require(input.commitments.size() <= neighborCapacity(input, *avoidance_),
                        MovementStatus::phaseLimit);
                const auto covered =
                    avoidance_detail::validateAvoidanceCommitments(input, duration, context.work);
                if (covered != MovementStatus::ready)
                    throw Failure{covered,
                                  covered == MovementStatus::unsupported ? MovementRefusal::duration
                                                                         : MovementRefusal::none};
                const auto admitted = validatePermit(input, c.observation, duration, context.work);
                require(admitted == MovementStatus::ready, admitted);
            }
            const auto allowed = [&](const MovementModel* model) {
                const auto less = [&](const Model& a, const MovementModel* b) {
                    charge();
                    return std::less<const MovementModel*>{}(a.value.get(), b);
                };
                const auto i = std::lower_bound(models_.begin(), models_.end(), model, less);
                return i != models_.end() && i->value.get() == model;
            };
            const auto editable = [&](std::size_t index) {
                charge();
                if (!detail::editablePhaseVelocity(phases, index))
                    return false;
                const bool fence = std::binary_search(
                    fixed_.begin(), fixed_.end(), index + 1, [&](auto a, auto b) {
                        charge();
                        return a < b;
                    });
                return !fence && allowed(phases[index].model.get())
                       && allowed(phases[index + 1].model.get());
            };
            if (oriented_ && !avoidance_)
                require(!c.avoidance, MovementStatus::unsupported);
            const bool adaptive = !key_.empty();
            const bool poseEditable =
                oriented_ && c.adjustableSteeringPose && (!adaptive || c.adjustableVelocity)
                && detail::editableSteeringPose(phases, c.phase) && editable(c.phase);
            if (oriented_ && (!adaptive || !poseEditable)) {
                std::pmr::monotonic_buffer_resource scratch(&memory);
                WorkContext orientedWork{context.work, scratch};
                oriented_->evaluate(out,
                                    c,
                                    current.candidate.request(),
                                    poseEditable,
                                    *registry_,
                                    steering_,
                                    orientedWork);
            } else if (oriented_ || (c.adjustableVelocity && editable(c.phase))) {
                // The linear and angular evaluations share the phase's term cap.
                require(!oriented_ || steering_.maximumTerms >= 2, MovementStatus::phaseLimit);
                Vec3 point = endpoint.position;
                double remaining = distance_;
                // W scanned future phases, M permitted models, F fences:
                // O(W*(log(M+1)+log(F+1))) selection time, O(1) local
                // storage, no nearest-point search or O(P) per-agent guide copy.
                // The two complete permission-epoch scans add O(M) metadata.
                // Includes fixed endpoint as target, NEVER traverses its barrier.
                // Physics/registry work and bounded allocator storage are extra.
                for (std::size_t n = 0, i = c.phase + 1;
                     n < scan_ && i < phases.size() && remaining > 0;
                     ++n, ++i) {
                    charge();
                    ++out.statistics.scannedPhases;
                    const auto next = phases[i].candidate.request().terminal.position;
                    const auto offset = next - point;
                    require(offset.finite(), MovementStatus::numericRange);
                    const auto length = offset.length();
                    require(std::isfinite(length), MovementStatus::numericRange);
                    if (length > remaining) {
                        const auto ratio = remaining / length;
                        point = {std::lerp(point.x, next.x, ratio),
                                 std::lerp(point.y, next.y, ratio),
                                 std::lerp(point.z, next.z, ratio)};
                        break;
                    }
                    point = next;
                    remaining -= length;
                    if (!editable(i))
                        break;
                }
                require(point.finite(), MovementStatus::numericRange);
                out.targetPoint = point;
                // Standard callback-local pool reuses scratch released by each
                // common preparation instead of accumulating one arena per
                // trial on the owner's outer arena. Implementation chunk sizes
                // are NOT assumed O(1): all live chunks share this public cap.
                {
                    // At most one preparation is live at a time. Request the
                    // smallest replenishment batch rather than speculatively
                    // retaining a geometric batch for simultaneous trials.
                    // Same <=2K preparations/O(1) local states; pool metadata/
                    // size classes are STL-dependent and charged by the quota.
                    // Upstream allocation costs are excluded; no CPU gain or
                    // exact one-block allocation is assumed. Comparable Debug
                    // evidence is retained in docs/kernel.md (T16d.2).
                    std::pmr::pool_options options;
                    options.max_blocks_per_chunk = 1;
                    std::pmr::unsynchronized_pool_resource pool(options, &memory);
                    const std::array<SteeringTerm, 1> terms{{{key_, point, 1}}};
                    const auto preferred = registry_->evaluate(terms,
                                                               c.observation.state,
                                                               current.candidate.request().duration,
                                                               steering_,
                                                               context.work,
                                                               pool);
                    health();
                    const auto status = movementStatus(preferred.status);
                    if (status != MovementStatus::ready)
                        throw Failure{status};
                    require(bool(preferred.velocity), MovementStatus::invalidInput);
                    out.preference = preferred.velocity;
                    WorkContext trialWork{context.work, pool};
                    std::optional<SteeringPhaseTarget> facing;
                    if (oriented_) {
                        auto angular = oriented_->prefer(c.observation,
                                                         current.candidate.request().duration,
                                                         *registry_,
                                                         steering_,
                                                         trialWork);
                        health();
                        require(angular.status == MovementStatus::ready, angular.status);
                        require(angular.target && angular.target->angularVelocity,
                                MovementStatus::invalidInput);
                        facing = std::move(angular.target);
                    }
                    // Build K bounded constraints once. The explicit W weight
                    // trials share those O(K) buffers and each project in
                    // O(K^3) worst case. Physical trial costs are separate.
                    std::optional<avoidance_detail::OrcaConstraints> constraints;
                    std::pmr::vector<std::size_t> indices(&pool);
                    std::pmr::vector<avoidance_detail::VelocityPlane> planes(&pool);
                    if (avoidance_) {
                        const auto& input = *c.avoidance;
                        const auto capacity = neighborCapacity(input, *avoidance_);
                        require(context.work.consume(capacity), MovementStatus::workLimit);
                        indices.resize(capacity);
                        planes.resize(capacity);
                        constraints = avoidance_detail::constrainOrca(
                            input.population,
                            {input.population.source()->description().revision,
                             avoidance_->frame,
                             c.observation.time,
                             input.selfIndex,
                             *preferred.velocity,
                             steering_.maximumSpeed,
                             {}},
                            indices,
                            planes,
                            context.work,
                            input.commitments);
                        if (constraints->status != avoidance_detail::OrcaPopulationStatus::ready)
                            throw avoidanceFailure(constraints->status);
                        health();
                    }
                    Failure rejected{MovementStatus::refused, MovementRefusal::capability};
                    bool found = false;
                    const auto trial = [&](const PreparedMovementPhase& base,
                                           MovementState initial,
                                           MovementState terminal,
                                           MovementWorld& trialWorld) {
                        charge();
                        require(base.model->revision() == base.candidate.modelRevision(),
                                MovementStatus::stale);
                        auto request = base.candidate.request();
                        request.initial = initial;
                        request.terminal = terminal;
                        const auto result = prepareMovement(
                            *base.model, request, trialWorld, checks_, context.work, pool);
                        health();
                        require(static_cast<unsigned>(result.status)
                                        <= static_cast<unsigned>(MovementStatus::phaseLimit)
                                    && static_cast<unsigned>(result.refusal)
                                           <= static_cast<unsigned>(MovementRefusal::endpoint),
                                MovementStatus::invalidInput);
                        if (result.status == MovementStatus::refused
                            || result.status == MovementStatus::unsupported) {
                            rejected = {facing && avoidance_ ? result.status
                                                             : MovementStatus::refused,
                                        result.refusal};
                            return false;
                        }
                        if (result.status != MovementStatus::ready)
                            throw Failure{result.status};
                        require(result.candidate
                                    && result.candidate->modelRevision()
                                           == base.candidate.modelRevision(),
                                MovementStatus::stale);
                        require(detail::preservesPhaseEvents(base.candidate, *result.candidate),
                                MovementStatus::invalidInput);
                        if (result.candidate->program().cost > cost_) {
                            rejected = {MovementStatus::refused, MovementRefusal::capability};
                            return false;
                        }
                        return true;
                    };
                    // K explicit weights: <=2K common preparations, first
                    // feasible pair wins. An oriented selection reads once,
                    // then resolves at most K coupled endpoints. O(K) arithmetic and
                    // O(1) local states, plus physics/validation callbacks and
                    // pool chunks under scratch cap. Oriented avoidance checks
                    // the neighbors on each current trial, not on a hypothetical
                    // next observation. No retained trials, zero
                    // budget renewal or implicit extra weight/guide fallback.
                    for (const auto weight : weights_) {
                        charge();
                        ++out.statistics.attempts;
                        const auto guide = endpoint.velocity;
                        const auto wish = *preferred.velocity;
                        auto candidate = endpoint;
                        candidate.velocity = {std::lerp(guide.x, wish.x, weight),
                                              std::lerp(guide.y, wish.y, weight),
                                              std::lerp(guide.z, wish.z, weight)};
                        require(candidate.velocity.finite(), MovementStatus::numericRange);
                        if (constraints) {
                            const auto projected = avoidance_detail::projectOrca(
                                *constraints, planes, candidate.velocity, context.work);
                            if (!projected.velocity)
                                throw avoidanceFailure(projected.status);
                            candidate.velocity = *projected.velocity;
                        }
                        const auto feasible = [&](MovementWorld& currentWorld) {
                            const auto& next = phases[c.phase + 1];
                            return trial(current, c.observation.state, candidate, currentWorld)
                                   && trial(
                                       next, candidate, next.candidate.request().terminal, world_);
                        };
                        bool selected;
                        if (facing) {
                            charge();
                            facing->velocity = candidate.velocity;
                            const auto& guide = current.candidate.request();
                            const SteeringLocomotionInput input{c.observation,
                                                                steering_,
                                                                &*facing->facing,
                                                                facing->velocity,
                                                                facing->angularVelocity,
                                                                guide.duration,
                                                                &guide.terminal};
                            const auto resolved = oriented_->resolve(input, trialWork);
                            health();
                            require(static_cast<unsigned>(resolved.status)
                                            <= static_cast<unsigned>(MovementStatus::phaseLimit)
                                        && static_cast<unsigned>(resolved.refusal)
                                               <= static_cast<unsigned>(MovementRefusal::endpoint)
                                        && bool(resolved.state)
                                               == (resolved.status == MovementStatus::ready),
                                    MovementStatus::invalidInput);
                            if (resolved.status == MovementStatus::refused
                                || resolved.status == MovementStatus::unsupported) {
                                rejected = {MovementStatus::refused, resolved.refusal};
                                continue;
                            }
                            require(resolved.status == MovementStatus::ready, resolved.status);
                            require(resolved.refusal == MovementRefusal::none
                                        && resolved.state->position == candidate.position
                                        && resolved.state->support == candidate.support
                                        && resolved.state->velocity.finite(),
                                    MovementStatus::invalidInput);
                            if ((resolved.state->velocity - candidate.velocity).length()
                                > checks_.velocityTolerance) {
                                rejected = {MovementStatus::refused, MovementRefusal::velocity};
                                continue;
                            }
                            candidate = *resolved.state;
                            navigation_detail::PhaseWorld checked(world_, *this, c, &*facing);
                            selected = feasible(checked);
                            require(facing->world->steeringFrame() == facing->epoch.frame,
                                    MovementStatus::stale);
                        } else {
                            selected = feasible(world_);
                        }
                        if (selected) {
                            endpoint = candidate;
                            out.statistics.selectedWeight = weight;
                            found = true;
                            break;
                        }
                    }
                    if (!found)
                        throw rejected;
                    if (facing) {
                        out.target.endpoint = {
                            MovementStatus::ready, MovementRefusal::none, endpoint};
                        out.target.steering = std::move(facing);
                    }
                }
            }
            epochs();
            health();
            if (!oriented_)
                out.target.endpoint = {MovementStatus::ready, MovementRefusal::none, endpoint};
            if (avoidance_ && c.avoidance && c.avoidance->permit)
                out.target.coordination = c.avoidance->permit->revision;
        } catch (Failure failure) {
            out.target.endpoint = {failure.status, failure.refusal, {}};
        } catch (const std::bad_alloc&) {
            out.target.endpoint = {MovementStatus::allocationFailure, MovementRefusal::none, {}};
        } catch (...) {
            out.target.endpoint = {MovementStatus::callbackFailure, MovementRefusal::none, {}};
        }
        // Recheck AFTER pool retirement, including allocator-triggered reentry,
        // epoch changes or a swallowed allocation/work failure. No effects.
        try {
            health();
        } catch (Failure failure) {
            out.target.endpoint = {failure.status, failure.refusal, {}};
        }
        if (out.target.endpoint.status != MovementStatus::ready)
            out.target.steering.reset();
        out.statistics.work = context.work.used() - before;
        out.statistics.peakBytes = memory.peak();
        return out;
    }
    std::shared_ptr<const SteeringRegistry> registry_;
    std::pmr::string key_;
    SteeringSettings steering_;
    double distance_, cost_;
    std::size_t scan_, scratch_;
    MovementChecks checks_;
    MovementWorld& world_;
    SourceRevision revision_, input_, source_, permission_;
    std::optional<PathAvoidanceSettings> avoidance_;
    std::shared_ptr<const navigation_detail::OrientedFollowing> oriented_;
    std::pmr::vector<Model> models_;
    std::pmr::vector<std::size_t> fixed_;
    std::pmr::vector<double> weights_;
    mutable bool busy_{}, fault_{};
};
}
bool validPathFollowingSettings(const PathFollowingSettings& s) noexcept {
    return !s.strategy.empty() && nonnegative(s.lookAheadDistance)
           && nonnegative(s.maximumPhaseCost)
           && (!s.avoidance
               || (s.avoidance->frame.identity && s.avoidance->frame.revision
                   && nonnegative(s.avoidance->trackingError)));
}
MovementStatus validatePathFollowingWeights(std::span<const double> weights,
                                            WorkBudget& work) noexcept {
    if (weights.empty())
        return MovementStatus::invalidSettings;
    std::optional<double> last;
    for (const auto weight : weights) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        if (!nonnegative(weight) || weight > 1 || (last && weight >= *last))
            return MovementStatus::invalidSettings;
        last = weight;
    }
    return MovementStatus::ready;
}
PathFollowingBuilder& PathFollowingBuilder::steering(std::shared_ptr<const SteeringRegistry> v,
                                                     SteeringSettings settings) noexcept {
    if (busy_)
        fault_ = true;
    else {
        steering_ = std::move(v);
        steeringSettings_ = settings;
    }
    return *this;
}
PathFollowingBuilder& PathFollowingBuilder::settings(const PathFollowingSettings& v) noexcept {
    if (busy_)
        fault_ = true;
    else
        settings_ = &v;
    return *this;
}
PathFollowingBuilder& PathFollowingBuilder::permissions(PathFollowingPermissions v) noexcept {
    if (busy_)
        fault_ = true;
    else
        permissions_ = v;
    return *this;
}
PathFollowingBuilder& PathFollowingBuilder::weights(std::span<const double> v) noexcept {
    if (busy_)
        fault_ = true;
    else
        weights_ = v;
    return *this;
}
PathFollowingBuilder& PathFollowingBuilder::checks(MovementChecks v) noexcept {
    if (busy_)
        fault_ = true;
    else
        checks_ = v;
    return *this;
}
PathFollowingBuilder& PathFollowingBuilder::oriented(SteeringFollowingWorld& world,
                                                     PathSteeringAxes axes) noexcept {
    if (busy_)
        fault_ = true;
    else {
        orientedWorld_ = &world;
        axes_ = axes;
    }
    return *this;
}
PathFollowingBuild PathFollowingBuilder::build(const MovementSequence& guide,
                                               MovementWorld& world,
                                               SourceRevision revision,
                                               std::size_t maximumBytes,
                                               WorkBudget& work,
                                               std::pmr::memory_resource& upstream) const {
    PathFollowingBuild result{MovementStatus::invalidSettings, {}, {}};
    if (busy_) {
        fault_ = true;
        result.status = MovementStatus::invalidInput;
        return result;
    }
    busy_ = true;
    fault_ = false;
    Leave leave{busy_};
    const auto before = work.used();
    const auto input = guide.revision(), source = world.revision();
    std::optional<SourceRevision> frame;
    std::shared_ptr<detail::QuotaResource> memory;
    std::shared_ptr<Following> policy;
    const auto health = [&] {
        require(!fault_, MovementStatus::invalidInput);
        require(!work.exhausted(), MovementStatus::workLimit);
        if (memory) {
            require(!memory->exhausted(), MovementStatus::memoryLimit);
            require(!memory->allocationFailed(), MovementStatus::allocationFailure);
        }
        require(guide.revision() == input && guide.sourceRevision() == source
                    && world.revision() == source,
                MovementStatus::stale);
        if (frame)
            require(orientedWorld_->steeringFrame() == *frame, MovementStatus::stale);
    };
    const auto charge = [&] {
        require(work.consume(1), MovementStatus::workLimit);
        health();
    };
    try {
        charge();
        require(settings_ && permissions_ && checks_ && steeringSettings_ && steering_
                    && steering_.use_count() > 0,
                MovementStatus::invalidSettings);
        const auto& s = *settings_;
        const auto& p = *permissions_;
        const bool adaptive = !s.strategy.empty();
        const auto validSelection =
            orientedWorld_ ? orientedWorld_ == &world && steeringSettings_->facing
                                 && navigation_detail::validOrientedFollowing(s, weights_, axes_)
                           : validPathFollowingSettings(s);
        require(validSelection && validSteeringSettings(*steeringSettings_)
                    && nonnegative(checks_->positionTolerance)
                    && nonnegative(checks_->velocityTolerance),
                MovementStatus::invalidSettings);
        require(p.input == input, MovementStatus::stale);
        require(
            p.models.size() <= s.maximumModels && p.fixedJunctions.size() <= s.maximumFixedJunctions
                && (adaptive ? !weights_.empty() : s.maximumCandidates > 0)
                && weights_.size() <= s.maximumCandidates && s.strategy.size() <= s.maximumKeyBytes,
            MovementStatus::phaseLimit);
        if (orientedWorld_) {
            frame = orientedWorld_->steeringFrame();
            require(frame->identity && frame->revision, MovementStatus::unsupported);
            require(!s.avoidance || s.avoidance->frame == *frame, MovementStatus::invalidSettings);
            const auto status = navigation_detail::validateFollowingAxes(
                axes_, *steering_, s.maximumKeyBytes, work);
            require(status == MovementStatus::ready, status);
        }
        if (adaptive) {
            require(work.consume(s.strategy.size()), MovementStatus::workLimit);
            if (!steering_->contains(s.strategy, SteeringAxis::linear))
                throw Failure{MovementStatus::unsupported};
            const auto status = validatePathFollowingWeights(weights_, work);
            require(status == MovementStatus::ready, status);
        }
        memory = std::allocate_shared<detail::QuotaResource>(
            std::pmr::polymorphic_allocator<detail::QuotaResource>(&upstream),
            maximumBytes,
            upstream);
        policy = std::allocate_shared<Following>(detail::SharedResourceAllocator<Following>(memory),
                                                 steering_,
                                                 s,
                                                 p,
                                                 *steeringSettings_,
                                                 *checks_,
                                                 world,
                                                 revision,
                                                 *memory);
        if (orientedWorld_) {
            using navigation_detail::OrientedFollowing;
            policy->oriented_ = std::allocate_shared<OrientedFollowing>(
                detail::SharedResourceAllocator<OrientedFollowing>(memory),
                *orientedWorld_,
                *frame,
                axes_,
                *memory);
        }
        // P guide phases, M authorized models, F fences, K candidate weights:
        // O(P + M log(M+1) + F + K + key length) setup work; O(M+F+K+key)
        // new retained data, no copied guide/world and O(1) extra local states.
        // Shared models/registry/programs, refcount and allocator costs excluded.
        policy->models_.reserve(p.models.size());
        policy->fixed_.reserve(p.fixedJunctions.size());
        policy->weights_.reserve(weights_.size());
        for (const auto& model : p.models) {
            charge();
            require(model && model.use_count() > 0, MovementStatus::invalidInput);
            policy->models_.push_back({model, model->revision()});
        }
        std::sort(
            policy->models_.begin(), policy->models_.end(), [&](const Model& a, const Model& b) {
                charge();
                return std::less<const MovementModel*>{}(a.value.get(), b.value.get());
            });
        for (std::size_t i = 1; i < policy->models_.size(); ++i) {
            charge();
            require(policy->models_[i - 1].value.get() != policy->models_[i].value.get(),
                    MovementStatus::invalidInput);
        }
        std::size_t previous{};
        for (const auto fence : p.fixedJunctions) {
            charge();
            require(fence > previous && fence < guide.phases().size(),
                    MovementStatus::invalidInput);
            policy->fixed_.push_back(fence);
            previous = fence;
        }
        for (const auto weight : weights_) {
            charge();
            policy->weights_.push_back(weight);
        }
        auto state = guide.request().initial;
        double elapsed{};
        require(state.position.finite() && state.velocity.finite(), MovementStatus::invalidInput);
        for (const auto& phase : guide.phases()) {
            charge();
            const auto& r = phase.candidate.request();
            require(phase.model && phase.model.use_count() > 0, MovementStatus::invalidInput);
            require(phase.model->revision() == phase.candidate.modelRevision()
                        && phase.candidate.sourceRevision() == source,
                    MovementStatus::stale);
            require(r.initial == state && r.terminal.position.finite()
                        && r.terminal.velocity.finite()
                        && r.body.value == guide.request().body.value && std::isfinite(r.duration)
                        && r.duration > 0 && phase.begin == elapsed && std::isfinite(phase.end)
                        && phase.end > elapsed && phase.end == elapsed + r.duration,
                    MovementStatus::invalidInput);
            state = r.terminal;
            elapsed = phase.end;
        }
        require(state == guide.request().terminal && elapsed == guide.duration(),
                MovementStatus::invalidInput);
        for (const auto& model : policy->models_) {
            charge();
            require(model.value->revision() == model.revision, MovementStatus::stale);
        }
        health();
        result.status = MovementStatus::ready;
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = MovementStatus::allocationFailure;
    } catch (...) {
        result.status = MovementStatus::callbackFailure;
    }
    if (result.status != MovementStatus::ready)
        policy.reset();
    try {
        health();
    } catch (Failure failure) {
        result.status = failure.status;
        policy.reset();
    }
    if (memory)
        result.statistics = {work.used() - before,
                             memory->resident(),
                             memory->peak(),
                             sizeof(detail::QuotaResource)};
    else
        result.statistics.work = work.used() - before;
    result.policy = std::move(policy);
    return result;
}
}
