#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>

#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars::foundation_detail {

/// Lifetime pair for persistent containers: retain the ledger until their last deallocation.
/// Declare before borrowing containers so they are destroyed first. Each owner has its own
/// single-writer resource; only the atomic ledger is shared between snapshots/jobs. Never reclaims
/// under participant locks. With no budget, containers use their ordinary allocator directly.
class OwnedBudgetMemoryResource final {
public:
    explicit OwnedBudgetMemoryResource(std::shared_ptr<RetainedMemoryBudget> budget)
        : budget_(std::move(budget)) {
        if (budget_)
            resource_.emplace(*budget_);
    }
    [[nodiscard]] BudgetMemoryResource* get() noexcept {
        return resource_ ? &*resource_ : nullptr;
    }
    [[nodiscard]] const std::shared_ptr<RetainedMemoryBudget>& budget() const noexcept {
        return budget_;
    }

private:
    std::shared_ptr<RetainedMemoryBudget> budget_;
    std::optional<BudgetMemoryResource> resource_;
};

} // namespace beyond_the_stars::foundation_detail
