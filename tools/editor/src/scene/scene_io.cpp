#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/test_lab/scenario.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include <bts_editor/actors/serialization/actor_codec.h>
#include <bts_editor/document.h>
#include <bts_editor/framework/io/json_file.h>
#include <bts_editor/scene/scene_json.h>
#include <bts_editor/scene_object.h>
#include <bts_editor/view/layer_catalog.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "../../../scene/obj_mesh.h"
#include "../serialization/avoidance_intents_json.h"
#include "../serialization/avoidance_motion_json.h"
#include "../serialization/formation_json.h" // IWYU pragma: keep -- ADL formation program codec.
#include "../serialization/reservation_cbs_json.h"
#include "../serialization/reservation_route_catalog_json.h"
#include "../serialization/scene_vector.h"
#include "../serialization/settings_json.h" // IWYU pragma: keep -- ADL serializers for native policy values.

namespace bts_editor {
namespace {
using Json = nlohmann::json;
} // namespace
Document loadDocument(const std::filesystem::path& path) {
    if (std::filesystem::file_size(path) > 256ULL * 1024ULL * 1024ULL)
        throw std::runtime_error("Fichier au-dela du budget de 256 Mio");
    Document result;
    const auto name = path.stem().u8string();
    result.name.assign(name.begin(), name.end());
    if (path.extension() == ".obj") {
        auto mesh = bts_scene::readObj(path);
        result.replaceGeometry(std::move(mesh.triangles));
        const auto box = result.bounds();
        result.actors.front().start = box.min + box.size() * .25F;
        result.actors.front().goal = box.min + box.size() * .75F;
        return result;
    }
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Lecture impossible");
    auto data = Json::parse(input);
    if (data.contains("report_schema")) {
        if (data.at("report_schema") != 1)
            throw std::runtime_error("Version de rapport inconnue");
        auto scene = data.at("scene");
        data = std::move(scene);
    }
    if (!data.contains("editor_schema")) {
        const auto scenario = beyond_the_stars::test_lab::loadScenario(path);
        if (!scenario)
            throw std::runtime_error(scenario.error);
        result.procedural = scenario.scenario;
        result.generate();
        result.name = scenario.scenario.name;
        result.actors.front().start = scenario.scenario.agent.start;
        result.actors.front().goal = scenario.scenario.agent.goal;
        result.actors.front().profile.radius = scenario.scenario.agent.radius;
        result.actors.front().profile.maximumSpeed = scenario.scenario.agent.maximumSpeed;
        return result;
    }
    if (data.at("editor_schema") != 1 && data.at("editor_schema") != 2
        && data.at("editor_schema") != 3)
        throw std::runtime_error("Version de scene inconnue");
    std::vector<Triangle> triangles;
    const auto& geometry = data.at("triangles");
    if (geometry.empty() || geometry.size() > 2'000'000)
        throw std::runtime_error("Budget de triangles depasse");
    triangles.reserve(geometry.size());
    for (const auto& t : geometry) {
        if (t.size() != 3)
            throw std::runtime_error("Triangle invalide");
        triangles.push_back({sceneVector(t.at(0)), sceneVector(t.at(1)), sceneVector(t.at(2))});
    }
    std::vector<SceneObject> objects;
    if (data.contains("objects")) {
        if (!data.at("objects").is_array() || data.at("objects").size() > 4096)
            throw std::runtime_error("Budget objets depasse");
        for (const auto& item : data.at("objects")) {
            SceneObject object;
            object.kind = static_cast<ObjectKind>(item.at("kind").get<int>());
            object.name = item.at("name").get<std::string>();
            object.transform = item.at("transform").get<Matrix>();
            object.segments = item.at("segments").get<int>();
            object.enabled = item.at("enabled").get<bool>();
            object.traversal = static_cast<ObjectTraversal>(
                item.value("traversal", object.kind == ObjectKind::ladder ? 2 : 0));
            if (item.contains("traversal_entry"))
                object.traversalEntry = sceneVector(item.at("traversal_entry"));
            if (item.contains("traversal_exit"))
                object.traversalExit = sceneVector(item.at("traversal_exit"));
            objects.push_back(std::move(object));
        }
    }
    result.setScene(std::move(triangles), std::move(objects));
    result.name = data.value("name", result.name);
    if (data.contains("procedural")) {
        const auto& terrain = data.at("procedural");
        result.procedural.terrain.resolution = terrain.at("resolution").get<std::size_t>();
        result.procedural.terrain.amplitude = terrain.at("amplitude").get<float>();
        result.procedural.terrain.cellSize = terrain.at("cell_size").get<float>();
        result.procedural.terrain.baseHeight = terrain.value("base_height", 0.F);
        result.procedural.terrain.frequency = terrain.value("frequency", .055F);
        result.procedural.terrain.octaves = terrain.value("octaves", std::size_t{4});
        result.procedural.terrain.persistence = terrain.value("persistence", .5F);
        result.procedural.seed = terrain.value("seed", std::uint64_t{42});
        if (!result.procedural.terrain.valid())
            throw std::runtime_error("Parametres de relief invalides");
    }
    result.voxelSize = data.value("voxel_size", 1.F);
    const auto routingBudget = data.value("retained_routing_budget_bytes", Json(std::size_t{}));
    if (!routingBudget.is_number_unsigned()
        || routingBudget.get<std::uint64_t>() > std::numeric_limits<std::size_t>::max())
        throw std::runtime_error("Budget des champs invalide");
    result.retainedRoutingBudgetBytes = routingBudget.get<std::size_t>();
    if (data.contains("avoidance_motion"))
        readAvoidanceMotion(data.at("avoidance_motion"), result.avoidanceMotion);
    if (data.contains("avoidance_intents"))
        readAvoidanceIntents(data.at("avoidance_intents"), result.avoidanceIntents);
    if (data.contains("formation"))
        data.at("formation").get_to(result.formation);
    if (data.contains("reservations")) {
        const auto& reservations = data.at("reservations");
        readReservationCbsJson(reservations, result.reservationRecovery);
        if (reservations.contains("route_catalog"))
            readReservationRouteCatalogJson(reservations.at("route_catalog"),
                                            result.reservationRouteCatalogEnabled,
                                            result.reservationRouteCatalog);
        result.reservationsEnabled = reservations.value("enabled", false);
        result.reservationAutomaticRecovery = reservations.value("automatic_recovery", true);
        result.reservationBrakeOnConflict = reservations.value("brake_on_conflict", true);
        result.reservationRecovery.braking = reservations.value("recovery_braking", false);
        result.reservationRecovery.delayDeparture =
            reservations.value("delay_departure", result.reservationRecovery.delayDeparture);
        result.reservationRecovery.maximumPriorityOrders = reservations.value(
            "maximum_priority_orders", result.reservationRecovery.maximumPriorityOrders);
        result.reservationRecovery.maximumAgents =
            reservations.value("maximum_agents", result.reservationRecovery.maximumAgents);
        result.reservationRecovery.maximumPoints =
            reservations.value("maximum_points", result.reservationRecovery.maximumPoints);
        result.reservationRecovery.trackingMargin =
            reservations.value("tracking_margin", result.reservationRecovery.trackingMargin);
        result.reservationDelaySteps =
            reservations.value("maximum_delay_steps", result.reservationDelaySteps);
        result.reservationRecovery.maximumSteps =
            reservations.value("maximum_steps", result.reservationRecovery.maximumSteps);
        result.reservationRecovery.goalHoldSeconds =
            reservations.value("goal_hold_seconds", result.reservationRecovery.goalHoldSeconds);
        if (!result.reservationRecovery.valid()
            || result.reservationDelaySteps == std::numeric_limits<std::size_t>::max())
            throw std::runtime_error("Configuration de reservations invalide");
    }
    if (data.contains("traffic")) {
        const auto& traffic = data.at("traffic");
        result.trafficEnabled = traffic.value("enabled", false);
        if (traffic.contains("group_routing"))
            result.groupTraffic =
                traffic.at("group_routing").get<beyond_the_stars::NavigationTrafficSettings>();
        if (!result.groupTraffic.valid())
            throw std::runtime_error("Configuration de trafic collectif invalide");
        result.trafficPadding = traffic.value("padding", 1.F);
        result.trafficPressure = traffic.value("pressure", 2.F);
        result.trafficInterval = traffic.value("interval_seconds", .25);
        if (traffic.contains("settings"))
            result.trafficSettings =
                traffic.at("settings").get<beyond_the_stars::NavigationCongestionSettings>();
        if (!result.trafficSettings.valid()
            || result.trafficSettings.scope != beyond_the_stars::CongestionScope::world
            || !std::isfinite(result.trafficPadding) || result.trafficPadding < 0
            || !std::isfinite(result.trafficPressure) || result.trafficPressure < 0
            || !std::isfinite(result.trafficInterval) || result.trafficInterval <= 0)
            throw std::runtime_error("Configuration de trafic invalide");
    }
    const bool legacyFlight = data.at("editor_schema") != 3 && !data.value("ground_mode", true);
    result.ground.cellSize = data.value("cell_size", .3F);
    result.ground.cellHeight = data.value("cell_height", .2F);
    result.ground.maximumGeneratedLinks = data.value("maximum_links", std::size_t{});
    if (data.contains("ground"))
        result.ground = data.at("ground").get<beyond_the_stars::GroundBuildSettings>();
    if (!data.contains("ground") || !data.at("ground").contains("maximumInspectionCells"))
        result.ground.maximumInspectionCells = 100'000;
    if (data.contains("inspection")) {
        const auto& capture = data.at("inspection");
        result.inspection.maximumPrimitives = capture.at("maximum_primitives").get<std::size_t>();
        result.inspection.maximumWorkItems = capture.at("maximum_work_items").get<std::size_t>();
        result.inspection.maximumScratchBytes =
            capture.at("maximum_scratch_bytes").get<std::size_t>();
    }
    if (data.contains("bounds")) {
        result.importedBounds =
            Aabb{sceneVector(data.at("bounds").at(0)), sceneVector(data.at("bounds").at(1))};
        if (!result.importedBounds->valid())
            throw std::runtime_error("Bornes invalides");
    }
    if (!result.ground.valid() || !std::isfinite(result.voxelSize) || result.voxelSize <= 0)
        throw std::runtime_error("Resolution invalide");
    result.actors.clear();
    if (data.at("actors").size() > 128)
        throw std::runtime_error("Maximum 128 acteurs");
    for (const auto& a : data.at("actors")) {
        result.actors.push_back(actorFromJson(a, legacyFlight));
    }
    if (data.contains("layers")) {
        for (std::size_t i = 0; i < layerDefinitions.size(); ++i)
            result.view.visible[i] =
                data.at("layers").value(layerDefinitions[i].name, result.view.visible[i]);
    }
    result.view.selectedActorOnly = data.value("selected_actor_only", true);
    result.view.maximumFlowArrows = std::clamp(data.value("maximum_flow_arrows", 256), 16, 4096);
    return result;
}
Json documentJson(const Document& document) {
    Json data = {{"editor_schema", 3},
                 {"name", document.name},
                 {"voxel_size", document.voxelSize},
                 {"cell_size", document.ground.cellSize},
                 {"cell_height", document.ground.cellHeight},
                 {"maximum_links", document.ground.maximumGeneratedLinks}};
    data["ground"] = document.ground;
    data["formation"] = document.formation;
    data["avoidance_motion"] = avoidanceMotionJson(document.avoidanceMotion);
    data["avoidance_intents"] = avoidanceIntentsJson(document.avoidanceIntents);
    data["traffic"] = {{"enabled", document.trafficEnabled},
                       {"group_routing", document.groupTraffic},
                       {"padding", document.trafficPadding},
                       {"pressure", document.trafficPressure},
                       {"interval_seconds", document.trafficInterval},
                       {"settings", document.trafficSettings}};
    data["reservations"] = {
        {"enabled", document.reservationsEnabled},
        {"tracking_margin", document.reservationRecovery.trackingMargin},
        {"delay_departure", document.reservationRecovery.delayDeparture},
        {"maximum_priority_orders", document.reservationRecovery.maximumPriorityOrders},
        {"automatic_recovery", document.reservationAutomaticRecovery},
        {"brake_on_conflict", document.reservationBrakeOnConflict},
        {"recovery_braking", document.reservationRecovery.braking},
        {"maximum_agents", document.reservationRecovery.maximumAgents},
        {"maximum_points", document.reservationRecovery.maximumPoints},
        {"maximum_delay_steps", document.reservationDelaySteps},
        {"maximum_steps", document.reservationRecovery.maximumSteps},
        {"goal_hold_seconds", document.reservationRecovery.goalHoldSeconds}};
    data["reservations"].update(reservationCbsJson(document.reservationRecovery));
    data["reservations"]["route_catalog"] = reservationRouteCatalogJson(
        document.reservationRouteCatalogEnabled, document.reservationRouteCatalog);
    data["inspection"] = {{"maximum_primitives", document.inspection.maximumPrimitives},
                          {"maximum_work_items", document.inspection.maximumWorkItems},
                          {"maximum_scratch_bytes", document.inspection.maximumScratchBytes}};
    data["retained_routing_budget_bytes"] = document.retainedRoutingBudgetBytes;
    data["procedural"] = {{"resolution", document.procedural.terrain.resolution},
                          {"amplitude", document.procedural.terrain.amplitude},
                          {"cell_size", document.procedural.terrain.cellSize},
                          {"base_height", document.procedural.terrain.baseHeight},
                          {"frequency", document.procedural.terrain.frequency},
                          {"octaves", document.procedural.terrain.octaves},
                          {"persistence", document.procedural.terrain.persistence},
                          {"seed", document.procedural.seed}};
    if (document.importedBounds)
        data["bounds"] = {sceneVector(document.importedBounds->min),
                          sceneVector(document.importedBounds->max)};
    data["triangles"] = Json::array();
    for (const auto& t : document.baseGeometry())
        data["triangles"].push_back({sceneVector(t.a), sceneVector(t.b), sceneVector(t.c)});
    data["objects"] = Json::array();
    for (const auto& object : document.objects())
        data["objects"].push_back({{"kind", static_cast<int>(object.kind)},
                                   {"name", object.name},
                                   {"transform", object.transform},
                                   {"segments", object.segments},
                                   {"enabled", object.enabled},
                                   {"traversal", static_cast<int>(object.traversal)},
                                   {"traversal_entry", sceneVector(object.traversalEntry)},
                                   {"traversal_exit", sceneVector(object.traversalExit)}});
    data["actors"] = actorDefinitionsJson(document.actors);
    for (std::size_t i = 0; i < layerDefinitions.size(); ++i)
        data["layers"][layerDefinitions[i].name] = document.view.visible[i];
    data["selected_actor_only"] = document.view.selectedActorOnly;
    data["maximum_flow_arrows"] = document.view.maximumFlowArrows;
    return data;
}
void saveDocument(const Document& document, const std::filesystem::path& path) {
    writeJson(documentJson(document), path);
}
} // namespace bts_editor
