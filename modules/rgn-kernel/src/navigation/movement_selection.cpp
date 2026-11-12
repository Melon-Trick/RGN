// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/movement_selection.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include "detail/movement_capture.h"

namespace rgn {
namespace navigation_detail {
struct MovementSelectionData {
    MovementSelectionData(const MovementCatalogue& source, std::pmr::memory_resource& memory)
        : catalogue(source), movements(memory) {}
    MovementCatalogue catalogue;
    CapturedMovements movements;
    NavigationCaptureStatistics statistics;
};
}
const MovementCatalogue& MovementSelection::catalogue() const noexcept {
    return data_->catalogue;
}
std::span<const std::string_view> MovementSelection::keys() const noexcept {
    return data_->movements.selection;
}
std::span<const MovementOverride> MovementSelection::overrides() const noexcept {
    return data_->movements.overrides;
}
NavigationCaptureStatistics MovementSelection::statistics() const noexcept {
    return data_->statistics;
}
NavigationConfigurationBuilder&
MovementSelection::configure(NavigationConfigurationBuilder& builder,
                             SourceRevision profile) const noexcept {
    return builder.movements(catalogue(), keys(), profile, overrides());
}
MovementSelectionBuild captureMovementSelection(const MovementCatalogue& catalogue,
                                                std::span<const std::string_view> keys,
                                                std::span<const MovementOverride> overrides,
                                                MovementSelectionLimits limits,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& upstream) noexcept {
    using namespace navigation_detail;
    const auto started = work.used();
    CaptureWork capture{{limits.maximumKeyBytes,
                         0,
                         0,
                         limits.maximumItems,
                         limits.maximumDurations,
                         limits.maximumBytes},
                        work,
                        {}};
    std::shared_ptr<QuotaResource> memory;
    const auto failed = [&](ConfigurationStatus status) {
        capture.statistics.work = work.used() - started;
        capture.statistics.peakBytes = memory ? memory->peak() : 0;
        capture.statistics.quotaControlBytes = memory ? sizeof(QuotaResource) : 0;
        return MovementSelectionBuild{status, {}, capture.statistics};
    };
    try {
        capture.charge();
        requireCapture(limits.maximumBytes != 0, ConfigurationStatus::memoryLimit);
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        auto data = std::allocate_shared<MovementSelectionData>(
            SharedResourceAllocator<MovementSelectionData>(memory), catalogue, *memory);
        // M keys/patches, K key bytes and D durations: O(M+K+D) time/credits and
        // new PMR storage, sharing existing catalogue/model payload. No lookup,
        // physical validation or Java/root graph. Refcount, controller/upstream
        // metadata and final reclamation costs are excluded. Reuses EXACTLY the
        // configuration-input capture mechanism; no borrowed source spans escape.
        data->movements.capture(keys, overrides, capture);
        requireCapture(!work.exhausted(), ConfigurationStatus::workLimit);
        requireCapture(!memory->exhausted(), ConfigurationStatus::memoryLimit);
        requireCapture(!memory->allocationFailed(), ConfigurationStatus::allocationFailure);
        capture.statistics.work = work.used() - started;
        capture.statistics.residentBytes = memory->resident();
        capture.statistics.peakBytes = memory->peak();
        capture.statistics.quotaControlBytes = sizeof(QuotaResource);
        data->statistics = capture.statistics;
        return {ConfigurationStatus::ready, MovementSelection(std::move(data)), capture.statistics};
    } catch (CaptureFailure failure) {
        return failed(failure.status);
    } catch (const std::bad_alloc&) {
        return failed(memory && memory->exhausted() ? ConfigurationStatus::memoryLimit
                                                    : ConfigurationStatus::allocationFailure);
    } catch (...) {
        return failed(ConfigurationStatus::callbackFailure);
    }
}
}
