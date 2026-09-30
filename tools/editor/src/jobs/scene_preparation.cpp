#include <atomic>
#include <exception>
#include <memory>
#include <utility>

#include <bts_editor/jobs/scene_preparation.h>
#include <bts_editor/runner_intent_preparation.h>

#include "bts_editor/runner.h"
#include "bts_editor/scene/document.h"
namespace bts_editor {
namespace {
class RunnerScenePreparer final : public IScenePreparer {
public:
    PreparedScene
    prepare(ScenePreparation request,
            const std::shared_ptr<const std::atomic_bool>& cancellation) const override {
        PreparedScene result;
        result.revision = request.revision;
        result.importMs = request.importMs;
        try {
            result.runner = std::make_unique<Runner>(std::move(request.models));
            const auto* continuation = request.continuation ? &*request.continuation : nullptr;
            if (!result.runner->rebuild(
                    request.document, continuation, request.routing ? &*request.routing : nullptr)
                || result.runner->report().failed()) {
                result.error = result.runner->message;
                if (continuation)
                    result.runner.reset();
            }
            if (result.runner && result.error.empty() && !continuation)
                result.initialIntents = RunnerIntentPreparation::prepare(
                    *result.runner, request.document, cancellation);
            if (request.imported)
                result.imported = std::make_unique<Document>(std::move(request.document));
        } catch (const std::exception& error) {
            result.error = error.what();
            result.runner.reset();
        }
        return result;
    }
};
} // namespace
std::shared_ptr<const IScenePreparer> createScenePreparer() {
    return std::make_shared<RunnerScenePreparer>();
}
} // namespace bts_editor
