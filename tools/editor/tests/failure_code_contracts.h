#pragma once
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <rgn_editor/reporting/run_report.h>

#include "assertions.h"

namespace editor_tests {
using rgn_editor::RunFailureKind;
// Legacy wire names deliberately independent of the production catalogue.
struct FailureIdentity {
    rgn_editor::RunFailureKind kind;
    std::string_view name;
};
inline constexpr std::array failureIdentities{
    FailureIdentity{RunFailureKind::actionAcknowledgement, "action_acknowledgement"},
    FailureIdentity{RunFailureKind::actionBudget, "action_budget"},
    FailureIdentity{RunFailureKind::actionClockInvalid, "action_clock_invalid"},
    FailureIdentity{RunFailureKind::actionExecutionFailed, "action_execution_failed"},
    FailureIdentity{RunFailureKind::actionInvalid, "action_invalid"},
    FailureIdentity{RunFailureKind::actionLimits, "action_limits"},
    FailureIdentity{RunFailureKind::actionMissing, "action_missing"},
    FailureIdentity{RunFailureKind::actionObstructed, "action_obstructed"},
    FailureIdentity{RunFailureKind::actionPlanInvalid, "action_plan_invalid"},
    FailureIdentity{RunFailureKind::actionReservationDeviation, "action_reservation_deviation"},
    FailureIdentity{RunFailureKind::actionStepInvalid, "action_step_invalid"},
    FailureIdentity{RunFailureKind::actionTakeoffMismatch, "action_takeoff_mismatch"},
    FailureIdentity{RunFailureKind::actionWaitUnsupported, "action_wait_unsupported"},
    FailureIdentity{RunFailureKind::actorCollision, "actor_collision"},
    FailureIdentity{RunFailureKind::actorFramePublicationRefused,
                    "actor_frame_publication_refused"},
    FailureIdentity{RunFailureKind::capabilityDenied, "capability_denied"},
    FailureIdentity{RunFailureKind::capabilityProjection, "capability_projection"},
    FailureIdentity{RunFailureKind::domainDenied, "domain_denied"},
    FailureIdentity{RunFailureKind::drivenActionExecutionFailed, "driven_action_execution_failed"},
    FailureIdentity{RunFailureKind::dynamicsActionUnsupported, "dynamics_action_unsupported"},
    FailureIdentity{RunFailureKind::dynamicsStepFailed, "dynamics_step_failed"},
    FailureIdentity{RunFailureKind::dynamicsUnavailable, "dynamics_unavailable"},
    FailureIdentity{RunFailureKind::formationCollision, "formation_collision"},
    FailureIdentity{RunFailureKind::formationSlotProjection, "formation_slot_projection"},
    FailureIdentity{RunFailureKind::invalidCommand, "invalid_command"},
    FailureIdentity{RunFailureKind::nonFiniteState, "non_finite_state"},
    FailureIdentity{RunFailureKind::partialRoute, "partial_route"},
    FailureIdentity{RunFailureKind::physicalAvoidanceRefused, "physical_avoidance_refused"},
    FailureIdentity{RunFailureKind::physicalIntentRefused, "physical_intent_refused"},
    FailureIdentity{RunFailureKind::reservationCatalogFailed, "reservation_catalog_failed"},
    FailureIdentity{RunFailureKind::reservationExecutorUnsupported,
                    "reservation_executor_unsupported"},
    FailureIdentity{RunFailureKind::reservationInitialOverlap, "reservation_initial_overlap"},
    FailureIdentity{RunFailureKind::reservationOccupiedGoal, "reservation_occupied_goal"},
    FailureIdentity{RunFailureKind::reservationPreviewFailed, "reservation_preview_failed"},
    FailureIdentity{RunFailureKind::reservationRecoveryDisabled, "reservation_recovery_disabled"},
    FailureIdentity{RunFailureKind::reservationRecoveryFailed, "reservation_recovery_failed"},
    FailureIdentity{RunFailureKind::reservationScheduleFailed, "reservation_schedule_failed"},
    FailureIdentity{RunFailureKind::routeBudgetExceeded, "route_budget_exceeded"},
    FailureIdentity{RunFailureKind::routeUnavailable, "route_unavailable"},
    FailureIdentity{RunFailureKind::stalled, "stalled"},
    FailureIdentity{RunFailureKind::supportExit, "support_exit"},
    FailureIdentity{RunFailureKind::terrainCollision, "terrain_collision"},
};
inline void failureCodeContracts() {
    using namespace rgn_editor;
    static_assert(sizeof(RunFailureCode) == sizeof(std::string));
    static_assert(alignof(RunFailureCode) == alignof(std::string));
    struct LegacyFailure {
        std::string code, explanation;
        std::size_t step{};
        double seconds{};
        Vec3 position{};
        float penetration{};
    };
    static_assert(sizeof(RunFailure) == sizeof(LegacyFailure));
    static_assert(alignof(RunFailure) == alignof(LegacyFailure));
    static_assert(failureIdentities.size() + 1 == static_cast<std::size_t>(RunFailureKind::count));
    for (const auto& identity : failureIdentities) {
        // Native typed producer and extensible text adapter obey the same value contract.
        for (const auto code : {RunFailureCode(identity.kind),
                                RunFailureCode::fromExternal(std::string(identity.name))}) {
            require(code.name() == identity.name && code.kind() == identity.kind,
                    "failure wire identity is stable for both producers");
            require(!code.is(RunFailureKind::unknown), "known causes remain known");
            for (const auto& other : failureIdentities)
                require(code.is(other.kind) == (identity.kind == other.kind),
                        "typed predicates distinguish every built-in cause");
            auto copied = code;
            auto moved = std::move(copied);
            require(moved.name() == identity.name && moved.kind() == identity.kind,
                    "copy and move retain cause identity");
            RunReport report;
            report.agents.resize(1);
            report.agents.front().failure.emplace();
            report.agents.front().failure->code = code;
            report.agents.front().failure->explanation = "stalled";
            require(report.failed()
                        && report.hasOnlyStallFailures() == code.is(RunFailureKind::stalled),
                    "only the typed stall cause permits diagnostic continuation");
        }
    }
    const std::array unknown{std::string{},
                             std::string{"STALLED"},
                             std::string{"stalled "},
                             std::string{"host.stalled"},
                             std::string{"external_\xc3\xa9"},
                             std::string(4096, 'x'),
                             std::string("stalled\0host", 12)};
    for (auto name : unknown) {
        const auto expected = name;
        const auto code = RunFailureCode::fromExternal(std::move(name));
        require(code.name() == expected && code.kind() == RunFailureKind::unknown
                    && code.is(RunFailureKind::unknown) && !code.is(RunFailureKind::stalled),
                "unknown host identities retain bytes without granting continuation");
        RunReport report;
        report.agents.resize(1);
        report.agents.front().failure.emplace();
        report.agents.front().failure->code = code;
        report.agents.front().failure->explanation = "stalled";
        require(report.failed() && !report.hasOnlyStallFailures(),
                "diagnostic text cannot promote an unknown cause");
    }
    auto external = std::string{"action_budget"};
    const auto owned = RunFailureCode::fromExternal(external);
    external.assign("stalled");
    require(owned.is(RunFailureKind::actionBudget), "external code owns its source bytes");
    require(RunFailureCode{}.name().empty()
                && RunFailureCode(RunFailureKind::unknown).name().empty(),
            "unnamed failures preserve the former empty diagnostic");
    for (const auto invalid : {RunFailureKind::count, static_cast<RunFailureKind>(-1)}) {
        bool refused = false;
        try {
            const RunFailureCode rejected(invalid);
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        require(refused && !owned.is(invalid), "invalid typed identities are refused");
    }
}
} // namespace editor_tests
