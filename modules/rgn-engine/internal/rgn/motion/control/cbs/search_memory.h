#pragma once

#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/peak_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <memory>
#include <memory_resource>

namespace rgn::coordination_detail {
// Stable RAII composition for an admitted preview. The local quota and retained
// shared owner precede their resources; destruction reverses that order. All
// search containers and output leases must die before this nonmoving owner.
// Upstream is the standard PMR port; ledgers compose without a second allocation
// or per-block registry. Reclamation is forbidden under the participant lock.
// Settings/control compatibility is validated by orchestration before construction.
class CbsSearchMemory final {
public:
    CbsSearchMemory(const QueryControl& control,
                    const NavigationReservationCbsSettings& settings,
                    std::size_t& peak)
        : local_(settings.maximumBytes),
          shared_(control.memoryBudget ? control.memoryBudget : settings.sharedMemory()),
          sharedMemory_(shared_ ? *shared_ : local_),
          localMemory_(local_,
                       foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
                       shared_ ? &sharedMemory_ : std::pmr::get_default_resource()),
          measured_(localMemory_, local_, peak) {}
    ~CbsSearchMemory() = default;
    CbsSearchMemory(const CbsSearchMemory&) = delete;
    CbsSearchMemory& operator=(const CbsSearchMemory&) = delete;
    CbsSearchMemory(CbsSearchMemory&&) = delete;
    CbsSearchMemory& operator=(CbsSearchMemory&&) = delete;

    [[nodiscard]] std::pmr::memory_resource& resource() noexcept {
        return measured_;
    }
    [[nodiscard]] const RetainedMemoryBudget& localBudget() const noexcept {
        return local_;
    }
    [[nodiscard]] const RetainedMemoryBudget* sharedBudget() const noexcept {
        return shared_.get();
    }

private:
    RetainedMemoryBudget local_;
    std::shared_ptr<RetainedMemoryBudget> shared_;
    foundation_detail::BudgetMemoryResource sharedMemory_, localMemory_;
    foundation_detail::PeakBudgetMemoryResource measured_;
};
} // namespace rgn::coordination_detail
