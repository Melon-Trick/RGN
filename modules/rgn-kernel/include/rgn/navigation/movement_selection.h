// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>

namespace rgn {
struct MovementSelectionLimits {
    std::size_t maximumItems, maximumKeyBytes, maximumDurations, maximumBytes;
};
namespace navigation_detail {
struct MovementSelectionData;
}
struct MovementSelectionBuild;
// Immutable setup snapshot. No resolver, world, authority or retained work grant.
// Upstream outlives every strong/weak reference; copying does not make it or
// captured host extensions thread-safe. Metadata/views perform no model callback.
class MovementSelection {
public:
    MovementSelection(const MovementSelection&) noexcept = default;
    MovementSelection& operator=(const MovementSelection&) noexcept = default;
    const MovementCatalogue& catalogue() const noexcept;
    std::span<const std::string_view> keys() const noexcept;
    std::span<const MovementOverride> overrides() const noexcept;
    NavigationCaptureStatistics statistics() const noexcept;
    // Existing builder borrows these stable views until resolve/capture. This
    // owner outlives that use. Semantic validation and policy remain the resolver's.
    NavigationConfigurationBuilder& configure(NavigationConfigurationBuilder&,
                                              SourceRevision profile) const noexcept;

private:
    friend MovementSelectionBuild captureMovementSelection(const MovementCatalogue&,
                                                           std::span<const std::string_view>,
                                                           std::span<const MovementOverride>,
                                                           MovementSelectionLimits,
                                                           WorkBudget&,
                                                           std::pmr::memory_resource&) noexcept;
    explicit MovementSelection(
        std::shared_ptr<const navigation_detail::MovementSelectionData> data) noexcept
        : data_(std::move(data)) {}
    std::shared_ptr<const navigation_detail::MovementSelectionData> data_;
};
struct MovementSelectionBuild {
    ConfigurationStatus status;
    std::optional<MovementSelection> selection;
    NavigationCaptureStatistics statistics;
};
// Copies all selected keys/patches/durations and shares catalogue/model owners.
// maximumItems covers selected keys PLUS patches, maximumKeyBytes their aggregate
// UTF-8/raw-key payload. No validation/normalization of model physics or keys here;
// resolve checks every supplied layer later. Refusal publishes no partial owner.
[[nodiscard]] MovementSelectionBuild captureMovementSelection(const MovementCatalogue&,
                                                              std::span<const std::string_view>,
                                                              std::span<const MovementOverride>,
                                                              MovementSelectionLimits,
                                                              WorkBudget&,
                                                              std::pmr::memory_resource&) noexcept;
}
