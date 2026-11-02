#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

#include "../../src/physics/jolt_context.h"

namespace rgn::test_lab::physics_detail {
// Test-only view/mutation adapter. Production consumers have no raw backend
// access. Edits are synchronous, serialized and void: no backend/body/input
// borrow may escape the callback. Invalidate before invocation, also on throw.
struct JoltPhysicsContextTestAccess {
    // Mutable refs preserve in-place edits before a throw; no staged-copy commit.
    struct MutableInputs {
        Terrain& terrain;
        AgentSettings& agent;
        ObstacleSettings& obstacle;
        Vec3& gravity;
    };
    static const JPH::PhysicsSystem& backend(const JoltPhysicsContext& context) {
        return context.scene.physics;
    }
    static InitializedPhysicsInputs inputs(const JoltPhysicsContext& context) {
        return context.snapshotInputs();
    }
    static JPH::BodyID agent(const JoltPhysicsContext& context) {
        return context.body.agentBody;
    }
    static std::array<JPH::BodyID, 3> roles(const JoltPhysicsContext& context) {
        return {context.body.terrainBody, context.body.agentBody, context.body.obstacleBody};
    }
    static void installCapturedRoles(JoltPhysicsContext& context,
                                     const std::array<JPH::BodyID, 3>& ids,
                                     const PhysicsState& state) {
        context.invalidateSource();
        context.body.terrainBody = ids[0];
        context.body.agentBody = ids[1];
        context.body.obstacleBody = ids[2];
        context.restoreCapturedObservation(state);
    }
    static std::size_t arena(const JoltPhysicsContext& context) {
        return context.scene.allocator->GetSize();
    }
    static int concurrency(const JoltPhysicsContext& context) {
        return context.scene.jobs->GetMaxConcurrency();
    }
    template <class Mutation>
    static void editBackend(JoltPhysicsContext& context, Mutation&& mutation) {
        static_assert(std::is_void_v<std::invoke_result_t<Mutation, JPH::PhysicsSystem&>>);
        context.invalidateSource();
        std::forward<Mutation>(mutation)(context.scene.physics);
    }
    template <class Mutation>
    static void editInputs(JoltPhysicsContext& context, Mutation&& mutation) {
        static_assert(std::is_void_v<std::invoke_result_t<Mutation, MutableInputs&>>);
        context.invalidateSource();
        auto& environment = *context.scene.environment;
        MutableInputs selected{
            environment.terrain, context.body.settings, environment.obstacle, environment.gravity};
        std::forward<Mutation>(mutation)(selected);
    }
    static void exhaustVersion(JoltPhysicsContext& context) {
        context.scene.sourceRevision_ = std::numeric_limits<std::uint64_t>::max();
    }
};
} // namespace rgn::test_lab::physics_detail
