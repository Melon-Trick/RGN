#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/world/volume/volume.h>

#include <memory>
#include <utility>

#include "../world_inputs_contract.h"
#include "capture.h"
#include "native.h"

namespace rgn::test_lab::test::shared_scene {
// Fixture composition, not another provider implementation. Service retains the
// actual native provider and profile. The constant world-space body-center minus
// navigation-anchor offset is valid only for this upright, rotation-locked scene;
// it transforms positions, never velocities, support certificates or authority.
struct JourneyNavigation {
    std::shared_ptr<const INavigationProvider> provider;
    NavigationAgentProfile profile;
    Vec3 anchorOffset;
    NavigationMotionDriverSettings driver;
};
inline NavigationMotionDriverSettings journeyDriverSettings() {
    NavigationMotionDriverSettings result;
    // Explicit fixture configuration: the joined candidate is one immediate
    // physical interval, with one bounded native coordinate-search sweep.
    // No production default or cumulative work ceiling is increased.
    result.horizon = interval;
    result.predictionSteps = 1;
    result.sweeps = 1;
    return result;
}
inline JourneyNavigation volumeJourneyNavigation(float scale, const AgentSettings& body) {
    const float cell = scale / 4;
    const Vec3 origin{-32 * scale - cell / 2,
                      -32 * scale - cell / 2,
                      body.radius + body.halfHeight - 32 * scale - cell / 2};
    auto volume = Volume::empty({origin, origin + Vec3{64, 64, 64} * scale}, {cell}).volume;
    requireInputs(bool(volume), "original sparse Volume fixture source");
    return {std::make_shared<VolumeNavigationProvider>(std::move(volume)),
            nativeProfile(scale, body),
            {},
            journeyDriverSettings()};
}
inline JourneyNavigation
groundJourneyNavigation(float scale, const AgentSettings& body, const Terrain& terrain) {
    GroundBuildSettings settings;
    settings.cellSize = .25F * scale;
    settings.cellHeight = .05F * scale;
    settings.agentRadius = body.radius;
    settings.agentHeight = 2 * (body.radius + body.halfHeight);
    settings.minimumRegionSize = 1;
    settings.mergedRegionSize = 4;
    const Aabb bounds{Vec3{-4, -4, -2} * scale, Vec3{4, 4, 4} * scale};
    auto provider = std::make_shared<GroundNavigationProvider>();
    requireInputs(bool(provider->build(terrain.geometry(), bounds, settings)),
                  "Ground uses the same physical source triangles and explicit body settings");
    auto profile = nativeProfile(scale, body);
    profile.domains = NavigationDomainSet{navigation_domains::ground};
    profile.radius = body.radius;
    return {std::move(provider),
            profile,
            {0, 0, body.radius + body.halfHeight},
            journeyDriverSettings()};
}
} // namespace rgn::test_lab::test::shared_scene
