#pragma once
#include <rgn/motion/avoidance/local_avoidance.h>
#include <rgn/motion/avoidance/physical_avoidance.h>

#include <cstddef>
#include <optional>
#include <span>

#include <rgn_editor/actors/runtime/actor_state.h>

namespace rgn_editor {
enum class ActorSupportStatus {
    admitted,
    missingVelocity,
    outsideSupport
};
struct ActorSupportResult {
    ActorSupportStatus status;
    Vec3 next{};
};

struct ActorPoseCandidate {
    Vec3 position{}, velocity{};
};
/// Pure pose-source contract shared by certification and publication. Priority:
/// model proposal, complete authored motion, action position, physical solver state
/// (unreserved actors only), then reserved preference or solver velocity. No
/// missing velocity is invented. Callers supply observations from one serialized
/// frame and a positive finite timestep; this function does not certify geometry,
/// query a solver, change metadata, synchronize or apply terminal policies.
[[nodiscard]] std::optional<ActorPoseCandidate>
selectActorPose(const ActorState& actor,
                const std::optional<rgn::MovementState>& physical,
                const std::optional<Vec3>& solverVelocity,
                float timeStep) noexcept;

/// Serialized observation adapter for the same pose-source contract. Query
/// only the solver observations needed by the selected source; no invented
/// fallback velocity. The solver and input actors remain stable for the frame.
[[nodiscard]] std::optional<ActorPoseCandidate>
observeActorPose(const ActorState& actor,
                 const rgn::ILocalAvoidance& avoidance,
                 const rgn::IPhysicalAvoidance& physical,
                 float timeStep);

/// Caller-owned, fixed-size staging; no controller/action session is copied.
struct ActorMotionPublication {
    ActorPoseCandidate pose;
    Vec3 acceleration{}, forward{}, up{}, collisionCenter{};
    rgn::NavigationSupportState support{rgn::NavigationSupportState::unknown};
    std::optional<DynamicsFrame> dynamics;
    rgn::AgentId identity{};
    bool active{}, orient{}, appendTrail{};
};
enum class ActorPublicationStatus {
    success,
    invalidRequest,
    invalidObservation,
    synchronizationFailed
};
struct ActorPublicationResult {
    ActorPublicationStatus status{ActorPublicationStatus::invalidRequest};
    std::size_t index{};
};
/// Workspace only. usedBytes is meaningful only with ledgerEnabled; trace
/// storage, navigation snapshots and allocator overhead have separate contracts.
struct ActorPublicationWorkspaceInfo {
    std::size_t stagingBytes{}, usedBytes{}, maximumBytes{}, committedFrames{};
    bool present{}, ledgerEnabled{};
};
/// Stage every runnable actor, admit needed trace capacity, synchronize every
/// solver position, then publish all physical observations and motion metadata.
/// Input actors/IDs, controls and solver observations must remain stable, with
/// unique solver identities. Foreign callbacks may inspect, never mutate/reenter.
/// Allocation/foreign exceptions and typed refusal publish no actor pose, dynamics,
/// proposal consumption or trace sample; reserved vector capacity may have grown.
/// Solver synchronization can partially succeed before refusal/exception: reset
/// it before any further motion. No rollback of that foreign state is promised.
/// The caller supplies at least actors.size() staging slots and serializes access.
/// Before synchronization, validate selected acceleration/support and any published
/// rigid orientation or model/control payload against the native value contracts.
/// Terminal hold policies never repair malformed source metadata. No collision,
/// contact or configured dynamic-limit certificate is implied by this validation.
/// Terminal/behavior metadata and external physics are outside this transaction.
[[nodiscard]] ActorPublicationResult
publishActorMotionFrame(std::span<ActorState> actors,
                        std::span<ActorMotionPublication> staging,
                        rgn::ILocalAvoidance& avoidance,
                        const rgn::IPhysicalAvoidance& physical,
                        float timeStep,
                        std::size_t maximumTrailPoints);

/// Read-only certification of one runnable actor's candidate anchor. Action
/// positions have their own rail/body certification; this checks ordinary support.
/// The caller must serialize solver access and supply a positive finite timestep.
[[nodiscard]] ActorSupportResult certifyActorSupport(const ActorState& actor,
                                                     const rgn::ILocalAvoidance& avoidance,
                                                     const rgn::IPhysicalAvoidance& physical,
                                                     float timeStep);

/// Stages an already certified runnable actor, synchronizes the solver, then
/// publishes its physical observations and motion metadata.
/// A synchronization refusal leaves actor observations unchanged and is terminal
/// for the solver frame. Solver rollback is not promised.
/// Native physical/action results retain priority over fallback Euler integration.
/// Invalid timesteps or selected metadata refuse before solver synchronization,
/// with the same native value contracts as the complete-frame entry point.
[[nodiscard]] bool
publishActorMotion(ActorState& actor,
                   rgn::ILocalAvoidance& avoidance,
                   const rgn::IPhysicalAvoidance& physical,
                   float timeStep,
                   std::size_t maximumTrailPoints =
                       rgn::configuration::defaults::runtime::studioRecording::maximumTrailPoints);
} // namespace rgn_editor
