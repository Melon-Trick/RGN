#pragma once
#include <filesystem>

#include <rgn_editor/framework/tasks/single_task.h>
#include <rgn_editor/jobs/scene_preparation.h>
namespace rgn_editor {
/// Owner-thread facade. Captured strategy/snapshot outlive each admitted task.
class SceneJob {
public:
    explicit SceneJob(std::shared_ptr<const IScenePreparer> preparer = createScenePreparer());
    void cancelPreparation() noexcept {
        pending_.cancel();
    }
    [[nodiscard]] bool active() const noexcept {
        return pending_.active();
    }
    bool build(const Document& document,
               std::shared_ptr<rgn::NavigationMotionModelRegistry> models =
                   std::make_shared<rgn::NavigationMotionModelRegistry>(),
               RunnerRoutingCache routing = {});
    /// The owner pauses simulation until poll/publication; document revisions reject edited jobs.
    bool continueBuild(const Document& document,
                       RunnerContinuation continuation,
                       std::shared_ptr<rgn::NavigationMotionModelRegistry> models =
                           std::make_shared<rgn::NavigationMotionModelRegistry>());
    bool import(const std::filesystem::path& path,
                std::uint64_t revision,
                std::shared_ptr<rgn::NavigationMotionModelRegistry> models =
                    std::make_shared<rgn::NavigationMotionModelRegistry>());
    std::optional<PreparedScene> poll();

private:
    std::shared_ptr<const IScenePreparer> preparer_;
    tasks::SingleTask<PreparedScene> pending_;
};
} // namespace rgn_editor
