#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <rgn_editor/reporting/run_failure_code.h>
#include <rgn_editor/reporting/run_report.h>

namespace rgn_editor {
const char* verdictName(RunVerdict verdict) {
    switch (verdict) {
        case RunVerdict::empty:
            return "not_applicable";
        case RunVerdict::running:
            return "running";
        case RunVerdict::succeeded:
            return "succeeded";
        case RunVerdict::failed:
            return "failed";
        case RunVerdict::incomplete:
            return "incomplete";
    }
    return "incomplete";
}
const char* verdictLabel(RunVerdict verdict) {
    switch (verdict) {
        case RunVerdict::empty:
            return "Aucun trajet";
        case RunVerdict::running:
            return "En cours";
        case RunVerdict::succeeded:
            return "Arrivee reussie";
        case RunVerdict::failed:
            return "Echec";
        case RunVerdict::incomplete:
            return "Incomplet";
    }
    return "Incomplet";
}
RunVerdict RunReport::navigation() const {
    if (!error.empty())
        return RunVerdict::failed;
    bool any = false, pending = false;
    for (const auto& actor : agents) {
        if (actor.navigation == RunVerdict::failed || actor.failure)
            return RunVerdict::failed;
        any |= actor.navigation != RunVerdict::empty;
        pending |= actor.navigation == RunVerdict::running;
    }
    return !any      ? RunVerdict::empty
           : pending ? (stopped ? RunVerdict::incomplete : RunVerdict::running)
                     : RunVerdict::succeeded;
}
bool RunReport::failed() const {
    return navigation() == RunVerdict::failed
           || std::any_of(agents.begin(), agents.end(), [](const auto& actor) {
                  return actor.failure.has_value();
              });
}
bool RunReport::hasOnlyStallFailures() const {
    if (!error.empty())
        return false;
    bool stalled = false;
    for (const auto& actor : agents) {
        if (actor.bodyFailed || (actor.navigation == RunVerdict::failed && !actor.failure)
            || (actor.failure && !actor.failure->code.is(RunFailureKind::stalled)))
            return false;
        stalled |= actor.failure.has_value();
    }
    return stalled;
}
namespace {
constexpr std::array names{
    std::string_view{},
    std::string_view{"action_acknowledgement"},
    std::string_view{"action_budget"},
    std::string_view{"action_clock_invalid"},
    std::string_view{"action_execution_failed"},
    std::string_view{"action_invalid"},
    std::string_view{"action_limits"},
    std::string_view{"action_missing"},
    std::string_view{"action_obstructed"},
    std::string_view{"action_plan_invalid"},
    std::string_view{"action_reservation_deviation"},
    std::string_view{"action_step_invalid"},
    std::string_view{"action_takeoff_mismatch"},
    std::string_view{"action_wait_unsupported"},
    std::string_view{"actor_collision"},
    std::string_view{"actor_frame_publication_refused"},
    std::string_view{"capability_denied"},
    std::string_view{"capability_projection"},
    std::string_view{"domain_denied"},
    std::string_view{"driven_action_execution_failed"},
    std::string_view{"dynamics_action_unsupported"},
    std::string_view{"dynamics_step_failed"},
    std::string_view{"dynamics_unavailable"},
    std::string_view{"formation_collision"},
    std::string_view{"formation_slot_projection"},
    std::string_view{"invalid_command"},
    std::string_view{"non_finite_state"},
    std::string_view{"partial_route"},
    std::string_view{"physical_avoidance_refused"},
    std::string_view{"physical_intent_refused"},
    std::string_view{"reservation_catalog_failed"},
    std::string_view{"reservation_executor_unsupported"},
    std::string_view{"reservation_initial_overlap"},
    std::string_view{"reservation_occupied_goal"},
    std::string_view{"reservation_preview_failed"},
    std::string_view{"reservation_recovery_disabled"},
    std::string_view{"reservation_recovery_failed"},
    std::string_view{"reservation_schedule_failed"},
    std::string_view{"route_budget_exceeded"},
    std::string_view{"route_unavailable"},
    std::string_view{"stalled"},
    std::string_view{"support_exit"},
    std::string_view{"terrain_collision"},
};
static_assert(names.size() == static_cast<std::size_t>(RunFailureKind::count));
} // namespace
RunFailureCode::RunFailureCode(RunFailureKind kind) {
    const auto index = static_cast<std::size_t>(kind);
    if (index >= names.size())
        throw std::invalid_argument("Unknown report failure kind");
    name_ = names[index];
}
RunFailureCode RunFailureCode::fromExternal(std::string name) {
    RunFailureCode result;
    result.name_ = std::move(name);
    return result;
}
RunFailureKind RunFailureCode::kind() const noexcept {
    // K catalogue entries, L stored text length: O(K*L) worst-case comparisons,
    // O(1) auxiliary storage. No cache that could drift from the wire identity.
    // Diagnostic enumeration only; continuation uses the direct typed predicate.
    for (std::size_t index = 0; index < names.size(); ++index)
        if (name_ == names[index])
            return static_cast<RunFailureKind>(index);
    return RunFailureKind::unknown;
}
bool RunFailureCode::is(RunFailureKind kind) const noexcept {
    const auto index = static_cast<std::size_t>(kind);
    if (index >= names.size())
        return false;
    // One typed known-cause comparison costs O(L) time / O(1) extra storage,
    // exactly as the former string check. Unknown classification costs O(K*L).
    // Both exclude caller string construction, allocation and reclamation.
    return kind == RunFailureKind::unknown ? this->kind() == kind : name_ == names[index];
}
std::string_view RunFailureCode::name() const noexcept {
    return name_;
}
} // namespace rgn_editor
