#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <bts_editor/avoidance_intents.h>

namespace bts_editor {
using beyond_the_stars::Vec3;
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
    std::string code, explanation;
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
};
} // namespace bts_editor
