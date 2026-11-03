#include <rgn/navigation/foundation/navigation_domain.h>

#include <cmath>
#include <stdexcept>
#include <vector>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/serialization/actor_codec.h>

#include "../../serialization/action_settings_json.h" // IWYU pragma: keep -- ADL action policy.
#include "../../serialization/dynamics_json.h"        // IWYU pragma: keep -- ADL dynamics codec.
#include "../../serialization/keys/actor_keys.h"
#include "../../serialization/scene_vector.h"
#include "../../serialization/settings_json.h" // IWYU pragma: keep -- ADL policies.

namespace rgn_editor {
namespace actor_fields = rgn_editor::serialization_keys::actor;
} // namespace rgn_editor

namespace rgn_editor {
namespace {
void readPlacement(const Json& a, ActorDefinition& actor) {
    actor.name = a.value(actor_fields::name, actor.name);
    actor.start = sceneVector(a.at(actor_fields::start));
    actor.goal = sceneVector(a.at(actor_fields::goal));
    actor.profile.radius = a.value(actor_fields::radius, .4F);
    actor.profile.maximumSpeed = a.value(actor_fields::speed, 3.F);
    actor.enabled = a.value(actor_fields::enabled, true);
    actor.body = static_cast<BodyKind>(a.value(actor_fields::body, 0));
    if (actor.body != BodyKind::capsule && actor.body != BodyKind::box)
        throw std::runtime_error("Corps inconnu");
}
void readProgram(const Json& a, ActorDefinition& actor) {
    if (a.contains(actor_fields::behavior)) {
        const auto& behavior = a.at(actor_fields::behavior);
        actor.behavior.kind = static_cast<BehaviorKind>(behavior.at(actor_fields::kind).get<int>());
        actor.behavior.center = sceneVector(behavior.at(actor_fields::center));
        actor.behavior.radius = behavior.at(actor_fields::radius).get<float>();
        actor.behavior.pauseSeconds = behavior.at(actor_fields::pause_seconds).get<float>();
        actor.behavior.samples = behavior.at(actor_fields::samples).get<int>();
        actor.behavior.cycles = behavior.at(actor_fields::cycles).get<int>();
        actor.behavior.clockwise = behavior.at(actor_fields::clockwise).get<bool>();
        if (!behavior.at(actor_fields::points).is_array()
            || behavior.at(actor_fields::points).size() > 256)
            throw std::runtime_error("Budget points depasse");
        for (const auto& point : behavior.at(actor_fields::points))
            actor.behavior.points.push_back(sceneVector(point));
    }
    if (!actor.behavior.valid())
        throw std::runtime_error("Comportement invalide");
}
void readDomain(const Json& a, ActorDefinition& actor, bool legacyFlight) {
    if (a.contains(actor_fields::profile))
        actor.profile = a.at(actor_fields::profile).get<rgn::NavigationAgentProfile>();
    const auto domain =
        a.value(actor_fields::navigation_domain, legacyFlight ? "volume" : "ground");
    if (domain != "ground" && domain != "volume")
        throw std::runtime_error("Domaine de navigation inconnu");
    actor.navigationDomain =
        domain == "volume" ? rgn::navigation_domains::volume : rgn::navigation_domains::ground;
    // Old scenes selected flight globally and did not persist profile permissions.
    // An explicit allow-list always wins, including an empty one.
    if (legacyFlight
        && (!a.contains(actor_fields::profile)
            || !a.at(actor_fields::profile).contains(actor_fields::domains)))
        static_cast<void>(actor.profile.domains.allow(rgn::navigation_domains::volume));
}
void readCapabilities(const Json& a, ActorDefinition& actor) {
    if (a.contains(actor_fields::action_settings))
        actor.actionSettings = a.at(actor_fields::action_settings).get<ActorActionSettings>();
    if (a.contains(actor_fields::capabilities))
        actor.capabilities = a.at(actor_fields::capabilities).get<AgentCapabilities>();
    if (!actor.capabilities.valid())
        throw std::runtime_error("Capacites d'agent invalides");
    if (a.contains(actor_fields::dynamics))
        actor.dynamics = a.at(actor_fields::dynamics).get<ActorDynamics>();
}
void readRouting(const Json& a, ActorDefinition& actor) {
    if (a.contains(actor_fields::traffic_routing))
        actor.traffic = a.at(actor_fields::traffic_routing).get<rgn::NavigationTrafficSettings>();
    if (!actor.traffic.valid())
        throw std::runtime_error("Arbitrage de trafic invalide");
    if (a.contains(actor_fields::incremental))
        actor.incremental =
            a.at(actor_fields::incremental).get<rgn::NavigationIncrementalSettings>();
    actor.incrementalFlow = a.value(actor_fields::incrementalFlow, false);
    if (!actor.incremental.valid())
        throw std::runtime_error("Configuration incrementale invalide");
}
void readMotionPolicy(const Json& a, ActorDefinition& actor) {
    if (a.contains(actor_fields::controller))
        actor.controller = a.at(actor_fields::controller).get<rgn::MovementControllerSettings>();
    if (a.contains(actor_fields::query)) {
        auto query = a.at(actor_fields::query);
        if (!query.contains(actor_fields::postProcessing))
            query[actor_fields::postProcessing] = Json::object();
        if (!query.at(actor_fields::postProcessing).contains(actor_fields::maximumCorridorCells))
            query[actor_fields::postProcessing][actor_fields::maximumCorridorCells] =
                actor.query.postProcessing.maximumCorridorCells;
        actor.query = query.get<rgn::QueryOptions>();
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
        if (a.navigationDomain != rgn::navigation_domains::ground
            && a.navigationDomain != rgn::navigation_domains::volume)
            throw std::runtime_error("Domaine de navigation inconnu");
        data.push_back(
            {{actor_fields::name, a.name},
             {actor_fields::navigation_domain,
              a.navigationDomain == rgn::navigation_domains::volume ? "volume" : "ground"},
             {actor_fields::start, sceneVector(a.start)},
             {actor_fields::goal, sceneVector(a.goal)},
             {actor_fields::radius, a.profile.radius},
             {actor_fields::speed, a.profile.maximumSpeed},
             {actor_fields::enabled, a.enabled},
             {actor_fields::body, static_cast<int>(a.body)},
             {actor_fields::profile, a.profile},
             {actor_fields::capabilities, a.capabilities},
             {actor_fields::action_settings, a.actionSettings},
             {actor_fields::incremental, a.incremental},
             {actor_fields::incrementalFlow, a.incrementalFlow},
             {actor_fields::controller, a.controller},
             {actor_fields::traffic_routing, a.traffic},
             {actor_fields::dynamics, a.dynamics},
             {actor_fields::query, a.query}});
        const auto& behavior = a.behavior;
        if (!behavior.valid())
            throw std::runtime_error("Comportement invalide");
        auto& saved = data.back()[actor_fields::behavior];
        saved = {{actor_fields::kind, static_cast<int>(behavior.kind)},
                 {actor_fields::center, sceneVector(behavior.center)},
                 {actor_fields::radius, behavior.radius},
                 {actor_fields::pause_seconds, behavior.pauseSeconds},
                 {actor_fields::samples, behavior.samples},
                 {actor_fields::cycles, behavior.cycles},
                 {actor_fields::clockwise, behavior.clockwise},
                 {actor_fields::points, Json::array()}};
        for (const auto point : behavior.points)
            saved[actor_fields::points].push_back(sceneVector(point));
    }
    return data;
}
std::string actorConfiguration(const std::vector<ActorDefinition>& actors) {
    return actorDefinitionsJson(actors).dump();
}
} // namespace rgn_editor
