// Original RGN lifecycle adapter; see modules/LICENSE.
#include "window.h"
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <imgui.h>
#include <limits>
#include <sokol_app.h>
#include <sokol_gfx.h>
#include <sokol_glue.h>
#include <sokol_log.h>
#include <util/sokol_imgui.h>

namespace rgn::studio {
namespace {
struct WindowState {
    const Settings& settings;
    IStudioView& view;
    const std::function<void(double)>& update;
    const std::function<void()>& terminal;
    std::uint64_t frames{};
    bool graphics{};
    bool gui{};
    bool failed{};
    bool ending{};
    bool reported{};
    std::string error;
    void fail(const char* message) noexcept {
        failed = true;
        ending = true;
        std::fprintf(stderr, "%s\n", message);
        sapp_request_quit();
    }
    void initialize() {
        sg_desc graphicsSettings{};
        graphicsSettings.environment = sglue_environment();
        graphicsSettings.logger.func = slog_func;
        sg_setup(graphicsSettings);
        graphics = sg_isvalid();
        if (!graphics) {
            fail("Initialisation graphique impossible");
            return;
        }
        simgui_desc_t guiSettings{};
        guiSettings.no_default_font = true;
        guiSettings.ini_filename = nullptr;
        guiSettings.logger.func = slog_func;
        simgui_setup(guiSettings);
        gui = true;
        auto& io = ImGui::GetIO();
        io.Fonts->AddFontDefaultVector();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        ImGui::GetStyle().FontSizeBase = settings.fontSize;
        view.initializeGraphics();
    }
    void frame() {
        // A quit request is asynchronous: Sokol can call frame again before
        // cleanup. Once ending, never draw or publish another capture.
        if (ending || !gui)
            return;
        simgui_frame_desc_t descriptor{};
        descriptor.width = sapp_width();
        descriptor.height = sapp_height();
        descriptor.delta_time = sapp_frame_duration();
        descriptor.dpi_scale = sapp_dpi_scale();
        update(descriptor.delta_time);
        simgui_new_frame(descriptor);
        const auto command =
            view.draw({descriptor.width, descriptor.height, frames, descriptor.delta_time});
        sg_pass pass{};
        pass.swapchain = sglue_swapchain();
        pass.action.colors[0].load_action = SG_LOADACTION_CLEAR;
        sg_begin_pass(pass);
        simgui_render();
        sg_end_pass();
        if (frames == std::numeric_limits<std::uint64_t>::max()) {
            fail("Compteur d'images epuise");
        } else {
            ++frames;
            if (settings.maximumFrames && frames >= settings.maximumFrames) {
                ending = true;
                if (!settings.capturePath.empty() && !captureFrame(settings, error))
                    fail(error.c_str());
                sapp_request_quit();
            }
        }
        if (command == ViewCommand::close) {
            ending = true;
            sapp_request_quit();
        }
        sg_commit();
    }
    void cleanup() noexcept {
        // Sokol does not promise a return from sapp_run on every platform.
        // Publish terminal observations once BEFORE backend destruction, under
        // this same owner. O(1) state; callback/stream costs are additional.
        if (!reported) {
            reported = true;
            try {
                std::printf("RGN Studio: frames=%llu\n", static_cast<unsigned long long>(frames));
                terminal();
                if (std::fflush(stdout) != 0 || std::ferror(stdout))
                    throw std::runtime_error("Sortie terminale Studio impossible");
            } catch (const std::exception& exception) {
                failed = true;
                std::fprintf(stderr, "%s\n", exception.what());
            } catch (...) {
                failed = true;
                std::fprintf(stderr, "Observation terminale Studio impossible\n");
            }
        }
        view.releaseGraphics();
        if (gui) {
            simgui_shutdown();
            gui = false;
        }
        if (graphics) {
            sg_shutdown();
            graphics = false;
        }
    }
};
template <void (WindowState::*Operation)()>
void invoke(void* data) noexcept {
    auto& owner = *static_cast<WindowState*>(data);
    try {
        (owner.*Operation)();
    } catch (const std::exception& exception) {
        owner.fail(exception.what());
    } catch (...) {
        owner.fail("Erreur inconnue du Studio");
    }
}
} // namespace
int runDesktop(const Settings& settings,
               IStudioView& view,
               const std::function<void(double)>& update,
               const std::function<void()>& terminal) {
    if (!settings.valid())
        return 1;
    WindowState owner{settings, view, update, terminal};
    sapp_desc descriptor{};
    descriptor.user_data = &owner;
    descriptor.init_userdata_cb = invoke<&WindowState::initialize>;
    descriptor.frame_userdata_cb = invoke<&WindowState::frame>;
    descriptor.cleanup_userdata_cb = [](void* data) { static_cast<WindowState*>(data)->cleanup(); };
    descriptor.event_userdata_cb = [](const sapp_event* event, void* data) {
        if (static_cast<WindowState*>(data)->gui)
            static_cast<void>(simgui_handle_event(event));
    };
    descriptor.width = settings.width;
    descriptor.height = settings.height;
    descriptor.window_title = "RGN | Navigation Studio";
    descriptor.logger.func = slog_func;
    sapp_run(&descriptor);
    if (owner.failed)
        return 1;
    return 0;
}
} // namespace rgn::studio
