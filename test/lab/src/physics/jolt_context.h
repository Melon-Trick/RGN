#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/test_runtime/jolt_runtime.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "step_preparation.h"

// Jolt's prelude precedes every narrower Jolt header.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::physics_detail {
namespace object_layers {
constexpr JPH::ObjectLayer stationary = 0;
constexpr JPH::ObjectLayer moving = 1;
constexpr JPH::ObjectLayer count = 2;
} // namespace object_layers

namespace broad_phase_layers {
constexpr JPH::BroadPhaseLayer stationary{0};
constexpr JPH::BroadPhaseLayer moving{1};
constexpr JPH::uint count = 2;
} // namespace broad_phase_layers

class BroadPhaseLayerMap final : public JPH::BroadPhaseLayerInterface {
public:
    BroadPhaseLayerMap() {
        mapping_[object_layers::stationary] = broad_phase_layers::stationary;
        mapping_[object_layers::moving] = broad_phase_layers::moving;
    }

    [[nodiscard]] JPH::uint GetNumBroadPhaseLayers() const override {
        return broad_phase_layers::count;
    }

    [[nodiscard]] JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override {
        JPH_ASSERT(layer < object_layers::count);
        if (layer >= object_layers::count)
            return broad_phase_layers::stationary;
        return mapping_[layer];
    }

private:
    JPH::BroadPhaseLayer mapping_[object_layers::count];
};

class ObjectPairFilter final : public JPH::ObjectLayerPairFilter {
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer first,
                                     JPH::ObjectLayer second) const override {
        if (first == object_layers::stationary) {
            return second == object_layers::moving;
        }
        return first == object_layers::moving;
    }
};

class ObjectBroadPhaseFilter final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer objectLayer,
                                     JPH::BroadPhaseLayer broadPhaseLayer) const override {
        if (objectLayer == object_layers::stationary) {
            return broadPhaseLayer == broad_phase_layers::moving;
        }
        return objectLayer == object_layers::moving;
    }
};

// Immutable initialized source captured before backend bodies are published.
// No live Scenario/height sampler is reread during a step.
struct InitializedPhysicsInputs {
    Terrain terrain;
    AgentSettings agent;
    ObstacleSettings obstacle;
    Vec3 gravity;
};

// The existing Jolt state/resource owner, private to Lab's physics composition.
// Implements PhysicsContext without another PIMPL, allocation or body authority.
// All access is serialized; copies/moves are forbidden because the contact
// listener, body IDs, shapes, jobs and allocator belong to this exact instance.
// Runtime registration is acquired first and released last. Existing settings
// and resource limits are preserved; they do not budget a future second context.
struct JoltPhysicsContext final : JPH::ContactListener {
    static constexpr std::uint64_t agentTag = 1;
    static constexpr std::uint64_t obstacleTag = 2;

    // Declared first, released last: physics, bodies, shapes, jobs and allocator
    // must all be destroyed before registration is eligible for teardown.
    test_runtime::JoltRuntimeLease runtime;
    std::optional<InitializedPhysicsInputs> inputs;
    BroadPhaseLayerMap broadPhaseLayerMap;
    ObjectPairFilter objectPairFilter;
    ObjectBroadPhaseFilter objectBroadPhaseFilter;
    std::unique_ptr<JPH::TempAllocatorImpl> allocator;
    std::unique_ptr<JPH::JobSystemThreadPool> jobs;
    JPH::PhysicsSystem physics;
    JPH::BodyID terrainBody;
    JPH::BodyID agentBody;
    JPH::BodyID obstacleBody;
    PhysicsState state;
    std::atomic_size_t obstacleContacts;
    std::atomic_size_t terrainContacts;
    std::string error;
    bool initialized{};

    JoltPhysicsContext() = default;
    ~JoltPhysicsContext() override;
    JoltPhysicsContext(const JoltPhysicsContext&) = delete;
    JoltPhysicsContext& operator=(const JoltPhysicsContext&) = delete;
    JoltPhysicsContext(JoltPhysicsContext&&) = delete;
    JoltPhysicsContext& operator=(JoltPhysicsContext&&) = delete;

    [[nodiscard]] bool prepare(const Terrain& terrain, const Scenario& scenario, Vec3 start);
    [[nodiscard]] bool allowSleeping(bool allowed);
    [[nodiscard]] std::optional<PhysicsActuationObservation> actuationObservation() const;
    [[nodiscard]] PhysicsTerrainContactObservation
    terrainContact(const PhysicsTerrainContactQuery& query) const;
    [[nodiscard]] PhysicsStepPreparation prepareStep(const PhysicsActuationObservation& observed,
                                                     Vec3 desiredVelocity,
                                                     float simulationTime,
                                                     float deltaTime) const;
    [[nodiscard]] PhysicsStepResult applyStep(const PreparedPhysicsStep& command);
    [[nodiscard]] PhysicsState readObservation() const;
    void observe();
    void clearBodies();
    void OnContactAdded(const JPH::Body& first,
                        const JPH::Body& second,
                        const JPH::ContactManifold&,
                        JPH::ContactSettings&) override;
};
} // namespace rgn::test_lab::physics_detail
