// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/path_following.h>
#include "../motion/steering/detail/adaptive_following.h"
#include "detail/oriented_following.h"
#include "detail/phase_avoidance.h"
#include "detail/phase_world.h"
#include "phase_semantics.h"
#include "steering_status.h"
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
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
using navigation_detail::avoidanceFailure;
using navigation_detail::PhaseAvoidance;

class GuideObservation final : public SteeringObservationSource {
public:
    GuideObservation(PathSteeringRecipeQuery query,
                     PathSteeringProgramSource* source,
                     std::pmr::memory_resource& memory) noexcept
        : query_(query), source_(source), memory_(memory) {}

    SteeringRecipeBinding
    acquire(std::size_t branch, const SteeringRecipe& recipe, WorkBudget& work) override {
        if (!source_)
            return recipe.bind(SteeringComposition{.target = {query_.guidePoint}}, work);
        auto query = query_;
        query.branch = branch;
        WorkContext context{work, memory_};
        auto snapshot = source_->acquire(query, recipe, context);
        const auto& observed = query.observed;
        if (snapshot.binding.status == SteeringStatus::ready
            && (snapshot.body.value != observed.body.value || snapshot.source != observed.source
                || snapshot.version != observed.version || snapshot.epoch != query.epoch))
            return {SteeringStatus::staleTarget, {}, 0};
        return std::move(snapshot.binding);
    }

private:
    PathSteeringRecipeQuery query_;
    PathSteeringProgramSource* source_;
    std::pmr::memory_resource& memory_;
};

