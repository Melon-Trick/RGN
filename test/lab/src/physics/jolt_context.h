#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/test_runtime/jolt_runtime.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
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

namespace rgn::test_lab {
class PhysicsWorld;
}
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

class PhysicsBranchWork;
class JoltPhysicsBranch;
struct JoltPhysicsContextTestAccess;
struct PhysicsSourceIdentity;
// Pins only an identity, never the context/backend. A replacement at a reused
// address cannot match this stamp. Revision is owned by the serialized context.
struct PhysicsSourceStamp {
    std::shared_ptr<const PhysicsSourceIdentity> identity;
    std::uint64_t revision{};
};
struct JoltPhysicsContext;
enum class PhysicsWorkerPreparationFailure {
    workLimit,
    invalidSource,
    unsupportedParallelism,
    invalidAdmission
};
class PhysicsWorkerPreparationError final : public std::runtime_error {
public:
    explicit PhysicsWorkerPreparationError(PhysicsWorkerPreparationFailure reason)
        : std::runtime_error("physical worker preparation refused"), cause(reason) {}
    PhysicsWorkerPreparationFailure cause;
};
struct PhysicsWorkerRequirements {
    std::size_t bytes;
    std::size_t threads;
};
// Quote the initialized source's real arena and fixed C++ backend objects.
// Includes its identity object; shared_ptr control-block/allocator overhead,
// dynamic Jolt pools, pinned geometry, thread stacks and RSS
// are excluded. Required worker count may reduce source concurrency down to zero
// (caller-only execution), never silently clamp or exceed its supported profile.
[[nodiscard]] PhysicsWorkerRequirements joltWorkerRequirements(const JoltPhysicsContext& source,
                                                               std::size_t workerThreads);
// One charged construction attempt before validation/admission. Reserve bytes,
// instance and spawned-thread slots before constructing the backend. Returns an
// owned empty worker, sharing immutable inputs,never a new copy of the geometry.
// Failure/exception releases real storage only,not this cumulative work credit.
[[nodiscard]] std::unique_ptr<JoltPhysicsContext>
prepareJoltWorker(const JoltPhysicsContext& source,
                  const IPhysicsWorkerAdmission& budget,
                  PhysicsBranchWork& work,
                  std::size_t workerThreads);

// The existing Jolt state/resource owner, private to Lab's physics composition.
// Implements PhysicsContext without another PIMPL or body authority. One small
// shared identity allocation belongs to each context; stamps retain only this
// token, not the backend. Worker quotes include the token object; its shared_ptr
// control block remains explicitly excluded allocator overhead.
// All access is serialized; copies/moves are forbidden because the contact
// listener, body IDs, shapes, jobs and allocator belong to this exact instance.
// Every owned backend/configuration mutation invalidates its source version
// before writes; only const observation values escape production. Shared shapes,
// materials and filters retain their existing immutable/no-extension contract.
// Runtime registration is acquired first and released last. Existing settings
// and resource limits are preserved; they do not budget a future second context.
struct JoltPhysicsContext final : JPH::ContactListener {
    static constexpr std::uint64_t agentTag = 1;
    static constexpr std::uint64_t obstacleTag = 2;

    // Declared first, released last: physics, bodies, shapes, jobs and allocator
    // must all be destroyed before registration is eligible for teardown.
private:
    test_runtime::JoltRuntimeLease runtime;
    // Released only after bodies/physics/jobs/arena and their joins are complete;
    // the runtime lease above outlives everything. Empty for legacy host sources.
    std::optional<PhysicsWorkerLease> workerResources_;
    struct ResourceProfile {
        std::size_t arenaBytes;
        std::uint32_t maximumBodies, maximumBodyPairs, maximumContactConstraints;
    };
    ResourceProfile resourceProfile_{};
    std::shared_ptr<const PhysicsSourceIdentity> sourceIdentity_;
    std::uint64_t sourceRevision_{};
    // Backend/configuration/roles have no mutable consumer access. The branch
    // is a composing owner; the test-only friend scopes deliberate mutations.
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

public:
    PhysicsState state;

private:
    std::atomic_size_t obstacleContacts;
    std::atomic_size_t terrainContacts;

public:
    std::string error;
    bool initialized{};

    JoltPhysicsContext();
    ~JoltPhysicsContext() override;
    JoltPhysicsContext(const JoltPhysicsContext&) = delete;
    JoltPhysicsContext& operator=(const JoltPhysicsContext&) = delete;
    JoltPhysicsContext(JoltPhysicsContext&&) = delete;
    JoltPhysicsContext& operator=(JoltPhysicsContext&&) = delete;
    [[nodiscard]] bool admittedWorker() const noexcept {
        return workerResources_ && workerResources_->valid();
    }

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

private:
    // O(1) own work/storage; no serialization, allocation or callbacks. Saturate
    // instead of wrapping: exhausted versions never certify a fresh source.
    // No source mutation is permitted between validation and host publication.
    void invalidateSource() noexcept;
    [[nodiscard]] PhysicsSourceStamp sourceStamp() const;
    [[nodiscard]] bool currentSource(const PhysicsSourceStamp&) const noexcept;
    explicit JoltPhysicsContext(PhysicsWorkerLease);
    void initializeBackend(const ResourceProfile&, int workerThreads);
    friend class JoltPhysicsBranch;
    friend class ::rgn::test_lab::PhysicsWorld;
    friend struct JoltPhysicsContextTestAccess;
    friend PhysicsWorkerRequirements joltWorkerRequirements(const JoltPhysicsContext&, std::size_t);
    friend std::unique_ptr<JoltPhysicsContext> prepareJoltWorker(const JoltPhysicsContext&,
                                                                 const IPhysicsWorkerAdmission&,
                                                                 PhysicsBranchWork&,
                                                                 std::size_t);
};
} // namespace rgn::test_lab::physics_detail
