#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>
#include <bts_editor/scene/document.h>
namespace bts_editor {
struct PreparedScene {
    std::unique_ptr<Document> imported;
    std::unique_ptr<Runner> runner;
    std::string error;
    std::uint64_t revision{};
    double importMs{};
    std::optional<beyond_the_stars::AvoidanceIntentResult> initialIntents;
};

/// Owned worker input. A continuation is never published when admission fails.
struct ScenePreparation {
    Document document;
    bool imported{};
    std::uint64_t revision{};
    double importMs{};
    std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models;
    std::optional<RunnerContinuation> continuation;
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
    virtual PreparedScene
    prepare(ScenePreparation request,
            const std::shared_ptr<const std::atomic_bool>& cancellation) const = 0;
};
[[nodiscard]] std::shared_ptr<const IScenePreparer> createScenePreparer();
} // namespace bts_editor
