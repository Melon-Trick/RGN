#pragma once
#include <cmath>
#include <cstddef>
#include <iostream>
#include <stdexcept>

#include <bts_editor/scene/document.h>
#include <bts_editor/runner.h>
namespace bts_editor::moving_formation_test {
using namespace beyond_the_stars;
inline void require(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}
inline double norm(Vec3 value) {
    return std::hypot(
        static_cast<double>(value.x), static_cast<double>(value.y), static_cast<double>(value.z));
}
// Fixed Recast Dungeon room selected in the retained exploratory evidence. A regression
// must fail here rather than searching for another room which happens to pass.
inline constexpr Vec3 roomCenter{-.11521593481302261F, -19.79127311706543F, 10.197295188903809F};
inline constexpr std::size_t memoryLimit = 64 * 1024 * 1024;
inline constexpr float twoMemberSpacing = 1.8F;
inline constexpr float geometryTolerance = .0001F;
inline Document
twoMemberDocument(const Document& world, Vec3 center, bool volume, bool reverse, bool edited) {
    auto document = world;
    document.actors.assign(2, ActorDefinition{});
    document.voxelSize = .3F;
    document.retainedRoutingBudgetBytes = memoryLimit;
    document.ground.agentRadius = .15F;
    document.ground.agentHeight = .3F;
    document.ground.cellSize = .1F;
    document.ground.cellHeight = .05F;
    const auto captureBounds = Aabb{center + Vec3{-6, -6, -2}, center + Vec3{6, 6, 5}};
    if (volume)
        document.importedBounds = captureBounds;
    else
        document.importedBounds.reset();
    document.formation.enabled = false;
    document.reservationsEnabled = false;
    const float sign = reverse ? -1.F : 1.F;
    if (volume)
        center.z += 1.2F;
    for (std::size_t i = 0; i < 2; ++i) {
        auto& actor = document.actors[i];
        actor.start = center + Vec3{-4 * sign, i ? .9F : -.9F, 0};
        actor.goal = center + Vec3{4 * sign, i ? .9F : -.9F, 0};
        actor.profile.radius = .15F;
        actor.profile.height = .3F;
        actor.profile.maximumSpeed = i ? 1.5F : 2.5F;
        if (volume) {
            actor.navigationDomain = navigation_domains::volume;
            actor.profile.domains = {navigation_domains::volume};
        }
    }
    if (edited) {
        // Two real edits in the imported world bound a physical bottleneck. All original
        // Recast triangles remain present; the edit is saved with the replayable scene.
        document.addBox(center + Vec3{0, 2, 1}, {1, 2.4F, 2});
        document.addBox(center + Vec3{0, -2, 1}, {1, 2.4F, 2});
    }
    if (volume)
        document.importedBounds = captureBounds;
    else
        document.importedBounds.reset();
    return document;
}
inline bool prepareTwoMembers(
    Document& document, Runner& runner, bool reverse, bool edited, bool curved = false) {
    Runner seed;
    if (!seed.rebuild(document) || seed.report().failed()) {
        std::cerr << "SEED edited=" << edited << " reverse=" << reverse << " " << seed.message
                  << "\n";
        return false;
    }
    for (std::size_t i = 0; i < 2; ++i)
        document.actors[i].start = seed.actors()[i].position;
    auto center = (document.actors[0].start + document.actors[1].start) * .5F;
    center.x += reverse ? -4.F : 4.F;
    const float sign = reverse ? -1.F : 1.F;
    auto& program = document.formation;
    program.enabled = program.moving = true;
    program.settings.layout(NavigationFormationShape::line).separation(twoMemberSpacing);
    program.motion
        .behavior(edited ? NavigationMovingFormationMode::adaptive
                         : NavigationMovingFormationMode::rigid)
        .probe(3, .01F)
        .anticipation(2)
        .retiming(12, .65F)
        .checks(1000000)
        .frames(1024);
    program.guide.clear();
    for (float x : {-4.F, -3.F, -2.F, -1.F, 0.F, 1.F, 2.F, 3.F, 4.F}) {
        NavigationTransform frame;
        frame.translation =
            center + Vec3{x * sign, edited && !curved ? 0.F : .3F * (1 - x * x / 16), 0};
        frame.forward = {1, 0, 0}; // Frame orientation is independent of travel direction.
        program.guide.push_back(frame);
    }
    document.reservationsEnabled = true;
    document.reservationRecovery.steps(60000).points(250000).hold(1).delay(false);
    ++document.revision;
    return runner.rebuild(document) && !runner.report().failed()
           && runner.movingFormationResult.status == PathStatus::success;
}
} // namespace bts_editor::moving_formation_test
