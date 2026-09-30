#include <beyond_the_stars/navigation/foundation/navigation_domain.h>

#include <cmath>
#include <stdexcept>
#include <vector>

#include <bts_editor/actors/body.h>
#include <bts_editor/actors/definition.h>
#include <bts_editor/actors/serialization/actor_codec.h>
#include <bts_editor/actors/behavior/behavior.h>
#include <nlohmann/json.hpp>

#include "../../serialization/dynamics_json.h" // IWYU pragma: keep -- ADL dynamics codec.
#include "../../serialization/scene_vector.h"
#include "../../serialization/settings_json.h" // IWYU pragma: keep -- ADL policies.

namespace bts_editor {
namespace {
void readPlacement(const Json& a, ActorDefinition& actor) {
    actor.name = a.value("name", actor.name);
    actor.start = sceneVector(a.at("start"));
    actor.goal = sceneVector(a.at("goal"));
    actor.profile.radius = a.value("radius", .4F);
    actor.profile.maximumSpeed = a.value("speed", 3.F);
    actor.enabled = a.value("enabled", true);
    actor.body = static_cast<BodyKind>(a.value("body", 0));
    if (actor.body != BodyKind::capsule && actor.body != BodyKind::box)
        throw std::runtime_error("Corps inconnu");
}
void readProgram(const Json& a, ActorDefinition& actor) {
    if (a.contains("behavior")) {
        const auto& behavior = a.at("behavior");
        actor.behavior.kind = static_cast<BehaviorKind>(behavior.at("kind").get<int>());
        actor.behavior.center = sceneVector(behavior.at("center"));
        actor.behavior.radius = behavior.at("radius").get<float>();
        actor.behavior.pauseSeconds = behavior.at("pause_seconds").get<float>();
        actor.behavior.samples = behavior.at("samples").get<int>();
        actor.behavior.cycles = behavior.at("cycles").get<int>();
        actor.behavior.clockwise = behavior.at("clockwise").get<bool>();
        if (!behavior.at("points").is_array() || behavior.at("points").size() > 256)
            throw std::runtime_error("Budget points depasse");
        for (const auto& point : behavior.at("points"))
            actor.behavior.points.push_back(sceneVector(point));
    }
    if (!actor.behavior.valid())
        throw std::runtime_error("Comportement invalide");
}
void readDomain(const Json& a, ActorDefinition& actor, bool legacyFlight) {
    if (a.contains("profile"))
        actor.profile = a.at("profile").get<beyond_the_stars::NavigationAgentProfile>();
    const auto domain = a.value("navigation_domain", legacyFlight ? "volume" : "ground");
    if (domain != "ground" && domain != "volume")
        throw std::runtime_error("Domaine de navigation inconnu");
    actor.navigationDomain = domain == "volume" ? beyond_the_stars::navigation_domains::volume
                                                : beyond_the_stars::navigation_domains::ground;
    // Old scenes selected flight globally and did not persist profile permissions.
    // An explicit allow-list always wins, including an empty one.
    if (legacyFlight && (!a.contains("profile") || !a.at("profile").contains("domains")))
        static_cast<void>(
            actor.profile.domains.allow(beyond_the_stars::navigation_domains::volume));
}
void readCapabilities(const Json& a, ActorDefinition& actor) {
    if (a.contains("capabilities"))
        actor.capabilities = a.at("capabilities").get<AgentCapabilities>();
    if (!actor.capabilities.valid())
        throw std::runtime_error("Capacites d'agent invalides");
    if (a.contains("dynamics"))
        actor.dynamics = a.at("dynamics").get<ActorDynamics>();
}
void readRouting(const Json& a, ActorDefinition& actor) {
    if (a.contains("traffic_routing"))
        actor.traffic = a.at("traffic_routing").get<beyond_the_stars::NavigationTrafficSettings>();
    if (!actor.traffic.valid())
        throw std::runtime_error("Arbitrage de trafic invalide");
    if (a.contains("incremental"))
        actor.incremental =
            a.at("incremental").get<beyond_the_stars::NavigationIncrementalSettings>();
    actor.incrementalFlow = a.value("incrementalFlow", false);
    if (!actor.incremental.valid())
        throw std::runtime_error("Configuration incrementale invalide");
}
void readMotionPolicy(const Json& a, ActorDefinition& actor) {
    if (a.contains("controller"))
        actor.controller = a.at("controller").get<beyond_the_stars::MovementControllerSettings>();
    if (a.contains("query")) {
        auto query = a.at("query");
        if (!query.contains("postProcessing"))
            query["postProcessing"] = Json::object();
        if (!query.at("postProcessing").contains("maximumCorridorCells"))
            query["postProcessing"]["maximumCorridorCells"] =
                actor.query.postProcessing.maximumCorridorCells;
        actor.query = query.get<beyond_the_stars::QueryOptions>();
    }
    if (!actor.profile.valid() || !actor.controller.valid() || !actor.query.valid())
        throw std::runtime_error("Politique acteur invalide");
    if (!std::isfinite(actor.profile.radius) || actor.profile.radius <= 0
        || !std::isfinite(actor.profile.maximumSpeed) || actor.profile.maximumSpeed <= 0)
        throw std::runtime_error("Dimensions ou vitesse invalides");
}
} // namespace
ActorDefinition actorFromJson(const Json& a, bool legacyFlight) {
    ActorDefinition actor;
    readPlacement(a, actor);
    readProgram(a, actor);
    readDomain(a, actor, legacyFlight);
    readCapabilities(a, actor);
    readRouting(a, actor);
    readMotionPolicy(a, actor);
    return actor;
}
Json actorDefinitionsJson(const std::vector<ActorDefinition>& actors) {
    Json data = Json::array();
    for (const auto& a : actors) {
        if (a.navigationDomain != beyond_the_stars::navigation_domains::ground
            && a.navigationDomain != beyond_the_stars::navigation_domains::volume)
            throw std::runtime_error("Domaine de navigation inconnu");
        data.push_back(
            {{"name", a.name},
             {"navigation_domain",
              a.navigationDomain == beyond_the_stars::navigation_domains::volume ? "volume"
                                                                                 : "ground"},
             {"start", sceneVector(a.start)},
             {"goal", sceneVector(a.goal)},
             {"radius", a.profile.radius},
             {"speed", a.profile.maximumSpeed},
             {"enabled", a.enabled},
             {"body", static_cast<int>(a.body)},
             {"profile", a.profile},
             {"capabilities", a.capabilities},
             {"incremental", a.incremental},
             {"incrementalFlow", a.incrementalFlow},
             {"controller", a.controller},
             {"traffic_routing", a.traffic},
             {"dynamics", a.dynamics},
             {"query", a.query}});
        const auto& behavior = a.behavior;
        if (!behavior.valid())
            throw std::runtime_error("Comportement invalide");
        auto& saved = data.back()["behavior"];
        saved = {{"kind", static_cast<int>(behavior.kind)},
                 {"center", sceneVector(behavior.center)},
                 {"radius", behavior.radius},
                 {"pause_seconds", behavior.pauseSeconds},
                 {"samples", behavior.samples},
                 {"cycles", behavior.cycles},
                 {"clockwise", behavior.clockwise},
                 {"points", Json::array()}};
        for (const auto point : behavior.points)
            saved["points"].push_back(sceneVector(point));
    }
    return data;
}
std::string actorConfiguration(const std::vector<ActorDefinition>& actors) {
    return actorDefinitionsJson(actors).dump();
}
} // namespace bts_editor
