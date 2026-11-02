#pragma once
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/step_context.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/schedule/controller_preparation_access.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_route.h>

#include <optional>
#include <string>

namespace rgn {
/// Follows the admitted route using existing movement/model/reservation contracts.
/// Rejection preserves occupied reservations; departure is admitted only after
/// the active segment's physical stop and current route have been checked.
struct NavigationService::Implementation::MovementStep {
    // Prepare diagnostics and bind retirement before the admitted terminal
    // transition. No authority/certificate is granted by construction. The Agent
    // stays unmoved and exclusively owned through publish and scope destruction.
    // publish() is one-shot/nonthrowing, without query/allocation/reclamation;
    // retired payloads live until AFTER the feature installs its terminal facts.
    class DestinationCompletion final {
    public:
        explicit DestinationCompletion(Agent& target);
        // Prepare the existing output projection before publishing. The owning
        // admission supplies this target's handle; inputs stay stable until commit.
        [[nodiscard]] NavigationServiceOutput prepareOutput(const Implementation& service,
                                                            NavigationAgentHandle handle) const;
        [[nodiscard]] bool publish() noexcept;

    private:
        Agent& target_;
        motion_detail::ControllerPreparationAccess::ClearPublication clear_;
        std::string message_;
    };
    // Unpublished value facts. Controller tracking is provisional under the
    // caller's outer transaction; no Agent result/receipt is written here.
    struct PreparedMovement {
        MovementCommand movement;
        std::optional<NavigationDrivenMovement> driven;
        std::optional<NavigationDrivenStepReceipt> receipt;
        std::optional<NavigationReservationConflict> reservation;
    };
    StepContext& step;
    [[nodiscard]] NavigationServiceOutput advance();
    [[nodiscard]] PreparedMovement prepareMovement();
    // Same owning publication for individual and cohort updates. Fixed value
    // assignments only; no query, allocation, callback or physical application.
    void publishMovement(PreparedMovement&&) noexcept;
    static void completeDestination(Agent& target);
    [[nodiscard]] static engine_detail::ServiceCompletionStatus
    admitCompletion(Implementation& service,
                    const Agent& target,
                    const engine_detail::ServiceCompletionEvidence& evidence,
                    const NavigationDrivenState& observed,
                    std::optional<NavigationReservationConflict>& reservation);

private:
    [[nodiscard]] bool admitRoute();
    [[nodiscard]] MovementCommand computeMovement();
    void rejectMovement();
    [[nodiscard]] NavigationServiceOutput finishSegment(MovementCommand movement);
    [[nodiscard]] NavigationServiceOutput beginTransition(const TransitionTraversal& transition,
                                                          MovementCommand movement);
};
} // namespace rgn
