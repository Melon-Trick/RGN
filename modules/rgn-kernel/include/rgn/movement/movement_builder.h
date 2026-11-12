// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <memory>
#include <memory_resource>

namespace rgn {
enum class MovementMetric {
    spatial,
    gravityPlane
};
enum class EndpointSupport {
    any,
    required,
    forbidden
};
struct MovementLimits {
    double maximumSpeed, maximumAcceleration, maximumRange, maximumDuration;
    bool operator==(const MovementLimits&) const noexcept = default;
};
struct MovementObjective {
    double costPerSecond, fixedCost;
    int priority;
    bool operator==(const MovementObjective&) const noexcept = default;
};
// Signed axis quantities; infinite bounds explicitly mean unbounded. Observed
// values must still be finite. NaN/reversed intervals are invalid configuration.
struct MovementInterval {
    double minimum, maximum;
    bool operator==(const MovementInterval&) const noexcept = default;
};
struct GravityTransfer {
    // Axis points against the world's uniform gravity. Velocity intervals bound
    // actual departure/arrival speeds, NOT just impulse deltas. Changes are
    // separate constraints; the host must approve/apply their physical effects.
    MovementInterval departureVelocity, arrivalVelocity, initialChange, terminalChange;
    bool operator==(const GravityTransfer&) const noexcept = default;
};
struct MovementDescription {
    MovementLimits limits;
    MovementMetric metric;
    MovementObjective objective;
    MovementContact contact;
    EndpointSupport endpoints;
    // nullopt explicitly preserves both requested endpoint velocities, with no
    // impulse. Otherwise solve the gravity-axis transfer and retain cubic
    // interpolation in its orthogonal plane. No behavior names or reserved keys.
    std::optional<GravityTransfer> velocityTransfer;
    // Force per mass. nullopt explicitly delegates this bound to host validation;
    // it never disables the kinematic limits or whole-body validation.
    std::optional<double> maximumControlAcceleration;
    // A changing hostState needs the pose service of the current physical
    // view. Equal endpoint identities retain the constant-state segment.
    bool poseFromWorld{};
    bool operator==(const MovementDescription&) const noexcept = default;
};
struct MovementCreation {
    MovementStatus status;
    std::shared_ptr<const MovementModel> model;
};
// Pure model query for a changing host state along the same reference curve.
// The sampler owns immutable program data and must charge its work. It must
// reproduce both endpoint identities and the same interior identity on replay.
// World/contact/body certification remains with the movement world.
class MovementPoseSampler {
public:
    virtual ~MovementPoseSampler() = default;
    virtual MovementPoseSample
    sample(SourceRevision model, const MovementRequest&, double, WorkContext&) const = 0;
};
// Declarative interpreter: one cubic segment, uniform gravity and opaque hostState.
// The optional sampler covers changing endpoint identities. Equal identities
// retain the original constant-state segment. Bounds cover translation only.
// The host retains body, geometry, contact and actuation semantics.
// No takeoff/locomotion type is inferred from a registry key. Complex movement
// may still supply MovementModel; movement_sequence composes validated phases.
// Missing sections fail explicitly. Builder/data are fixed-size values with no
// allocation/IO; build copies an immutable configured model into shared ownership.
class MovementBuilder {
public:
    MovementBuilder() = default;
    explicit MovementBuilder(const MovementDescription&) noexcept;
    MovementBuilder& kinematics(MovementLimits, MovementMetric) noexcept;
    MovementBuilder& objective(MovementObjective) noexcept;
    MovementBuilder& contacts(MovementContact, EndpointSupport) noexcept;
    MovementBuilder& velocityTransfer(std::optional<GravityTransfer>) noexcept;
    MovementBuilder& controlAcceleration(std::optional<double>) noexcept;
    MovementBuilder& poseFromWorld(bool enabled) noexcept;
    std::optional<MovementDescription> description() const noexcept;
    MovementCreation build(SourceRevision) const noexcept;
    MovementCreation build(SourceRevision,
                           std::shared_ptr<const MovementPoseSampler>) const noexcept;
    // Explicit owned resource for the model AND shared control allocations.
    // With QuotaResource, its actual requested bytes enforce the caller's cap;
    // no private model size is guessed. Existing sampler/host/VM allocations
    // are excluded; allocate the sampler through the same resource to share it.
    // The resource survives all strong/weak model references. A resource with a
    // borrowed upstream still requires that upstream to outlive its allocations.
    // No callback is executed at creation; no resource/limit is substituted.
    MovementCreation build(SourceRevision,
                           std::shared_ptr<const MovementPoseSampler>,
                           std::shared_ptr<std::pmr::memory_resource>) const noexcept;

private:
    std::optional<MovementLimits> limits_;
    std::optional<MovementMetric> metric_;
    std::optional<MovementObjective> objective_;
    std::optional<MovementContact> contact_;
    std::optional<EndpointSupport> endpoints_;
    std::optional<GravityTransfer> transfer_;
    std::optional<double> control_;
    bool transferSelected_{}, controlSelected_{};
    bool poseFromWorld_{};
};
} // namespace rgn
