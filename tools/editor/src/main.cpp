#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <imgui.h>
#include <iostream>
#include <memory>
#include <optional>
#include <sokol_app.h>
#include <sokol_gfx.h>
#include <sokol_glue.h>
#include <sokol_log.h>
#include <string>
#include <system_error>

#include <bts_editor/application.h>
#include <bts_editor/capture.h>
#include <bts_editor/file_dialog.h>
#include <bts_editor/reporting/report_io.h>
#include <bts_editor/reporting/run_report.h>
#include <bts_editor/run_execution.h>
#include <bts_editor/scene/editing/scene_edit.h>
#include <bts_editor/viewport/sokol_renderer.h>
#include <util/sokol_gl.h>
#include <util/sokol_imgui.h>

#include "bts_editor/runner.h"

namespace {
std::unique_ptr<bts_editor::Application> app;
std::string initialFile;
std::string capturePath;
std::string reportPath;
int simulationSteps{};
int seekStep{-1};
int initialTab{1};
bts_editor::EditTarget initialInspector{bts_editor::EditTarget::none};
int frameCount{};
bool initialReady{};
bool runRequested{};
std::optional<bts_editor::RunExecution> initialExecution;
void initialize() {
    sg_desc graphics{};
    graphics.environment = sglue_environment();
    graphics.logger.func = slog_func;
    sg_setup(graphics);
    simgui_desc_t gui{};
    gui.no_default_font = true;
    gui.logger.func = slog_func;
    gui.ini_filename = capturePath.empty() ? "navigation-studio-v4.ini" : nullptr;
    simgui_setup(gui);
    ImGui::GetIO().Fonts->AddFontDefaultVector();
    ImGui::GetIO().ConfigFlags =
        static_cast<ImGuiConfigFlags>(static_cast<unsigned>(ImGui::GetIO().ConfigFlags)
                                      | static_cast<unsigned>(ImGuiConfigFlags_DockingEnable));
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.FontSizeBase = 16;
    style.FrameRounding = 4;
    style.GrabRounding = 4;
    style.WindowPadding = {14, 12};
    style.Colors[ImGuiCol_WindowBg] = {.065F, .083F, .115F, 1};
    style.Colors[ImGuiCol_PopupBg] = {.065F, .083F, .115F, 1};
    style.Colors[ImGuiCol_Header] = {.08F, .28F, .32F, 1};
    style.Colors[ImGuiCol_Button] = {.09F, .35F, .39F, 1};
    app = std::make_unique<bts_editor::Application>();
    app->renderer = bts_editor::createSokolViewportRenderer();
    app->requestedTab = initialTab;
    app->terrainWorkspace = initialTab == 1;
    const std::string file = initialFile.empty() ? "navigation-scene.json" : initialFile;
    std::memcpy(app->filePath.data(), file.data(), std::min(file.size(), app->filePath.size() - 1));
    app->camera.frame(app->document.geometryBounds());
    app->terrainCamera.frame(app->document.geometryBounds());
    if (initialFile.empty())
        app->rebuild();
    else
        app->open(initialFile);
}
void prepareInitialRun() {
    if (initialReady || app->job.active())
        return;
    if (!app->error.empty() && !app->runner.reportCurrent(app->document)) {
        initialReady = true;
        if (!capturePath.empty()) {
            std::cerr << app->error << '\n';
            std::_Exit(EXIT_FAILURE);
        }
        return;
    }
    if (!initialExecution && runRequested)
        initialExecution.emplace(static_cast<std::size_t>(simulationSteps));
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(8);
    bool complete = !initialExecution;
    while (initialExecution && std::chrono::steady_clock::now() < deadline) {
        if (!initialExecution->advance(app->runner, app->document)) {
            complete = true;
            break;
        }
        if (app->runner.trafficBusy())
            break;
    }
    if (!complete)
        return;
    if (!reportPath.empty()) {
        try {
            bts_editor::saveRunReport(
                app->document, app->runner, bts_editor::pathFromUtf8(reportPath), true);
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            std::_Exit(EXIT_FAILURE);
        }
    }
    initialReady = true;
    if (seekStep >= 0) {
        const auto& frames = app->runner.timeline().frames();
        const auto selected = std::lower_bound(
            frames.begin(), frames.end(), seekStep, [](const auto& frame, int step) {
                return frame.step < static_cast<std::size_t>(step);
            });
        if (selected == frames.end() || selected->step != static_cast<std::size_t>(seekStep))
            app->error = "Image demandee absente de l'historique";
        else {
            app->timelineIndex = static_cast<int>(selected - frames.begin());
            app->requestedTab = 0;
            app->terrainWorkspace = false;
        }
    }
    if (!capturePath.empty() && !app->error.empty() && app->error != app->runner.report().error) {
        std::cerr << app->error << '\n';
        std::_Exit(EXIT_FAILURE);
    }
}
void frame() {
    simgui_frame_desc_t gui{};
    gui.width = sapp_width();
    gui.height = sapp_height();
    gui.delta_time = sapp_frame_duration();
    gui.dpi_scale = sapp_dpi_scale();
    simgui_new_frame(gui);
    app->pollJob();
    prepareInitialRun();
    if (frameCount == 2 && initialInspector != bts_editor::EditTarget::none) {
        app->popup = initialInspector;
        app->selection = initialInspector;
        initialInspector = bts_editor::EditTarget::none;
    }
    bts_editor::drawPanels(*app);
    if (app->replaying) {
        app->replayAccumulator += std::min(sapp_frame_duration(), .1) * app->speed;
        const int last = static_cast<int>(app->runner.timeline().frames().size()) - 1;
        while (app->replayAccumulator >= bts_editor::Runner::timeStep
               && app->timelineIndex < last) {
            ++app->timelineIndex;
            app->replayAccumulator -= bts_editor::Runner::timeStep;
        }
        if (app->timelineIndex >= last)
            app->replaying = false;
    }
    if (app->runner.intentBusy()) {
        app->accumulator = 0;
        if (!app->runner.step(app->document)
            || (app->pauseOnFailure && app->runner.report().failed()))
            app->playing = false;
    } else if (app->playing && !app->job.active() && initialReady) {
        app->accumulator += std::min(sapp_frame_duration(), .1) * app->speed;
        int steps = 0;
        while (app->accumulator >= bts_editor::Runner::timeStep && steps++ < 8) {
            if (!app->runner.step(app->document)) {
                app->playing = false;
                break;
            }
            if (app->pauseOnFailure && app->runner.report().failed()) {
                app->playing = false;
                break;
            }
            if (app->runner.intentBusy()) {
                app->accumulator = 0;
                break;
            }
            app->accumulator -= bts_editor::Runner::timeStep;
        }
        app->accumulator =
            std::min(app->accumulator, static_cast<double>(bts_editor::Runner::timeStep) * 8);
    }
    sg_pass pass{};
    pass.swapchain = sglue_swapchain();
    pass.action.colors[0].load_action = SG_LOADACTION_CLEAR;
    pass.action.colors[0].clear_value = {.045F, .06F, .085F, 1};
    sg_begin_pass(pass);
    simgui_render();
    sg_end_pass();
    if (initialReady)
        ++frameCount;
    if (!capturePath.empty() && frameCount == 5) {
        if (seekStep >= 0
            && (!app->timelineFrame()
                || app->timelineFrame()->step != static_cast<std::size_t>(seekStep))) {
            std::cerr << "La capture ne montre pas l'image demandee\n";
            std::_Exit(EXIT_FAILURE);
        }
        if (!bts_editor::captureFrame(capturePath)) {
            std::cerr << "Capture impossible\n";
            std::_Exit(EXIT_FAILURE);
        }
        sapp_request_quit();
    }
    sg_commit();
}
void cleanup() {
    app.reset();
    simgui_shutdown();
    sg_shutdown();
}
void event(const sapp_event* ev) {
    static_cast<void>(simgui_handle_event(ev));
    if (app && ev->type == SAPP_EVENTTYPE_FILES_DROPPED && sapp_get_num_dropped_files() > 0)
        app->open(sapp_get_dropped_file_path(0));
}
} // namespace
sapp_desc sokol_main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--capture" && i + 1 < argc)
            capturePath = argv[++i];
        else if (std::string(argv[i]) == "--report" && i + 1 < argc)
            reportPath = argv[++i];
        else if ((std::string(argv[i]) == "--steps" || std::string(argv[i]) == "--seek")
                 && i + 1 < argc) {
            const bool seeking = std::string(argv[i]) == "--seek";
            if (!seeking)
                runRequested = true;
            const std::string value = argv[++i];
            auto& count = seeking ? seekStep : simulationSteps;
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), count);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || count < 0
                || count > 100'000) {
                std::cerr << "--steps / --seek attend un entier entre 0 et 100000\n";
                std::_Exit(EXIT_FAILURE);
            }
        } else if (std::string(argv[i]) == "--view" && i + 1 < argc) {
            const std::string view = argv[++i];
            if (view != "terrain" && view != "navigation")
                std::_Exit(EXIT_FAILURE);
            initialTab = view == "terrain" ? 1 : 0;
        } else if (std::string(argv[i]) == "--inspect" && i + 1 < argc) {
            const std::string inspector = argv[++i];
            if (inspector != "agent" && inspector != "object")
                std::_Exit(EXIT_FAILURE);
            initialInspector = inspector == "agent" ? bts_editor::EditTarget::agent
                                                    : bts_editor::EditTarget::object;
        } else if (std::string(argv[i]).starts_with("--") || !initialFile.empty()) {
            std::cerr << "Usage: beyond-the-stars.editor [scene.json|terrain.obj] "
                         "[--capture image.ppm] [--steps 0..100000] [--view terrain|navigation] "
                         "[--inspect agent|object] [--seek image] [--report rapport.json]\n";
            std::_Exit(EXIT_FAILURE);
        } else
            initialFile = argv[i];
    }
    sapp_desc appDescriptor{};
    appDescriptor.init_cb = initialize;
    appDescriptor.frame_cb = frame;
    appDescriptor.cleanup_cb = cleanup;
    appDescriptor.event_cb = event;
    appDescriptor.width = 1600;
    appDescriptor.height = 1000;
    appDescriptor.sample_count = 4;
    appDescriptor.window_title = "BeyondTheStars | Navigation Studio";
    appDescriptor.enable_clipboard = true;
    appDescriptor.enable_dragndrop = true;
    appDescriptor.logger.func = slog_func;
    return appDescriptor;
}
