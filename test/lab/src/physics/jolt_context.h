#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/test_runtime/jolt_runtime.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>

#include "context.h"
#include "jolt_scene_capture.h"
#include "observation/cohort.h"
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
#include <Jolt/Physics/EPhysicsUpdateError.h>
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
// Immutable scene environment, independent of the controlled body's settings.
struct InitializedPhysicsEnvironment {
    Terrain terrain;
    ObstacleSettings obstacle;
    Vec3 gravity;
};
// Compact OWNED capture format. Keep the flat field order to preserve bounded
// branch storage; this is not the live scene/body ownership representation.
struct InitializedPhysicsInputs {
    Terrain terrain;
    AgentSettings agent;
    ObstacleSettings obstacle;
    Vec3 gravity;
};

class PhysicsBranchWork;
class JoltPhysicsBranch;
struct JoltPhysicsContextTestAccess;
struct JoltBodyObservationBinding;
struct JoltPhysicsContext;
// Caller-owned force prepared from this scene's serialized body observation.
// BodyID is an opaque value in that scene/generation, not a retained body borrow
// or permission. Extras are distinct dynamic bodies, excluding the legacy roles;
// their forces use the primary command's SAME interval and source operation.
struct PreparedJoltBodyForce {
    JPH::BodyID body;
    Vec3 force;
    bool activate;
};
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
    struct ResourceProfile {
        std::size_t arenaBytes;
        std::uint32_t maximumBodies, maximumBodyPairs, maximumContactConstraints;
    };
    // Embedded scene-resource/source owner; no extra allocation or PIMPL.
    // Runtime registration above outlives this owner. The Context still owns
    // body roles, observations and contact listener; they may not outlive it.
    // Retained initialized inputs describe the current legacy one-agent scene;
    // Extra-body commands borrow explicit user bindings for one serialized step;
    // no additional body registry or retained per-body settings are introduced.
    // Stable/nonmovable: filters, jobs, allocator and solver refer to each other.
    struct Scene final {
        Scene();
        explicit Scene(PhysicsWorkerLease);
        ~Scene() = default;
        Scene(const Scene&) = delete;
        Scene& operator=(const Scene&) = delete;
        Scene(Scene&&) = delete;
        Scene& operator=(Scene&&) = delete;
        void initialize(const ResourceProfile&, int workerThreads, JPH::ContactListener&);
        void invalidate() noexcept;
        [[nodiscard]] PhysicsSourceStamp sourceStamp() const noexcept;
        [[nodiscard]] bool currentSource(const PhysicsSourceStamp&) const noexcept;
        [[nodiscard]] JPH::EPhysicsUpdateError advance(float interval);
        [[nodiscard]] bool admittedWorker() const noexcept {
            return workerResources_ && workerResources_->valid();
        }
        // Declared first/released last, after solver/jobs/arena destruction.
        std::optional<PhysicsWorkerLease> workerResources_;
        ResourceProfile resourceProfile_{};
        std::shared_ptr<const PhysicsSourceIdentity> sourceIdentity_;
        std::uint64_t sourceRevision_{};
        // Backend/configuration/roles have no mutable consumer access. The branch
        // is a composing owner; the test-only friend scopes deliberate mutations.
        std::optional<InitializedPhysicsEnvironment> environment;
        BroadPhaseLayerMap broadPhaseLayerMap;
        ObjectPairFilter objectPairFilter;
        ObjectBroadPhaseFilter objectBroadPhaseFilter;
        std::unique_ptr<JPH::TempAllocatorImpl> allocator;
        std::unique_ptr<JPH::JobSystemThreadPool> jobs;
        JPH::PhysicsSystem physics;
    } scene;
    // Binding of the legacy controlled body to its environment roles. This
    // owns settings/handles/contact facts, never the solver or an extra body.
    // Settings are assigned from admitted inputs before the Context is initialized.
    // Compact fixed storage: settings + three role IDs before atomic counters;
    // no allocation, geometry copy or body-count/CPU improvement is claimed.
    struct BodyBindings final {
        AgentSettings settings;
        JPH::BodyID terrainBody;
        JPH::BodyID agentBody;
        JPH::BodyID obstacleBody;
        std::atomic_size_t obstacleContacts;
        std::atomic_size_t terrainContacts;
        [[nodiscard]] PhysicsState observe(const JPH::PhysicsSystem&) const;
        void contact(const JPH::Body&, const JPH::Body&);
    } body;

