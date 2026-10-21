#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/arrival/controller.h>
#include <rgn/motion/control/guidance/owned_stationary_path.h>
#include <rgn/motion/control/guidance/preparation_support.h>
#include <rgn/motion/control/guidance/stationary_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace rgn::guidance_detail {
namespace {
class ProposalCompletion {
    StationaryGuidanceSupport& support_;
    bool pending_{true};

public:
    explicit ProposalCompletion(StationaryGuidanceSupport& support) : support_(support) {}
    ProposalCompletion(const ProposalCompletion&) = delete;
    ProposalCompletion& operator=(const ProposalCompletion&) = delete;
    ProposalCompletion(ProposalCompletion&&) = delete;
    ProposalCompletion& operator=(ProposalCompletion&&) = delete;
    ~ProposalCompletion() {
        if (pending_)
            support_.finishProposal();
    }
    void finish() {
        support_.finishProposal();
        pending_ = false;
    }
};
} // namespace
PathStatus prepareStationaryController(StationaryControllerRequest request,
                                       NavigationAgentProfile agent,
                                       StationaryControllerStaging& staged) {
    if (!request.budget || !request.terrain || !request.bodies || staged.support
        || staged.controller || staged.plan.status() != MotionPlanStatus::invalid)
        return PathStatus::invalidRequest;
    if (request.routing.memoryBudget && request.routing.memoryBudget != request.budget)
        return PathStatus::invalidRequest;
    request.routing.memoryBudget = request.budget;
    // This admission phase calls no terrain oracle. Only its own typed ledger
    // refusal is translated; foreign exceptions from proposal/fitting propagate.
    try {
        staged.support = std::allocate_shared<StationaryGuidanceSupport>(
            foundation_detail::SharedBudgetAllocator<StationaryGuidanceSupport>(
                request.budget.get()),
            std::move(request.terrain),
            request.bodies,
            request.mover,
            request.clearance,
            request.maximumPairChecks);
        const auto configured =
            staged.support->configure(request.actorControl, request.groupControl, request.budget);
        if (configured != PathStatus::success)
            return configured;
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        return PathStatus::budgetExceeded;
    }
    // One proposal owns one counter transition. Sealing on refusal/exception
    // preserves the work already paid by a conditional-cohort owner; it never
    // retries a route or makes partial staging executable.
    ProposalCompletion completion(*staged.support);
    auto route = motion_detail::proposeOwnedStationaryGroundPath(
        {request.mover,
         request.target,
         *request.bodies,
         staged.support->terrain(),
         request.clearance,
         request.controller.motionPlan.fitting.maximumCurveDeviation,
         request.maximumBodies,
         request.maximumPairChecks,
         request.routing,
         staged.support->execution(),
         request.visibility},
        staged.support->proposalWork());
    staged.expandedNodes = route.result.expandedNodes;
    staged.peakBytes = std::max(staged.peakBytes, request.budget->used());
    if (route.result.status != PathStatus::success)
        return route.result.status;
    completion.finish();
    auto fitting = request.controller.motionPlan;
    fitting.fitting.agentRadius = request.clearance;
    // Zero is the structural baked-radius complement: the retained support
    // already applies clearance and the fitter receives that same user radius.
    staged.plan = MotionPlan::buildConstrained(
        std::move(route.path), staged.support, 0, fitting, request.budget);
    staged.peakBytes = std::max(staged.peakBytes, request.budget->used());
    if (staged.support->status() != PathStatus::success)
        return staged.support->status();
    if (staged.plan.status() == MotionPlanStatus::budgetExceeded)
        return PathStatus::budgetExceeded;
    staged.controller = motion_detail::makeArrivalRegionController(
        staged.plan, std::move(agent), request.controller, request.arrivalPrecision);
    // P proposed PathPoints: after adoption, MotionPlan independently admits its
    // retained generation. Retire the proposal's temporary O(P) admission here,
    // before caller preview/forecast, instead of carrying the overlapping lease
    // through those later phases. Lease release is O(1) atomic bookkeeping; Path
    // teardown, retained payload destruction, allocators and reclamation keep
    // their own costs. This reduces concurrent admission, not its O(P) asymptotic
    // bound or process RSS; the output remains charged by the plan/controller.
    // Measured checkpoints and preserved outcomes: stationary-cohort-preparation-20261021.
    return staged.controller ? PathStatus::success : PathStatus::invalidRequest;
}
} // namespace rgn::guidance_detail
