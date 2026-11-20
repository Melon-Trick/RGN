// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/regional_geometry_cache.h>
#include <rgn/planning/regional_movement.h>
#include <functional>
#include <string_view>

namespace rgn {
struct RegionalGroundPreparation {
    std::reference_wrapper<GroundStateSampler> sampler;
    std::span<const MovementState> anchors;
    GroundMovementSettings settings;
    GroundMovementLimits limits;
};

struct RegionalVolumePreparation {
    MovementState entry, exit;
    std::span<const VolumeMovementVariant> variants;
    VolumeMovementLimits limits;
};

struct RegionalGeometryDescription {
    RegionalGeometryKey key;
    Aabb bounds;
    std::variant<RegionalGroundPreparation, RegionalVolumePreparation> preparation;
    Vec3 translation{};
    RigidRotation rotation{};
    std::optional<double> maximumRoundTripError{};
    std::optional<double> maximumVelocityRoundTripError{};
    std::span<const MovementChoice> declared{};
    // With a resolved profile, absent selects its entire movement table.
    // A present list selects exactly those profile keys, in the given order.
    std::optional<std::span<const std::string_view>> profileKeys{};
};

struct RegionalGeometryDescriptionResult {
    SearchSourceStatus status;
    std::optional<RegionalGeometryDescription> region;
};

class RegionalGeometryDescriptionSource {
public:
    virtual ~RegionalGeometryDescriptionSource() = default;
    // Borrowed inputs stay valid for the whole provider load. Call-scoped
    // arrays may be allocated using the supplied scratch. Movement models
    // follow the normal RegionalMovementProvider lifetime contract.
    virtual RegionalGeometryDescriptionResult
    describe(SourceRevision, const NavigationConfiguration*, WorkContext&) = 0;
};

// Owner-thread composition for NavigationBuilder's regional terminals.
// A load borrows published geometry and prepares one private movement source.
// The cache and description source outlive the provider, and a pending detail
// returns missingData immediately. Only geometry is shared across loads.
class RegionalGeometryMovementProvider final : public RegionalMovementProvider {
public:
    RegionalGeometryMovementProvider(RegionalGeometryCache&,
                                     RegionalGeometryDescriptionSource&,
                                     MovementBody) noexcept;
    RegionalMovementLoad load(SourceRevision, WorkBudget&, std::pmr::memory_resource&) override;
    RegionalMovementLoad loadSelected(SourceRevision,
                                      const NavigationConfiguration&,
                                      WorkBudget&,
                                      std::pmr::memory_resource&) override;

private:
    RegionalMovementLoad prepare(SourceRevision,
                                 const NavigationConfiguration*,
                                 WorkBudget&,
                                 std::pmr::memory_resource&);
    RegionalGeometryCache& cache_;
    RegionalGeometryDescriptionSource& source_;
    MovementBody body_;
};
} // namespace rgn
