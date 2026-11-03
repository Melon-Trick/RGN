#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/reporting/run_failure_code.h>

namespace rgn_editor {
using rgn::Vec3;
enum class RunVerdict {
    empty,
    running,
    succeeded,
    failed,
    incomplete
};
[[nodiscard]] const char* verdictName(RunVerdict verdict);
[[nodiscard]] const char* verdictLabel(RunVerdict verdict);
struct RunFailure {
    RunFailureCode code;
    std::string explanation;
    std::size_t step{};
    double seconds{};
    Vec3 position{};
    float penetration{};
};
struct AgentRunReport {
    RunVerdict navigation{RunVerdict::empty};
    std::optional<RunFailure> failure;
    Vec3 lastPosition{}, lastVelocity{}, lastAcceleration{};
    double distance{};
    float maximumSpeed{}, maximumAcceleration{}, maximumJerk{};
    double activeSeconds{}, slowSeconds{}, longestSlowSeconds{}, currentSlowSeconds{};
    double reservedBrakingSeconds{};
    std::optional<double> arrivalSeconds;
    std::size_t bodyChecks{};
    bool bodyFailed{};
};
struct RunReport {
    AvoidanceIntentAudit avoidanceIntents;
    std::vector<AgentRunReport> agents;
    /// Absolute simulation clock at the start of this geometry/report epoch.
    double startSeconds{};
    std::size_t steps{};
    double auditMs{};
    bool stopped{};
    std::string error;
    [[nodiscard]] RunVerdict navigation() const;
    [[nodiscard]] bool failed() const;
    /// Diagnostic continuation only: never admits body failures, other failures or errors.
    /// The original failures and failed verdict remain intact.
    [[nodiscard]] bool hasOnlyStallFailures() const;
};
} // namespace rgn_editor
