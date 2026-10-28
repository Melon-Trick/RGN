#pragma once
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <string>

#include <rgn_editor/actors/actions/settings.h>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/actors/capabilities.h>
#include <rgn_editor/actors/dynamics.h>

namespace rgn_editor {
using rgn::Vec3;
struct ActorDefinition {
    rgn::NavigationIncrementalSettings incremental;
    bool incrementalFlow{};
    rgn::NavigationTrafficSettings traffic;
    /// Requested locomotion for this program; profile.domains independently grants permission.
    rgn::NavDomain navigationDomain{rgn::navigation_domains::ground};
    AgentCapabilities capabilities;
    ActorActionSettings actionSettings;
    ActorDynamics dynamics;
    BodyKind body{BodyKind::capsule};
    Behavior behavior;
    std::string name{"Acteur"};
    Vec3 start{-12, -12, 1};
    Vec3 goal{12, 12, 1};
    rgn::NavigationAgentProfile profile;
    rgn::MovementControllerSettings controller;
    rgn::QueryOptions query;
    ActorDefinition() {
        query.postProcessing.corridor(4096);
        profile.radius = .4F;
        profile.maximumSpeed = 3;
    }
    bool enabled{true};
};
} // namespace rgn_editor
