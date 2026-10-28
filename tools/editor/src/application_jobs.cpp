#include <exception>
#include <string>
#include <utility>

#include <rgn_editor/application.h>
#include <rgn_editor/file_dialog.h>
#include <rgn_editor/scene/editing/scene_edit.h>

namespace rgn_editor {
void Application::rebuild(bool play, bool continueFromObservations) {
    if (job.active())
        return;
    playing = false;
    runner.cancelIntentStep();
    accumulator = 0;
    timelineIndex = -1;
    replaying = false;
    try {
        playAfterBuild = play;
        if (continueFromObservations) {
            auto continuation = runner.continuation();
            if (!continuation) {
                error = "Reprise : groupe cinematique reserve requis";
                return;
            }
            static_cast<void>(
                job.continueBuild(document, std::move(*continuation), runner.motionModels()));
        } else
            static_cast<void>(job.build(document, runner.motionModels(), runner.routingCache()));
        error.clear();
    } catch (const std::exception& e) {
        error = e.what();
    }
}
void Application::open(const std::string& path) {
    if (job.active())
        return;
    try {
        playing = replaying = false;
        runner.cancelIntentStep();
        playAfterBuild = false;
        static_cast<void>(job.import(pathFromUtf8(path), document, runner.motionModels()));
        error.clear();
    } catch (const std::exception& e) {
        error = e.what();
    }
}
void Application::pollJob() {
    if (runner.trafficBusy())
        static_cast<void>(runner.finishReservedTraffic(document));
    auto prepared = job.poll();
    if (!prepared)
        return;
    if (!prepared->sourceCurrent(document)) {
        playAfterBuild = false;
        return;
    }
    if (prepared->continuation && !runner.continuationCurrent(*prepared->continuation)) {
        error = "Reprise refusee : observations perimees ou execution engagee";
        playAfterBuild = false;
        return;
    }
    error = prepared->error;
    if (!prepared->runner) {
        playAfterBuild = false;
        return;
    }
    const auto& destination = prepared->imported ? *prepared->imported : document;
    if (!prepared->runner->reportCurrent(destination)) {
        error = "Preparation refusee : source de navigation differente";
        playAfterBuild = false;
        return;
    }
    if (prepared->imported) {
        selectedObject = -1;
        selection = EditTarget::none;
        drag = {};
        popup = EditTarget::none;
        gizmoEditing = false;
        inspectorEditing = false;
        document = std::move(*prepared->imported);
        if (!document.objects().empty())
            selectedObject = 0;
        camera.frame(document.geometryBounds());
        terrainCamera.frame(document.geometryBounds());
    }
    runner = std::move(*prepared->runner);
    runner.asynchronousTraffic(true);
    runner.asynchronousIntents(true);
    importMs = prepared->importMs;
    accumulator = 0;
    timelineIndex = -1;
    playing = playAfterBuild && !runner.report().failed();
    playAfterBuild = false;
}
} // namespace rgn_editor
