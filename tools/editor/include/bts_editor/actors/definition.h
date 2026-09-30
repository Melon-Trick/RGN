#pragma once
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <string>

#include <bts_editor/actors/body.h>
#include <bts_editor/actors/capabilities.h>
#include <bts_editor/actors/dynamics.h>
#include <bts_editor/actors/behavior/behavior.h>

namespace bts_editor {
using beyond_the_stars::Vec3;
struct ActorDefinition {
    beyond_the_stars::NavigationIncrementalSettings incremental;
    bool incrementalFlow{};
    beyond_the_stars::NavigationTrafficSettings traffic;
    /// Requested locomotion for this program; profile.domains independently grants permission.
    beyond_the_stars::NavDomain navigationDomain{beyond_the_stars::navigation_domains::ground};
    AgentCapabilities capabilities;
    ActorDynamics dynamics;
    BodyKind body{BodyKind::capsule};
    Behavior behavior;
    std::string name{"Acteur"};
    Vec3 start{-12, -12, 1};
    Vec3 goal{12, 12, 1};
    beyond_the_stars::NavigationAgentProfile profile;
    beyond_the_stars::MovementControllerSettings controller;
    beyond_the_stars::QueryOptions query;
    ActorDefinition() {
        query.postProcessing.corridor(4096);
        profile.radius = .4F;
        profile.maximumSpeed = 3;
    }
    bool enabled{true};
};
} // namespace bts_editor
