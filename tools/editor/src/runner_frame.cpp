#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/avoidance/physical_avoidance.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <memory>
#include <memory_resource>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/runtime/motion_publication.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/timing.h>

namespace rgn_editor {
using namespace rgn;

// An execution owner may already have authorized its private step. A later
// refusal requires reset without fabricating physical braking or actor poses.
bool Runner::certifyActorFrame(const Document& document,
                               const IPhysicalAvoidance& physicalAvoidance,
                               std::chrono::steady_clock::time_point started) {
    // Validate the entire candidate frame before publishing any actor position.
    // A rejected step halts the session: ORCA state must be reset before resuming.
    for (auto& actor : actors_) {
        if (!actor.runnable)
            continue;
        const auto support =
            certifyActorSupport(actor, avoidanceRuntime_->solver(), physicalAvoidance, timeStep);
        if (support.status == ActorSupportStatus::missingVelocity)
            return false;
        if (support.status == ActorSupportStatus::outsideSupport) {
            actor.status = "Arret : sortie du support";
            ++blockedSteps;
            halted_ = true;
            message = "Pas refuse hors support : reset necessaire";
            const auto index = static_cast<std::size_t>(&actor - actors_.data());
            report_.agents[index].navigation = RunVerdict::failed;
            fail(index, RunFailureKind::supportExit, actor.status, support.next);
            report_.stopped = true;
            stepMs = elapsedMilliseconds(started);
            return false;
        }
    }
    return validateDrivenBodies(document, physicalAvoidance);
}
struct Runner::ActorMotionWork {
    foundation_detail::OwnedBudgetMemoryResource memory;
    std::pmr::vector<ActorMotionPublication> staged;
    std::size_t committedFrames{};
    explicit ActorMotionWork(std::shared_ptr<RetainedMemoryBudget> budget)
        : memory(std::move(budget)),
          staged(memory.get() ? static_cast<std::pmr::memory_resource*>(memory.get())
                              : std::pmr::get_default_resource()) {}
};
ActorPublicationWorkspaceInfo Runner::publicationStorage() const noexcept {
    if (!actorMotionWork_)
        return {};
    const auto& budget = actorMotionWork_->memory.budget();
    return {actorMotionWork_->staged.capacity() * sizeof(ActorMotionPublication),
            budget ? budget->used() : 0,
            budget ? budget->maximum() : 0,
            actorMotionWork_->committedFrames,
            true,
            budget != nullptr};
}
bool Runner::commitActorFrame(const Document& document,
                              const IPhysicalAvoidance& physicalAvoidance) {
    // M actor slots: retain/admit O(M) staging once per Runner build, reuse it
    // across frames. Growth and shared-owner allocation/reclamation keep their
    // allocator costs; the public workspace ledger spans this build without a
    // per-frame reset. It is independent of the routing/intent ledgers.
    // Existing trace buffers retain their separate, user-bounded host accounting.
    try {
        if (!actorMotionWork_) {
            const auto budget =
                document.publicationWorkspaceBytes
                    ? std::make_shared<RetainedMemoryBudget>(document.publicationWorkspaceBytes)
                    : nullptr;
            actorMotionWork_ = std::allocate_shared<ActorMotionWork>(
                foundation_detail::SharedBudgetAllocator<ActorMotionWork>(budget.get()), budget);
        }
        actorMotionWork_->staged.resize(actors_.size());
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        halted_ = true;
        message = "Budget de publication depasse : reset necessaire";
        return false;
    }
    const auto result = publishActorMotionFrame(actors_,
                                                actorMotionWork_->staged,
                                                avoidanceRuntime_->solver(),
                                                physicalAvoidance,
                                                timeStep,
                                                document.maximumTrailPoints);
    if (result.status != ActorPublicationStatus::success) {
        halted_ = true;
        message = "Publication corporelle refusee : reset necessaire";
        if (result.index < actors_.size()) {
            report_.agents[result.index].navigation = RunVerdict::failed;
            fail(result.index,
                 RunFailureKind::actorFramePublicationRefused,
                 message,
                 actors_[result.index].position);
        }
        return false;
    }
    ++actorMotionWork_->committedFrames;
    return true;
}
bool Runner::finishActorFrame(const Document& document,
                              std::chrono::steady_clock::time_point started) {
    if (!applyActorFrame(document, started))
        return false;
    recordActorFrame(document, started, seconds + timeStep);
    return true;
}
bool Runner::applyActorFrame(const Document& document,
                             std::chrono::steady_clock::time_point started) {
    const auto* physicalAvoidance = queryPhysicalAvoidance(avoidanceRuntime_->solver());
    if (!physicalAvoidance) {
        message = "Capacite d'evitement physique indisponible";
        return false;
    }
    if (!proposeDynamics(document))
        return false;
    if (!certifyActorFrame(document, *physicalAvoidance, started))
        return false;
    return commitActorFrame(document, *physicalAvoidance);
}
void Runner::recordActorFrame(const Document& document,
                              std::chrono::steady_clock::time_point started,
                              double nextSeconds) {
    for (std::size_t i = 0; i < actors_.size(); ++i)
        for (std::size_t j = i + 1; j < actors_.size(); ++j) {
            if (!document.actors[i].enabled || !document.actors[j].enabled)
                continue;
            const auto delta = (actors_[i].position + actors_[i].avoidanceOffset)
                               - (actors_[j].position + actors_[j].avoidanceOffset);
            const auto direction = delta.length() > 0 ? delta.normalized() : Vec3{1, 0, 0};
            const auto& first = document.actors[i];
            const auto& second = document.actors[j];
            const auto separation =
                delta.length()
                - actorCollisionShape(first.body, first.profile.radius, first.profile.height)
                      .supportRadius(direction)
                - actorCollisionShape(second.body, second.profile.radius, second.profile.height)
                      .supportRadius(direction * -1);
            minimumSeparation = std::min(minimumSeparation, separation);
        }
    seconds = nextSeconds;
    auditFrame(document, false);
    timeline_.record(actors_, report_.steps, seconds);
    stepMs = elapsedMilliseconds(started);
}
} // namespace rgn_editor
