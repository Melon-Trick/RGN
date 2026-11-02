#pragma once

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
    static const JPH::PhysicsSystem& backend(const JoltPhysicsContext& context) {
        return context.scene.physics;
    }
    static const InitializedPhysicsInputs& inputs(const JoltPhysicsContext& context) {
        return *context.scene.inputs;
    }
    static JPH::BodyID agent(const JoltPhysicsContext& context) {
        return context.agentBody;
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
        static_assert(std::is_void_v<std::invoke_result_t<Mutation, InitializedPhysicsInputs&>>);
        context.invalidateSource();
        std::forward<Mutation>(mutation)(*context.scene.inputs);
    }
    static void exhaustVersion(JoltPhysicsContext& context) {
        context.scene.sourceRevision_ = std::numeric_limits<std::uint64_t>::max();
    }
};
} // namespace rgn::test_lab::physics_detail