class Following final : public PathFollowingPolicy {
public:
    Following(std::shared_ptr<const SteeringRegistry> registry,
              const PathFollowingSettings& s,
              std::optional<SteeringProgram> program,
              std::shared_ptr<PathSteeringProgramSource> programSource,
              std::optional<SourceRevision> programFrame,
              PathFollowingPermissions p,
              SteeringSettings steering,
              MovementChecks checks,
              MovementWorld& world,
              SourceRevision revision,
              std::pmr::memory_resource& memory)
        : registry_(std::move(registry)), key_(s.strategy, &memory), program_(std::move(program)),
          programSource_(std::move(programSource)), programFrame_(programFrame),
          steering_(steering), distance_(s.lookAheadDistance), cost_(s.maximumPhaseCost),
          scan_(s.maximumLookAheadPhases), scratch_(s.maximumScratchBytes),
          recovery_(s.maximumRecoveryPhases), checks_(checks), world_(world), revision_(revision),
          input_(p.input), source_(world.revision()), permission_(p.revision),
          avoidance_(s.avoidance), adaptive_(s.adaptive), models_(&memory), fixed_(&memory),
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
    std::optional<GuideRecoveryLimits> guideRecovery() const noexcept override {
        if (!recovery_ || avoidance_ || oriented_)
            return {};
        return GuideRecoveryLimits{recovery_, cost_};
    }
    MovementStatus permitRecovery(const MovementSequence& guide,
                                  std::size_t phase,
                                  WorkBudget& work) const noexcept override {
        return permitPhase(guide, phase, work, true);
    }
    MovementStatus permitRetarget(const MovementSequence& guide,
                                  std::size_t phase,
                                  WorkBudget& work) const noexcept override {
        return permitPhase(guide, phase, work, false);
    }

private:
    MovementStatus permitPhase(const MovementSequence& guide,
                               std::size_t phase,
                               WorkBudget& work,
                               bool crossing) const noexcept {
        if (!guideRecovery() || (crossing && !phase) || phase >= guide.phases().size())
            return MovementStatus::unsupported;
        if (guide.revision() != input_ || world_.revision() != source_)
            return MovementStatus::stale;
        try {
            const auto charge = [&] { require(work.consume(1), MovementStatus::workLimit); };
            if (crossing
                && std::binary_search(fixed_.begin(), fixed_.end(), phase, [&](auto a, auto b) {
                       charge();
                       return a < b;
                   }))
                return MovementStatus::refused;
            const auto* model = guide.phases()[phase].model.get();
            const auto match =
                std::lower_bound(models_.begin(), models_.end(), model, [&](auto& item, auto* key) {
                    charge();
                    return std::less<const MovementModel*>{}(item.value.get(), key);
                });
            if (match == models_.end() || match->value.get() != model)
                return MovementStatus::refused;
            return model->revision() == match->revision ? MovementStatus::ready
                                                        : MovementStatus::stale;
        } catch (Failure failure) {
            return failure.status;
        }
    }

public:
    MovementBodyCheck validatePrepared(const MovementPhaseContext& c,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       WorkContext& work) const override {
        const auto stale = [&] {
            return MovementBodyCheck{MovementStatus::stale,
                                     MovementRefusal::none,
                                     MovementCoverage::wholeMovement,
                                     candidate.sourceRevision()};
        };
        const auto currentFrame = [&] {
            return !programFrame_ || programSource_->frame() == *programFrame_;
        };
        if (!currentFrame())
            return stale();
        if (!avoidance_)
            return MovementPhasePolicy::validatePrepared(c, candidate, trajectory, work);
        if (!c.avoidance)
            return {MovementStatus::missingData,
                    MovementRefusal::none,
                    MovementCoverage::wholeMovement,
                    candidate.sourceRevision()};
        const auto body =
            PhaseAvoidance{*avoidance_, *c.avoidance, c.observation, bool(oriented_)}.verify(
                candidate, trajectory, work);
        return currentFrame() ? body : stale();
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
        QuotaResource memory(scratch_, context.memory);
        const auto health = [&](bool checkProgramFrame = false) {
            require(!fault_, MovementStatus::invalidInput);
            require(!context.work.exhausted(), MovementStatus::workLimit);
            require(!memory.exhausted(), MovementStatus::memoryLimit);
            require(!memory.allocationFailed(), MovementStatus::allocationFailure);
            require(world_.revision() == source_ && c.guide.revision() == input_
                        && c.guide.sourceRevision() == source_,
                    MovementStatus::stale);
            if (checkProgramFrame && programFrame_)
                require(programSource_->frame() == *programFrame_, MovementStatus::stale);
            require(!fault_, MovementStatus::invalidInput);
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
            health(true);
            charge();
            epochs();
            const auto phases = c.guide.phases();
            require(c.phase < phases.size()
                        && c.observation.body.value == c.guide.request().body.value,
                    MovementStatus::invalidInput);
            require(c.observation.source == source_, MovementStatus::stale);
            require(c.observation.state.position.finite() && c.observation.state.velocity.finite(),
                    MovementStatus::invalidInput);
            require(!programFrame_ || std::isfinite(c.observation.time),
                    MovementStatus::invalidInput);
            const auto& current = phases[c.phase];
            auto endpoint = current.candidate.request().terminal;
            if (avoidance_) {
                require(c.avoidance != nullptr, MovementStatus::missingData);
                const auto check =
                    PhaseAvoidance{*avoidance_, *c.avoidance, c.observation, bool(oriented_)}
                        .preflight(current.candidate.request().duration, context.work);
                if (check.status != MovementStatus::ready)
                    throw Failure{check.status, check.refusal};
                health();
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
            if (!avoidance_)
                require(!c.avoidance, MovementStatus::unsupported);
            const bool adaptive = !key_.empty() || program_.has_value();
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
                require(!oriented_ || programFacing_ || steering_.maximumTerms >= 2,
                        MovementStatus::phaseLimit);
                Vec3 point = endpoint.position;
                double remaining = distance_;
                double preferredSpeed = steering_.maximumSpeed;
                const auto adaptiveDistance = [&](double speed) {
                    return steering_detail::adaptiveGuideDistance(
                        speed,
                        adaptive_->minimumLookAheadDistance,
                        distance_,
                        adaptive_->lookAheadTime);
                };
                if (adaptive_) {
                    charge();
                    const auto speed = c.observation.state.velocity.length();
                    require(std::isfinite(speed), MovementStatus::numericRange);
                    remaining = adaptiveDistance(speed);
                }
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
                    if (adaptive_ && n == 0) {
                        const auto incoming = point - current.candidate.request().initial.position;
                        const auto cap = steering_detail::cornerPreferredSpeed(
                            incoming,
                            offset,
                            preferredSpeed,
                            adaptive_->maximumLateralAcceleration);
                        require(cap.has_value(), MovementStatus::numericRange);
                        if (*cap < preferredSpeed) {
                            preferredSpeed = *cap;
                            remaining = std::min(remaining, adaptiveDistance(preferredSpeed));
                        }
                    }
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
                    // Evidence is in the pre-guide documentation at c19ed2c01 (T16d.2).
                    std::pmr::pool_options options;
                    options.max_blocks_per_chunk = 1;
                    std::pmr::unsynchronized_pool_resource pool(options, &memory);
                    const auto duration = current.candidate.request().duration;
                    std::optional<SteeringPhaseTarget> facing;
                    const auto preferred = [&] {
                        auto limits = steering_;
                        limits.maximumSpeed = preferredSpeed;
                        if (!program_) {
                            const std::array<SteeringTerm, 1> terms{{{key_, point, 1}}};
                            return registry_->evaluate(
                                terms, c.observation.state, duration, limits, context.work, pool);
                        }
                        // N guard nodes: O(N) charged selection and one O(1)
                        // local binding. No branch table copy. Host, registry
                        // and physics work and allocations are separate.
                        const auto epoch =
                            programFrame_
                                ? std::optional{SteeringEpoch{*programFrame_, c.observation.time}}
                                : std::nullopt;
                        GuideObservation source({c.observation,
                                                 epoch.value_or(SteeringEpoch{}),
                                                 point,
                                                 duration,
                                                 c.phase,
                                                 0},
                                                programSource_.get(),
                                                pool);
                        const auto bound = program_->bind(
                            SteeringProgramQuery{program_->statistics().choices, source},
                            c.observation.state,
                            context.work);
                        out.statistics.selectedBranch = bound.branch;
                        health(true);
                        require(bound.status == SteeringStatus::ready,
                                movementStatus(bound.status));
                        require(bound.composition.has_value(), MovementStatus::invalidInput);
                        if (oriented_ && !programFacing_)
                            --limits.maximumTerms;
                        const auto composition = bound.composition->view();
                        auto preference = registry_->compose(composition,
                                                             c.observation.state,
                                                             duration,
                                                             limits,
                                                             context.work,
                                                             pool,
                                                             epoch);
                        if (preference.terminalSpeedLimit && composition.terminalSpeedLimit)
                            preference.terminalSpeedLimit =
                                std::min(*composition.terminalSpeedLimit, steering_.maximumSpeed);
                        if (programFacing_ && preference.status == SteeringStatus::ready) {
                            // Copy one pose observation into the existing physical
                            // proof. No second acquisition or retained recipe view.
                            facing = oriented_->proof(c.observation, steering_);
                            if (preference.angularVelocity) {
                                require(composition.facing && composition.facing->observed,
                                        MovementStatus::invalidInput);
                                facing->facing = *composition.facing->observed;
                                facing->angularVelocity = preference.angularVelocity;
                            }
                        }
                        return preference;
                    }();
                    health();
                    const auto status = movementStatus(preferred.status);
                    if (status != MovementStatus::ready)
                        throw Failure{status};
                    require(!preferred.passiveTranslation, MovementStatus::unsupported);
                    require((preferred.velocity || preferred.angularVelocity)
                                && (!preferred.angularVelocity || programFacing_),
                            MovementStatus::invalidInput);
                    out.preference = preferred.velocity;
                    const auto desiredVelocity = preferred.velocity.value_or(endpoint.velocity);
                    WorkContext trialWork{context.work, pool};
                    if (oriented_ && !programFacing_) {
                        auto angular =
                            oriented_->prefer(c.observation,
                                              current.candidate.request().duration,
                                              *registry_,
                                              steering_,
                                              trialWork,
                                              adaptive_ ? std::optional{point} : std::nullopt);
                        health();
                        require(angular.status == MovementStatus::ready, angular.status);
                        require(angular.target && angular.target->angularVelocity,
                                MovementStatus::invalidInput);
                        facing = std::move(angular.target);
                    }
                    // Build K bounded constraints once. The explicit W weight
                    // trials share those O(K) buffers. Each projection costs
                    // O(K^3) in space or O(K^2) on a disk in the worst case.
                    // Physical trial costs are separate.
                    std::optional<avoidance_detail::OrcaConstraints> constraints;
                    std::optional<avoidance_detail::VelocityReach> reach;
                    std::pmr::vector<avoidance_detail::VelocityPlane> planes(&pool);
                    if (avoidance_) {
                        const PhaseAvoidance phaseAvoidance{
                            *avoidance_, *c.avoidance, c.observation, bool(oriented_)};
                        reach = phaseAvoidance.reach(steering_.maximumAcceleration,
                                                     current.candidate.request().duration,
                                                     checks_.velocityTolerance);
                        constraints = phaseAvoidance.constrain(
                            desiredVelocity,
                            preferred.terminalSpeedLimit.value_or(steering_.maximumSpeed),
                            planes,
                            trialWork);
                        if (constraints->status != avoidance_detail::OrcaPopulationStatus::ready) {
                            const auto failure = avoidanceFailure(constraints->status);
                            throw Failure{failure.status, failure.refusal};
                        }
                        health();
                    }
                    Failure rejected{MovementStatus::refused, MovementRefusal::capability};
                    bool found = false;
                    const auto withinTerminalSpeed = [&](Vec3 velocity) {
                        if (!preferred.terminalSpeedLimit)
                            return true;
                        charge();
                        const auto within = avoidance_detail::certifyVelocitySpeed(
                            velocity, *preferred.terminalSpeedLimit);
                        require(within.has_value(), MovementStatus::numericRange);
                        return *within;
                    };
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
                        const auto wish = desiredVelocity;
                        auto candidate = endpoint;
                        candidate.velocity = {std::lerp(guide.x, wish.x, weight),
                                              std::lerp(guide.y, wish.y, weight),
                                              std::lerp(guide.z, wish.z, weight)};
                        require(candidate.velocity.finite(), MovementStatus::numericRange);
                        if (constraints) {
                            const auto projected =
                                avoidance_detail::projectOrca(*constraints,
                                                              planes,
                                                              candidate.velocity,
                                                              context.work,
                                                              c.avoidance->velocityPlane,
                                                              reach);
                            if (!projected.velocity) {
                                const auto failure = avoidanceFailure(projected.status);
                                throw Failure{failure.status, failure.refusal};
                            }
                            candidate.velocity = *projected.velocity;
                        }
                        if (!withinTerminalSpeed(candidate.velocity)) {
                            rejected = {MovementStatus::refused, MovementRefusal::velocity};
                            continue;
                        }
                        const auto feasible = [&](MovementWorld& currentWorld) {
                            const auto& next = phases[c.phase + 1];
                            return trial(current, c.observation.state, candidate, currentWorld)
                                   && trial(
                                       next, candidate, next.candidate.request().terminal, world_);
                        };
                        if (facing)
                            facing->velocity = candidate.velocity;
                        if (facing && facing->angularVelocity) {
                            charge();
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
                                    > checks_.velocityTolerance
                                || !withinTerminalSpeed(resolved.state->velocity)) {
                                rejected = {MovementStatus::refused, MovementRefusal::velocity};
                                continue;
                            }
                            if (reach) {
                                charge();
                                const auto reached = avoidance_detail::certifyVelocityReach(
                                    *reach, resolved.state->velocity);
                                require(reached.has_value(), MovementStatus::numericRange);
                                if (!*reached) {
                                    rejected = {MovementStatus::refused,
                                                MovementRefusal::acceleration};
                                    continue;
                                }
                            }
                            candidate = *resolved.state;
                        }
                        bool selected;
                        if (facing) {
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
            health(true);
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
    std::optional<SteeringProgram> program_;
    std::shared_ptr<PathSteeringProgramSource> programSource_;
    std::optional<SourceRevision> programFrame_;
    SteeringSettings steering_;
    double distance_, cost_;
    std::size_t scan_, scratch_, recovery_;
    MovementChecks checks_;
    MovementWorld& world_;
    SourceRevision revision_, input_, source_, permission_;
    std::optional<PathAvoidanceSettings> avoidance_;
    std::optional<AdaptiveFollowingSettings> adaptive_;
    std::shared_ptr<const navigation_detail::OrientedFollowing> oriented_;
    bool programFacing_{};
    std::pmr::vector<Model> models_;
    std::pmr::vector<std::size_t> fixed_;
    std::pmr::vector<double> weights_;
    mutable bool busy_{}, fault_{};
};
}
bool validPathFollowingSettings(const PathFollowingSettings& s) noexcept {
    return validPathFollowingSettings(s, false);
}
bool validPathFollowingSettings(const PathFollowingSettings& s, bool usesProgram) noexcept {
    return s.strategy.empty() == usesProgram && nonnegative(s.lookAheadDistance)
           && nonnegative(s.maximumPhaseCost)
           && (!s.adaptive
               || (s.maximumLookAheadPhases && s.adaptive->minimumLookAheadDistance > 0
                   && s.adaptive->minimumLookAheadDistance <= s.lookAheadDistance
                   && std::isfinite(s.adaptive->lookAheadTime) && s.adaptive->lookAheadTime > 0
                   && std::isfinite(s.adaptive->maximumLateralAcceleration)
                   && s.adaptive->maximumLateralAcceleration > 0))
           && (!s.avoidance
               || (!s.maximumRecoveryPhases
                   && navigation_detail::validPhaseAvoidance(*s.avoidance)));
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
PathFollowingBuilder& PathFollowingBuilder::program(const SteeringProgram& v) noexcept {
    if (busy_)
        fault_ = true;
    else
        program_ = v;
    return *this;
}
PathFollowingBuilder&
PathFollowingBuilder::programSource(std::shared_ptr<PathSteeringProgramSource> source) noexcept {
    if (busy_)
        fault_ = true;
    else
        programSource_ = std::move(source);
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
    auto* poseWorld = orientedWorld_;
    std::optional<SourceRevision> frame, programFrame;
    bool programFacing = false;
    std::shared_ptr<QuotaResource> memory;
    std::shared_ptr<Following> policy;
    const auto health = [&](bool checkProgramFrame = false) {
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
            require(poseWorld->steeringFrame() == *frame, MovementStatus::stale);
        if (checkProgramFrame && programFrame)
            require(programSource_->frame() == *programFrame, MovementStatus::stale);
        require(!fault_, MovementStatus::invalidInput);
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
        const bool usesProgram = program_.has_value();
        require(!programSource_ || (usesProgram && programSource_.use_count() > 0),
                MovementStatus::invalidSettings);
        const bool adaptive = !s.strategy.empty() || usesProgram;
        const auto validSelection =
            orientedWorld_
                ? orientedWorld_ == &world && steeringSettings_->facing
                      && navigation_detail::validOrientedFollowing(s, weights_, axes_, usesProgram)
                : validPathFollowingSettings(s, usesProgram);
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
            require(!axes_.frame || axes_.frame == frame, MovementStatus::stale);
            require(!s.avoidance || s.avoidance->frame == *frame, MovementStatus::invalidSettings);
            const auto status = navigation_detail::validateFollowingAxes(
                axes_, *steering_, s.maximumKeyBytes, work);
            require(status == MovementStatus::ready, status);
        }
        if (programSource_) {
            programFrame = programSource_->frame();
            require(programFrame->identity && programFrame->revision, MovementStatus::unsupported);
            require(!frame || *frame == *programFrame, MovementStatus::stale);
            require(!s.avoidance || s.avoidance->frame == *programFrame,
                    MovementStatus::invalidSettings);
        }
        if (adaptive) {
            if (usesProgram) {
                const auto count = program_->statistics().choices;
                require(count != 0, MovementStatus::invalidSettings);
                // C recipes and B key bytes: O(C+B) grant, O(1) local
                // storage, excluding ordered registry lookup comparisons.
                // Lookups use the execution registry; the policy
                // shares the program without copying its keys or branches.
                for (std::size_t i = 0; i < count; ++i) {
                    charge();
                    const auto recipe = program_->choice(i);
                    require(recipe.has_value(), MovementStatus::invalidInput);
                    const auto axes = recipe->axes();
                    require(programSource_
                                || (axes.linear && !axes.radial && !axes.tangential && !axes.normal
                                    && !axes.drive && !axes.normalVelocity && !axes.facing),
                            MovementStatus::unsupported);
                    programFacing = programFacing || axes.facing.has_value();
                    const std::array keys{std::pair{axes.linear, SteeringAxis::linear},
                                          std::pair{axes.radial, SteeringAxis::radial},
                                          std::pair{axes.tangential, SteeringAxis::tangential},
                                          std::pair{axes.normal, SteeringAxis::normal},
                                          std::pair{axes.drive, SteeringAxis::drive},
                                          std::pair{axes.facing, SteeringAxis::angular}};
                    for (const auto& [key, axis] : keys) {
                        if (!key)
                            continue;
                        require(key->size() <= s.maximumKeyBytes, MovementStatus::phaseLimit);
                        require(work.consume(key->size()), MovementStatus::workLimit);
                        require(steering_->contains(*key, axis), MovementStatus::unsupported);
                    }
                }
            } else {
                require(work.consume(s.strategy.size()), MovementStatus::workLimit);
                require(steering_->contains(s.strategy, SteeringAxis::linear),
                        MovementStatus::unsupported);
            }
            const auto status = validatePathFollowingWeights(weights_, work);
            require(status == MovementStatus::ready, status);
        }
        if (programFacing) {
            require(!orientedWorld_ && !s.maximumRecoveryPhases && steeringSettings_->facing,
                    MovementStatus::invalidSettings);
            poseWorld = dynamic_cast<SteeringFollowingWorld*>(&world);
            require(poseWorld != nullptr, MovementStatus::unsupported);
            frame = poseWorld->steeringFrame();
            require(frame->identity && frame->revision, MovementStatus::unsupported);
            require(programFrame == frame, MovementStatus::stale);
        }
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream), maximumBytes, upstream);
        policy = std::allocate_shared<Following>(SharedResourceAllocator<Following>(memory),
                                                 steering_,
                                                 s,
                                                 program_,
                                                 programSource_,
                                                 programFrame,
                                                 p,
                                                 *steeringSettings_,
                                                 *checks_,
                                                 world,
                                                 revision,
                                                 *memory);
        if (poseWorld) {
            using navigation_detail::OrientedFollowing;
            policy->oriented_ = std::allocate_shared<OrientedFollowing>(
                SharedResourceAllocator<OrientedFollowing>(memory),
                *poseWorld,
                *frame,
                axes_,
                *memory);
            policy->programFacing_ = programFacing;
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
        health(true);
    } catch (Failure failure) {
        result.status = failure.status;
        policy.reset();
    }
    if (memory)
        result.statistics = {
            work.used() - before, memory->resident(), memory->peak(), sizeof(QuotaResource)};
    else
        result.statistics.work = work.used() - before;
    result.policy = std::move(policy);
    return result;
}
}
