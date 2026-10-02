#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <imgui.h>

#include <rgn_editor/application.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/timeline/run_timeline.h>

namespace rgn_editor {
namespace {
void history(Application& app) {
    const auto& frames = app.runner.timeline().frames();
    if (!app.runner.current(app.document) || frames.empty()) {
        ImGui::TextDisabled("Aucun enregistrement");
        return;
    }
    const int last = static_cast<int>(frames.size()) - 1;
    int cursor = app.timelineIndex < 0 ? last : std::min(app.timelineIndex, last);
    const auto seek = [&](int index) {
        app.playing = false;
        app.replaying = false;
        app.accumulator = 0;
        app.replayAccumulator = 0;
        app.timelineIndex = std::clamp(index, 0, last);
        app.requestedTab = 0;
    };
    if (ImGui::Button("|<"))
        seek(0);
    ImGui::SameLine();
    if (ImGui::Button("< Pas"))
        seek(cursor - 1);
    ImGui::SameLine();
    if (ImGui::Button(app.replaying ? "Pause replay" : "Lire historique")) {
        app.playing = false;
        app.timelineIndex = cursor == last ? 0 : cursor;
        app.replaying = !app.replaying;
        app.requestedTab = 0;
    }
    ImGui::SameLine();
    if (ImGui::Button("Pas >"))
        seek(cursor + 1);
    ImGui::SameLine();
    if (ImGui::Button("Retour au direct")) {
        app.timelineIndex = -1;
        app.replaying = false;
    }
    ImGui::SameLine();
    ImGui::Text("%.2f / %.2f s | %s",
                frames[static_cast<std::size_t>(cursor)].seconds,
                frames.back().seconds,
                app.timelineIndex < 0 ? "Direct" : "Historique");
    ImGui::SetNextItemWidth(-1);
    if (ImGui::SliderInt("##time", &cursor, 0, last, "Image %d"))
        seek(cursor);
    const auto origin = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    auto* draw = ImGui::GetWindowDrawList();
    const double from = frames.front().seconds, duration = frames.back().seconds - from;
    draw->AddRectFilled(origin, {origin.x + width, origin.y + 36}, IM_COL32(28, 62, 69, 255), 3);
    for (int tick = 0; tick <= 10; ++tick) {
        const float x = origin.x + width * static_cast<float>(tick) / 10;
        draw->AddLine({x, origin.y}, {x, origin.y + 8}, IM_COL32(135, 175, 183, 255));
        std::array<char, 32> label{};
        std::snprintf(label.data(), label.size(), "%.1fs", from + duration * tick / 10);
        const float textWidth = ImGui::CalcTextSize(label.data()).x;
        draw->AddText(
            {std::clamp(x - textWidth * .5F, origin.x, origin.x + std::max(0.F, width - textWidth)),
             origin.y + 12},
            IM_COL32(175, 195, 205, 255),
            label.data());
    }
    const auto& reports = app.runner.report().agents;
    for (const auto& report : reports) {
        if (!report.failure || duration <= 0)
            continue;
        const auto& failure = *report.failure;
        if (failure.seconds < from || failure.seconds > frames.back().seconds)
            continue;
        const float x = origin.x + width * static_cast<float>((failure.seconds - from) / duration);
        draw->AddLine({x, origin.y}, {x, origin.y + 26}, IM_COL32(255, 95, 75, 255), 3);
    }
    const float playhead =
        origin.x + width * static_cast<float>(cursor) / static_cast<float>(std::max(1, last));
    draw->AddLine({playhead, origin.y}, {playhead, origin.y + 36}, IM_COL32(245, 220, 125, 255), 2);
    ImGui::InvisibleButton("##track", {width, 36});
    if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const float fraction =
            std::clamp((ImGui::GetIO().MousePos.x - origin.x) / std::max(1.F, width), 0.F, 1.F);
        seek(static_cast<int>(fraction * static_cast<float>(last)));
    }
    ImGui::TextWrapped("Bande : historique | Jaune : image affichee | Rouge : echec");
    for (std::size_t i = 0; i < reports.size(); ++i) {
        if (!reports[i].failure)
            continue;
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::SmallButton("Aller a l'echec")) {
            const auto found = std::lower_bound(
                frames.begin(),
                frames.end(),
                reports[i].failure->seconds,
                [](const auto& frame, double time) { return frame.seconds < time; });
            seek(static_cast<int>(found - frames.begin()));
            app.document.view.selectedActor = static_cast<int>(i);
        }
        ImGui::SameLine();
        ImGui::Text("Agent %zu : %s", i + 1, reports[i].failure->explanation.c_str());
        ImGui::PopID();
    }
    if (app.runner.timeline().truncated())
        ImGui::TextWrapped(
            "Historique limite : seules les images retenues restent accessibles (5 min / 64 Mio).");
}
} // namespace
void drawTimeline(Application& app) {
    ImGui::Begin("Chronologie");
    drawRunnerControls(app);
    if (ImGui::BeginTabBar("##runner")) {
        if (ImGui::BeginTabItem("Timeline")) {
            history(app);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Bilan")) {
            drawRunnerReport(app);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Dynamique")) {
            for (std::size_t i = 0; i < app.document.actors.size(); ++i) {
                const auto* frame = app.actorDynamics(i);
                if (!frame)
                    continue;
                const auto& m = frame->motion;
                const auto& c = frame->control;
                ImGui::Text("%s | %.2f m/s | %zu evaluations",
                            app.document.actors[i].name.c_str(),
                            m.state.linearVelocity.length(),
                            frame->modelSteps);
                ImGui::Text("Gaz %.2f | Frein %.2f | Direction %.2f | Portance %.2f",
                            c.throttle,
                            c.brake,
                            c.steering,
                            c.lift);
                ImGui::Text("Tangage %.2f | Lacet %.2f | Roulis %.2f", c.pitch, c.yaw, c.roll);
                ImGui::Text("Adherence %.2f | Basculement %.2f | Decrochage %s",
                            m.tractionUsage,
                            m.rolloverRisk,
                            m.stalled ? "oui" : "non");
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Mesures")) {
            drawRunnerMetrics(app);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}
} // namespace rgn_editor
