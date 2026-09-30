#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <future>
#include <memory>
#include <optional>
#include <utility>

#include <bts_editor/scene/document.h>
#include <bts_editor/retained_routing.h>
#include <bts_editor/runner.h>
#include <bts_editor/runner_continuation.h>
#include <bts_editor/runner_intent_preparation.h>
#include <bts_editor/scene/scene_io.h>
#include <bts_editor/scene_job.h>
#include <bts_editor/timing.h>

namespace bts_editor {
namespace {
PreparedScene prepare(Document document,
                      bool imported,
                      std::uint64_t revision,
                      double importMs,
                      std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models,
                      const RunnerContinuation* continuation = nullptr,
                      const RunnerRoutingCache* routing = nullptr,
                      const std::shared_ptr<const std::atomic_bool>& cancellation = {}) {
    PreparedScene result;
    result.revision = revision;
    result.importMs = importMs;
    try {
        result.runner = std::make_unique<Runner>(std::move(models));
        if (!result.runner->rebuild(document, continuation, routing)
            || result.runner->report().failed()) {
            result.error = result.runner->message;
            if (continuation)
                result.runner.reset(); // A continuation never replaces the live group on refusal.
        }
        if (result.runner && result.error.empty() && !continuation)
            result.initialIntents =
                RunnerIntentPreparation::prepare(*result.runner, document, cancellation);
        if (imported)
            result.imported = std::make_unique<Document>(std::move(document));
    } catch (const std::exception& error) {
        result.error = error.what();
        result.runner.reset();
    }
    return result;
}
} // namespace
bool SceneJob::build(const Document& document,
                     std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models,
                     RunnerRoutingCache routing) {
    if (active())
        return false;
    preparationCancellation_ = std::make_shared<std::atomic_bool>();
    pending_ = std::async(std::launch::async,
                          [cancellation = preparationCancellation_,
                           snapshot = document.snapshot(),
                           models = std::move(models),
                           routing = std::move(routing)]() mutable {
                              const auto revision = snapshot.revision;
                              return prepare(std::move(snapshot),
                                             false,
                                             revision,
                                             0,
                                             std::move(models),
                                             nullptr,
                                             &routing,
                                             cancellation);
                          });
    return true;
}
bool SceneJob::continueBuild(
    const Document& document,
    RunnerContinuation continuation,
    std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models) {
    if (active())
        return false;
    pending_ = std::async(
        std::launch::async,
        [snapshot = document.snapshot(),
         continuation = std::move(continuation),
         models = std::move(models)]() mutable {
            const auto revision = snapshot.revision;
            return prepare(
                std::move(snapshot), false, revision, 0, std::move(models), &continuation);
        });
    return true;
}
bool SceneJob::import(const std::filesystem::path& path,
                      std::uint64_t revision,
                      std::shared_ptr<beyond_the_stars::NavigationMotionModelRegistry> models) {
    if (active())
        return false;
    preparationCancellation_ = std::make_shared<std::atomic_bool>();
    pending_ = std::async(
        std::launch::async,
        [cancellation = preparationCancellation_, path, revision, models = std::move(models)] {
            try {
                const auto started = std::chrono::steady_clock::now();
                auto document = loadDocument(path);
                document.revision = revision + 1;
                const auto importMs = elapsedMilliseconds(started);
                return prepare(std::move(document),
                               true,
                               revision,
                               importMs,
                               models,
                               nullptr,
                               nullptr,
                               cancellation);
            } catch (const std::exception& error) {
                PreparedScene result;
                result.revision = revision;
                result.error = error.what();
                return result;
            }
        });
    return true;
}
std::optional<PreparedScene> SceneJob::poll() {
    if (!active() || pending_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return {};
    return pending_.get();
}
} // namespace bts_editor
