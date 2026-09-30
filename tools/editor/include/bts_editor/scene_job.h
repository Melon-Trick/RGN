#pragma once
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <string>

#include <bts_editor/scene/document.h>
#include <bts_editor/runner.h>

namespace bts_editor {
struct PreparedScene {
    std::unique_ptr<Document> imported;
    std::unique_ptr<Runner> runner;
    std::string error;
    std::uint64_t revision{};
    double importMs{};
    std::optional<beyond_the_stars::AvoidanceIntentResult> initialIntents;
};
// One independent worker; publication and revision checks belong to the UI thread.
class SceneJob {
public:
    SceneJob() = default;
    SceneJob(const SceneJob&) = delete;
    SceneJob& operator=(const SceneJob&) = delete;
    SceneJob(SceneJob&&) = delete;
    SceneJob& operator=(SceneJob&&) = delete;
    ~SceneJob() {
        cancelPreparation();
    }
    /// Cancels only the optional native intent preparation. Rebuild/import retain their
    /// existing completion contract. Destruction still joins the existing async future;
    /// cancellation latency includes its current bounded native update/oracle call.
    void cancelPreparation() noexcept {
        if (preparationCancellation_)
            preparationCancellation_->store(true, std::memory_order_relaxed);
    }
    [[nodiscard]] bool active() const {
        return pending_.valid();
    }
    bool build(const Document& document,
               std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models =
                   std::make_shared<beyond_the_stars::NavigationMotionModelRegistry>(),
               RunnerRoutingCache routing = {});
    /// The owner pauses simulation until poll/publication; document revisions reject edited jobs.
    bool continueBuild(const Document& document,
                       RunnerContinuation continuation,
                       std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models =
                           std::make_shared<beyond_the_stars::NavigationMotionModelRegistry>());
    bool import(const std::filesystem::path& path,
                std::uint64_t revision,
                std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models =
                    std::make_shared<beyond_the_stars::NavigationMotionModelRegistry>());
    std::optional<PreparedScene> poll();

private:
    std::future<PreparedScene> pending_;
    std::shared_ptr<std::atomic_bool> preparationCancellation_;
};
} // namespace bts_editor