public:
    PhysicsState state;

    std::string error;
    bool initialized{};

    JoltPhysicsContext();
    ~JoltPhysicsContext() override;
    JoltPhysicsContext(const JoltPhysicsContext&) = delete;
    JoltPhysicsContext& operator=(const JoltPhysicsContext&) = delete;
    JoltPhysicsContext(JoltPhysicsContext&&) = delete;
    JoltPhysicsContext& operator=(JoltPhysicsContext&&) = delete;
    [[nodiscard]] bool admittedWorker() const noexcept {
        return scene.admittedWorker();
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
    // Same scene authority and completion owner as the ordinary overload.
    // Caller admits all commands/bindings/source/permission before entry and
    // excludes mutation/reentry through return. Stage extras, then the primary
    // obstacle/agent, then ONE update. No rollback, grant or body borrow escapes.
    [[nodiscard]] PhysicsStepResult applyStep(const PreparedPhysicsStep&,
                                              std::span<const PreparedJoltBodyForce> extras);
    [[nodiscard]] std::optional<PhysicsActuationObservation>
    actuationObservation(const JoltBodyObservationBinding&) const;
    // Internal scene-capture port, not a World capability or execution grant.
    // Caller owns the complete unique request set, admitted storage/work and an
    // independently prepared compatible worker; no backend/body borrow escapes.
    [[nodiscard]] std::array<JPH::BodyID, 3> sceneBodyRoles() const noexcept;
    [[nodiscard]] JoltSceneCaptureResult
    captureScene(const JoltPhysicsContext& worker,
                 std::span<const JoltBodyCaptureRequest> requests,
                 std::span<CapturedJoltBody> records,
                 std::span<std::byte> payload) const;
    // The same static binding contract used by the individual branch. Callback
    // access is confined to binding/listener and sidecar restoration; no reentry,
    // source mutation or navigation. The owner invalidates before any worker
    // write, including refusal/throw. Partial effects require the caller's
    // poisoned phase; neither a live-source grant nor rollback is promised.
    template <JoltSceneReplayBinding Binding>
    [[nodiscard]] JoltSceneReplayStatus restoreScene(Binding& binding,
                                                     std::span<const std::byte> bytes) {
        invalidateSource();
        return restoreCapturedJoltScene(scene.physics, binding, bytes);
    }
    // Captured worker only, under its serialized restore protocol. Preserve the
    // second historical invalidation before reinstalling roles and sidecars.
    void restoreSceneObservation(const std::array<JPH::BodyID, 3>&, const PhysicsState&);
    // Listener (if nonnull) and distinct created IDs belong to this worker.
    // Remove the listener before bodies, then clear roles/observations. Runtime,
    // geometry and worker leases remain with the Context until its destruction.
    void releaseSceneBodies(std::span<const JPH::BodyID>, JPH::PhysicsStepListener* listener);
    // Ordered value observation only, under the same serialized body-ID lifetime
    // contract as capture. No mutation, allocation, temporal renewal or grant.
    template <std::size_t N>
    [[nodiscard]] PhysicsCohortFrame<N> sceneFrame(const std::array<JPH::BodyID, N>& ids) const {
        PhysicsCohortFrame<N> frame;
        readSceneFrame(ids, frame.positions, frame.velocities, frame.active, frame.contacts);
        frame.primary = state;
        return frame;
    }
    [[nodiscard]] PhysicsState readObservation() const;
    void observe();
    void clearBodies();
    void OnContactAdded(const JPH::Body& first,
                        const JPH::Body& second,
                        const JPH::ContactManifold&,
                        JPH::ContactSettings&) override;

    // O(1) owned read-set facts, no backend borrow, allocation or callbacks.
    // Querying a stamp never grants publication or refreshes an older stamp.
    [[nodiscard]] PhysicsSourceStamp sourceStamp() const noexcept;
    [[nodiscard]] bool currentSource(const PhysicsSourceStamp&) const noexcept;

private:
    // Saturate instead of wrapping: exhausted versions never certify a fresh
    // source. No mutation is permitted between validation and host publication.
    void invalidateSource() noexcept;
    void readSceneFrame(std::span<const JPH::BodyID>,
                        std::span<Vec3> positions,
                        std::span<Vec3> velocities,
                        std::span<bool> active,
                        std::span<bool> contacts) const;
    explicit JoltPhysicsContext(PhysicsWorkerLease);
    void initializeBackend(const ResourceProfile&, int workerThreads);
    // Unpublished or already-invalidated owner only. No new validity/grant.
    void installInputs(const Terrain&, const AgentSettings&, const ObstacleSettings&, Vec3);
    [[nodiscard]] InitializedPhysicsInputs snapshotInputs() const;
    // Restore owned observation sidecars after the caller invalidated and
    // restored this same backend. No new source identity, grant or physical step.
    void restoreCapturedObservation(const PhysicsState&);
    struct SceneStepBackend;
    friend class JoltPhysicsBranch;
    friend class ::rgn::test_lab::PhysicsWorld;
    friend struct JoltPhysicsContextTestAccess;
    friend struct JoltCohortObservationSource;
    friend PhysicsWorkerRequirements joltWorkerRequirements(const JoltPhysicsContext&, std::size_t);
    friend std::unique_ptr<JoltPhysicsContext> prepareJoltWorker(const JoltPhysicsContext&,
                                                                 const IPhysicsWorkerAdmission&,
                                                                 PhysicsBranchWork&,
                                                                 std::size_t);
};
} // namespace rgn::test_lab::physics_detail
