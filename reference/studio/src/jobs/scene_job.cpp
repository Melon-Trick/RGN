#include <atomic>
#include <chrono>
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
namespace {
PreparedScene preparePinned(const IScenePreparer& preparer,
                            ScenePreparation request,
                            std::shared_ptr<const DocumentSourceIdentity> origin,
                            const std::shared_ptr<const std::atomic_bool>& cancellation) {
    // O(1) metadata pins/bookkeeping, no additional document/actor/target copy.
    // Strategy work, source snapshots and last-owner reclamation are excluded.
    // The owner attaches the origin/version/read-set after the strategy returns;
    // interchangeable preparers cannot substitute final publication provenance.
    const auto revision = request.revision;
    auto continuation = request.continuation;
    auto prepared = preparer.prepare(std::move(request), cancellation);
    prepared.revision = revision;
    prepared.documentSource = std::move(origin);
    prepared.continuation = std::move(continuation);
    return prepared;
}
} // namespace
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
         origin = document.sourceIdentity(),
         request = ScenePreparation{document.snapshot(),
                                    false,
                                    document.revision,
                                    0,
                                    std::move(models),
                                    {},
                                    std::move(routing)}](const auto& cancellation) mutable {
            return preparePinned(*preparer, std::move(request), std::move(origin), cancellation);
        });
}
bool SceneJob::continueBuild(const Document& document,
                             RunnerContinuation continuation,
                             std::shared_ptr<rgn::NavigationMotionModelRegistry> models) {
    if (active())
        return false;
    return pending_.start([preparer = preparer_,
                           origin = document.sourceIdentity(),
                           request = ScenePreparation{
                               document.snapshot(),
                               false,
                               document.revision,
                               0,
                               std::move(models),
                               std::make_shared<const RunnerContinuation>(std::move(continuation)),
                               {}}](const auto& cancellation) mutable {
        return preparePinned(*preparer, std::move(request), std::move(origin), cancellation);
    });
}
bool SceneJob::import(const std::filesystem::path& path,
                      const Document& source,
                      std::shared_ptr<rgn::NavigationMotionModelRegistry> models) {
    if (active())
        return false;
    return pending_.start([preparer = preparer_,
                           path,
                           revision = source.revision,
                           origin = source.sourceIdentity(),
                           models = std::move(models)](const auto& cancellation) {
        try {
            const auto started = std::chrono::steady_clock::now();
            auto document = loadDocument(path);
            document.revision = revision + 1;
            const auto importMs = elapsedMilliseconds(started);
            return preparePinned(*preparer,
                                 {std::move(document), true, revision, importMs, models, {}, {}},
                                 origin,
                                 cancellation);
        } catch (const std::exception& error) {
            PreparedScene result;
            result.revision = revision;
            result.documentSource = origin;
            result.error = error.what();
            return result;
        }
    });
}
std::optional<PreparedScene> SceneJob::poll() {
    return pending_.poll();
}
} // namespace rgn_editor
