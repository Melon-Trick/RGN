#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <rgn_editor/runner.h>
#include <rgn_editor/runner_continuation.h>
#include <rgn_editor/scene/document.h>
namespace rgn_editor {
struct PreparedScene {
    std::unique_ptr<Document> imported;
    std::unique_ptr<Runner> runner;
    // Preparation/global navigation errors. Per-agent refusals remain in the
    // current runner report and must not turn a valid imported scene into an
    // import error. Continuations still require whole-report success.
    std::string error;
    std::uint64_t revision{};
    /// Origin captured by SceneJob, independent of a substitute's result metadata.
    std::shared_ptr<const DocumentSourceIdentity> documentSource;
    [[nodiscard]] bool sourceCurrent(const Document& document) const noexcept {
        return documentSource && documentSource == document.sourceIdentity()
               && revision == document.revision;
    }
    double importMs{};
    std::optional<rgn::AvoidanceIntentResult> initialIntents;
    /// Owned source read-set carried to final publication, never just the scene revision.
    std::shared_ptr<const RunnerContinuation> continuation;
};

/// Owned worker input. A continuation is never published when admission fails.
struct ScenePreparation {
    Document document;
    bool imported{};
    std::uint64_t revision{};
    double importMs{};
    std::shared_ptr<rgn::NavigationMotionModelRegistry> models;
    std::shared_ptr<const RunnerContinuation> continuation;
    std::optional<RunnerRoutingCache> routing;
};
class IScenePreparer {
public:
    IScenePreparer() = default;
    IScenePreparer(const IScenePreparer&) = default;
    IScenePreparer& operator=(const IScenePreparer&) = default;
    IScenePreparer(IScenePreparer&&) = default;
    IScenePreparer& operator=(IScenePreparer&&) = default;
    virtual ~IScenePreparer() = default;
    /// Immutable strategy, callable concurrently on independent owned requests.
    /// Cancellation applies to optional intent forecasting; build/import complete.
    /// Returns a candidate only; revision checks/publication belong to the owner.
    /// SceneJob retains/attaches origin identity/version and the continuation read-set
    /// independently, so substitutes cannot omit or replace final source validation.
    virtual PreparedScene
    prepare(ScenePreparation request,
            const std::shared_ptr<const std::atomic_bool>& cancellation) const = 0;
};
[[nodiscard]] std::shared_ptr<const IScenePreparer> createScenePreparer();
} // namespace rgn_editor
