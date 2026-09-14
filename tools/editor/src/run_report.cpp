#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <utility>

#include <bts_editor/body_audit.h>
#include <bts_editor/run_report.h>
#include <bts_editor/runner.h>
#include <bts_editor/scene_json.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

namespace bts_editor {
const char* verdictName(RunVerdict verdict) {
    switch (verdict) {
        case RunVerdict::empty:
            return "not_applicable";
        case RunVerdict::running:
            return "running";
        case RunVerdict::succeeded:
            return "succeeded";
        case RunVerdict::failed:
            return "failed";
        case RunVerdict::incomplete:
            return "incomplete";
    }
    return "incomplete";
}
const char* verdictLabel(RunVerdict verdict) {
    switch (verdict) {
        case RunVerdict::empty:
            return "Aucun trajet";
        case RunVerdict::running:
            return "En cours";
        case RunVerdict::succeeded:
            return "Arrivee reussie";
        case RunVerdict::failed:
            return "Echec";
        case RunVerdict::incomplete:
            return "Incomplet";
    }
    return "Incomplet";
}
RunVerdict RunReport::navigation() const {
    if (!error.empty())
        return RunVerdict::failed;
    bool any = false, pending = false;
    for (const auto& actor : agents) {
        if (actor.navigation == RunVerdict::failed)
            return RunVerdict::failed;
        any |= actor.navigation != RunVerdict::empty;
        pending |= actor.navigation == RunVerdict::running;
    }
    return !any      ? RunVerdict::empty
           : pending ? (stopped ? RunVerdict::incomplete : RunVerdict::running)
                     : RunVerdict::succeeded;
}
bool RunReport::failed() const {
    return navigation() == RunVerdict::failed
           || std::any_of(agents.begin(), agents.end(), [](const auto& actor) {
                  return actor.failure.has_value();
              });
}
void saveRunReport(const Document& document,
                   const Runner& runner,
                   const std::filesystem::path& path) {
    if (!runner.reportCurrent(document))
        throw std::runtime_error("Reconstruire avant d'exporter : la scene a change");
    const auto& report = runner.report();
    nlohmann::json data{
        {"report_schema", 1},
        {"scene", documentJson(document)},
        {"verdict", report.failed() ? "failed" : "unverified"},
        {"navigation", verdictName(report.navigation())},
        {"physics", "not_simulated"},
        {"motion_model", "kinematic_with_ballistic_and_guided_actions"},
        {"coverage",
         {"native_controller",
          "native_avoidance",
          "navigation_support",
          "jolt_source_mesh_sweep",
          "jolt_relative_actor_sweep"}},
        {"not_validated", {"rigid_body_dynamics", "contact_response", "ground_support_force"}},
        {"collision_engine", "Jolt 5.5.0"},
        {"contact_tolerance_m", BodyAudit::penetrationTolerance},
        {"time_step_s", Runner::timeStep},
        {"steps", report.steps},
        {"simulation_s", runner.seconds},
        {"build_ms", runner.buildMs},
        {"last_step_ms", runner.stepMs},
        {"last_audit_ms", report.auditMs},
        {"error", report.error},
        {"agents", nlohmann::json::array()}};
    for (std::size_t i = 0; i < report.agents.size(); ++i) {
        const auto& actor = report.agents[i];
        const auto& state = runner.actors()[i];
        nlohmann::json item{
            {"index", i},
            {"name", document.actors[i].name},
            {"navigation", verdictName(actor.navigation)},
            {"body",
             actor.bodyFailed   ? "failed"
             : actor.bodyChecks ? "checked_samples"
                                : "not_checked"},
            {"body_checks", actor.bodyChecks},
            {"distance_m", actor.distance},
            {"maximum_speed_m_s", actor.maximumSpeed},
            {"maximum_acceleration_m_s2", actor.maximumAcceleration},
            {"completed_legs", state.completedLegs},
            {"completed_cycles", state.completedCycles},
            {"completed_actions",
             state.previousActions + (state.actions ? state.actions->completedActions() : 0)},
            {"query_ms", state.queryMs},
            {"first_failure", nullptr},
            {"trail", nlohmann::json::array()}};
        for (const auto point : state.trail)
            item["trail"].push_back({point.x, point.y, point.z});
        item["route"] = nlohmann::json::array();
        for (const auto& point : state.route.path.points)
            item["route"].push_back({point.position.x, point.position.y, point.position.z});
        item["action_guides"] = nlohmann::json::array();
        if (state.actions)
            for (const auto& guide : state.actions->guides()) {
                auto points = nlohmann::json::array();
                for (const auto point : guide)
                    points.push_back({point.x, point.y, point.z});
                item["action_guides"].push_back(std::move(points));
            }
        if (actor.failure) {
            const auto& failure = *actor.failure;
            item["first_failure"] = {
                {"code", failure.code},
                {"explanation", failure.explanation},
                {"step", failure.step},
                {"seconds", failure.seconds},
                {"position", {failure.position.x, failure.position.y, failure.position.z}},
                {"penetration_m", failure.penetration}};
        }
        data["agents"].push_back(std::move(item));
    }
    writeJson(data, path);
}
} // namespace bts_editor
