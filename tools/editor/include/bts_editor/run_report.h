#pragma once
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <bts_editor/document.h>

namespace bts_editor {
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
class Runner;
// One self-contained JSON: original scene, per-agent outcomes and first failures.
void saveRunReport(const Document& document,
                   const Runner& runner,
                   const std::filesystem::path& path,
                   bool includeGeometry = false);
} // namespace bts_editor
