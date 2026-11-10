// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/volume_movement.h>
#include <rgn/world/rigid_rotation.h>
#include <string_view>

namespace rgn {
struct GroundSamplerAcquisition {
    SearchSourceStatus status;
    std::shared_ptr<GroundStateSampler> sampler;
};
// Host policy, not a graph factory. One synchronous acquisition per used Ground
// domain/opening. The returned owner and its revision cover this body's complete
// sampling policy. Callback memory is temporary; retained sampler/host payloads
// have their own owners/upstream and are excluded from composition byte counts.
// No actuation, IO or implicit retry; owner-thread like GroundStateSampler.
class GroundSamplerProvider {
public:
    virtual ~GroundSamplerProvider() = default;
    virtual GroundSamplerAcquisition acquire(MovementBody, WorkContext&) = 0;
};
enum class NavigationSourceDomain {
    ground,
    volume
};
struct NavigationGroundDomain {
    std::shared_ptr<const GroundMesh> mesh;
    std::shared_ptr<GroundSamplerProvider> samplers;
    GroundMovementSettings settings;
    GroundMovementLimits limits;
    std::span<const std::string_view> movements;
};
struct NavigationVolumeDomain {
    std::shared_ptr<const Volume> volume;
    std::span<const VolumeMovementVariant> variants;
    VolumeMovementLimits limits;
    std::span<const std::string_view> movements;
    Vec3 translation;
    RigidRotation rotation;
    std::optional<double> maximumPositionRoundTripError;
    std::optional<double> maximumVelocityRoundTripError;
};
// States use the child's canonical frame: sampler/common frame for Ground,
// Volume LOCAL frame for Volume. They are never snapped or merged by position.
struct NavigationSourcePort {
    NavigationSourceDomain domain;
    MovementState state;
};
struct NavigationSourceTransfer {
    std::size_t from, target; // Port table indices, not opaque graph IDs.
    std::string_view movement;
    double duration;
};
struct NavigationSourceCompositionLimits {
    std::size_t maximumPorts, maximumTransfers, maximumMovementKeys, maximumKeyBytes;
    // Aggregate child payload + retained join tables, including construction
    // growth; child caps apply additionally. Scratch covers temporary tables and
    // sampler acquisition, not retained host data or standard owner controls.
    std::size_t maximumRetainedBytes, maximumScratchBytes;
};
struct NavigationSourceCompositionStatistics {
    std::uint64_t work{};
    std::size_t ports{}, transfers{}, retainedBytes{}, peakRetainedBytes{}, peakScratchBytes{};
};
// Borrow spans until build/capture; context capture owns copies once. Geometry
// and sampler providers are shared owners. New graph/anchors per request, never
// a geometry copy or another executor. Changes require a new source/revision.
// from/goal use the explicitly selected child's canonical frame; the published
// physical sequence uses the common frame after the existing join transport.
// Transfers are cross-domain directed proposals using resolved catalogue keys
// and allowed durations. Generation distance applies to automatic neighbors;
// explicit transfer physics still requires the common model/body validator.
// Distinct role generations may share an immutable model; identical model +
// distance + ordered durations are refused. No distance/duration union.
struct NavigationSourceComposition {
    std::optional<NavigationGroundDomain> ground;
    std::optional<NavigationVolumeDomain> volume;
    std::span<const NavigationSourcePort> ports;
    std::span<const NavigationSourceTransfer> transfers;
    NavigationSourceDomain initialDomain, terminalDomain;
    NavigationSourceCompositionLimits limits;
};
} // namespace rgn
