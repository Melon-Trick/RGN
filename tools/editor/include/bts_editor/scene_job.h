#pragma once
#include <cstdint>
#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <string>

#include <bts_editor/document.h>
#include <bts_editor/runner.h>

namespace bts_editor {
struct PreparedScene {
    std::unique_ptr<Document> imported;
    std::unique_ptr<Runner> runner;
    std::string error;
    std::uint64_t revision{};
    double importMs{};
};
// One independent worker; publication and revision checks belong to the UI thread.
class SceneJob {
public:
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
};
} // namespace bts_editor
