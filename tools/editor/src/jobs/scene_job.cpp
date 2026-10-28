#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

#include <rgn_editor/jobs/scene_job.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/timing.h>

#include "rgn/engine/registry/navigation_motion_model_registry.h"
#include "rgn_editor/jobs/scene_preparation.h"
#include "rgn_editor/retained_routing.h"
#include "rgn_editor/runner_continuation.h"
namespace rgn_editor {
SceneJob::SceneJob(std::shared_ptr<const IScenePreparer> preparer)
    : preparer_(std::move(preparer)) {
    if (!preparer_)
        throw std::invalid_argument("Scene preparation strategy is required");
}
bool SceneJob::build(const Document& document,
                     std::shared_ptr<rgn::NavigationMotionModelRegistry> models,
                     RunnerRoutingCache routing) {
    if (active())
        return false;
    return pending_.start(
        [preparer = preparer_,
         request = ScenePreparation{document.snapshot(),
                                    false,
                                    document.revision,
                                    0,
                                    std::move(models),
                                    {},
                                    std::move(routing)}](const auto& cancellation) mutable {
            return preparer->prepare(std::move(request), cancellation);
        });
}
bool SceneJob::continueBuild(const Document& document,
                             RunnerContinuation continuation,
                             std::shared_ptr<rgn::NavigationMotionModelRegistry> models) {
    if (active())
        return false;
    return pending_.start([preparer = preparer_,
                           request = ScenePreparation{
                               document.snapshot(),
                               false,
                               document.revision,
                               0,
                               std::move(models),
                               std::make_shared<const RunnerContinuation>(std::move(continuation)),
                               {}}](const auto& cancellation) mutable {
        // One immutable source capture survives both preparation and final admission.
        // Retain the pointer before the strategy consumes the request, without another
        // actor/target/routing copy; final publication never trusts strategy metadata.
        auto source = request.continuation;
        auto prepared = preparer->prepare(std::move(request), cancellation);
        prepared.continuation = std::move(source);
        return prepared;
    });
}
bool SceneJob::import(const std::filesystem::path& path,
                      std::uint64_t revision,
                      std::shared_ptr<rgn::NavigationMotionModelRegistry> models) {
    if (active())
        return false;
    return pending_.start([preparer = preparer_, path, revision, models = std::move(models)](
                              const auto& cancellation) {
        try {
            const auto started = std::chrono::steady_clock::now();
            auto document = loadDocument(path);
            document.revision = revision + 1;
            const auto importMs = elapsedMilliseconds(started);
            return preparer->prepare(
                {std::move(document), true, revision, importMs, models, {}, {}}, cancellation);
        } catch (const std::exception& error) {
            PreparedScene result;
            result.revision = revision;
            result.error = error.what();
            return result;
        }
    });
}
std::optional<PreparedScene> SceneJob::poll() {
    return pending_.poll();
}
} // namespace rgn_editor
