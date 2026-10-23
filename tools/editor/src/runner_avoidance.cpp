#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/avoidance/prepared_avoidance_intents.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <memory>
#include <utility>

#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/runner/intent_step.h>

#include "rgn_editor/actors/runtime/actor_state.h"
#include "rgn_editor/reporting/run_report.h"
#include "rgn_editor/scene/document.h"
namespace rgn_editor {
using namespace rgn;
namespace {
bool releasesAtRest(const ActorState& actor) {
    return actor.parked && actor.velocity == Vec3{} && actor.acceleration != Vec3{}
           && actor.movement.valid && actor.movement.desiredVelocity == Vec3{}
           && actor.movement.desiredAcceleration == Vec3{};
}
bool needsPhysicalController(const ActorState& actor) {
    return actor.runnable && (!actor.parked || releasesAtRest(actor));
}
} // namespace
bool Runner::observeAvoidanceActors(const Document& document) {
    auto* physical = queryPhysicalAvoidance(avoidanceRuntime_->solver());
    if (!physical)
        return false;
    for (auto& actor : actors_)
        if (needsPhysicalController(actor) && !actor.model && !actor.actions
            && !actor.reservation) {
            auto settings = document.avoidanceMotion;
            settings.offset(actor.avoidanceOffset);
            if (const auto* source = actor.controller.motionPlan()) {
                // O(D) support lookup for D singleton wrappers (a leaf is O(1)),
                // replacing an O(1) plan alias. The observation retains its oracle
                // without pinning P+C route/curve bytes after controller replacement.
                // Observation/profile capture and retirement costs remain separate.
                settings.support(motion_detail::MotionPlanSupportAccess::retain(*source),
                                 source->clearanceRadius());
            }
            if (!physical->observeMotion(actor.avoidanceId,
                                         actor.controller.agent(),
                                         actor.observedMovement(),
                                         settings))
                return false;
        }
    return true;
}
bool Runner::collectAvoidanceIntents(const Document& document) {
    bool supported = true;
    avoidanceIntents_.clear();
    for (const auto& actor : actors_) {
        if (!actor.avoidanceId)
            continue;
        const bool moving = needsPhysicalController(actor);
        const auto* plan = moving ? actor.controller.motionPlan() : nullptr;
        if (moving
            && (actor.model || actor.actions || actor.reservation || !plan
                || plan->segmentCount() != 1 || plan->departure(0)))
            supported = false;
        if (!moving && (actor.velocity != Vec3{} || actor.acceleration != Vec3{}))
            supported = false;
    }
    if (supported
        && avoidanceRuntime_->solver().agentCount()
               <= document.avoidanceIntents.settings.maximumAgents) {
        avoidanceIntents_.reserve(avoidanceRuntime_->solver().agentCount());
        for (const auto& actor : actors_)
            if (actor.avoidanceId)
                avoidanceIntents_.push_back(
                    {actor.avoidanceId,
                     needsPhysicalController(actor) ? &actor.controller : nullptr,
                     actor.completedLegs});
    }
    return supported;
}
bool Runner::stepAvoidance(const Document& document) {
    auto* physical = queryPhysicalAvoidance(avoidanceRuntime_->solver());
    if (!physical) {
        message = "Capacite d'evitement physique indisponible";
        return false;
    }
    const auto reject = [&] {
        const auto failure = physical->lastStep();
        auto found = std::find_if(actors_.begin(), actors_.end(), [&](const auto& actor) {
            return actor.avoidanceId == failure.agent;
        });
        message = "Pas physique reciproque refuse";
        if (found != actors_.end()) {
            const auto index = static_cast<std::size_t>(found - actors_.begin());
            found->runnable = false;
            found->status = message;
            report_.agents[index].navigation = RunVerdict::failed;
            fail(index, RunFailureKind::physicalAvoidanceRefused, message, found->position);
        }
        return false;
    };
    if (intentStep_) {
        if (!intentStep_->ready())
            return true;
        auto* capability = queryPhysicalAvoidanceStep(avoidanceRuntime_->solver());
        if (!capability)
            return false;
        const auto admission = intentStep_->finish(*capability, avoidanceIntents_);
        intentStep_.reset();
        return acceptIntentStep(admission);
    }
    if (!observeAvoidanceActors(document))
        return reject();
    AvoidanceIntentResult admission;
    if (document.avoidanceIntents.mode == AvoidanceIntentMode::certifiedRecovery) {
        auto* intents = queryPhysicalAvoidanceStep(avoidanceRuntime_->solver());
        bool supported = intents && collectAvoidanceIntents(document);
        if (supported) {
            if (avoidanceRuntime_->solver().agentCount()
                > document.avoidanceIntents.settings.maximumAgents) {
                admission.status = AvoidanceIntentStatus::budgetExhausted;
                admission.forecastStatus = PathStatus::budgetExceeded;
            } else {
                auto settings = document.avoidanceIntents.settings;
                if (!settings.execution.memoryBudget)
                    settings.execution.memoryBudget = routingBudget_;
                settings.execution.addRuntimeCancellationFlag(intentCancellation_);
                auto started = intents->beginIntentStep(
                    avoidanceIntents_,
                    settings,
                    asynchronousIntents_ ? AvoidanceIntentExecutionThread::worker
                                         : AvoidanceIntentExecutionThread::owner);
                admission = started.result;
                if (started.work) {
                    intentStep_ = std::make_unique<RunnerIntentStep>(
                        std::move(started.work), std::move(settings), intentCancellation_);
                    intentStep_->start(asynchronousIntents_);
                    if (asynchronousIntents_)
                        return true;
                    admission = intentStep_->finish(*intents, avoidanceIntents_);
                    intentStep_.reset();
                }
            }
            return acceptIntentStep(admission);
        }
        // A host-driven/action participant supplies no complete continuous controller
        // forecast. This consumer explicitly chooses reactive composition and records
        // unsupported capability; it never supplies a fictitious stationary forecast.
        admission.status = AvoidanceIntentStatus::unsupportedCapability;
    }
    const bool applied = avoidanceRuntime_->step(
        navigation_.volume && !navigation_.ground ? navigation_.volume.get() : nullptr);
    admission.reactive = physical->lastStep();
    admission.admission = applied ? AvoidanceAdmission::reactive : AvoidanceAdmission::none;
    report_.avoidanceIntents.observe(admission);
    if (!applied)
        return reject();
    return true;
}
bool Runner::acceptIntentStep(const AvoidanceIntentResult& admission) {
    report_.avoidanceIntents.observe(admission);
    if (!admission.applied()) {
        message = "Admission des intentions physiques refusee";
        const auto affected = admission.agent ? admission.agent : admission.reactive.agent;
        for (std::size_t i = 0; i < actors_.size(); ++i)
            if (!affected || actors_[i].avoidanceId == affected) {
                actors_[i].runnable = false;
                actors_[i].status = message;
                fail(i, RunFailureKind::physicalIntentRefused, message, actors_[i].position);
            }
        return false;
    }
    return true;
}
void Runner::cancelIntentStep() noexcept {
    if (!intentStep_)
        return;
    intentCancellation_->store(true, std::memory_order_relaxed);
    intentStep_.reset();
    halted_ = true;
}
} // namespace rgn_editor
