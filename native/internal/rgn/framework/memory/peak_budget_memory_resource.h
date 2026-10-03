#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>

#include <algorithm>
#include <cstddef>
#include <memory_resource>

namespace rgn::foundation_detail {
// Standard PMR port for peak measurement, independent of any algorithm. Borrow
// the admitted upstream, its ledger and a caller-owned counter for this resource
// lifetime. Sample only successful allocations, before container growth releases
// old storage. Refusal leaves the peak unchanged; deallocation preserves it.
// No admission, reclamation, allocation metadata or ownership registry here.
class PeakBudgetMemoryResource final : public std::pmr::memory_resource {
public:
    PeakBudgetMemoryResource(std::pmr::memory_resource& source,
                             const RetainedMemoryBudget& budget,
                             std::size_t& peak)
        : source_(source), budget_(budget), peak_(peak) {}
    ~PeakBudgetMemoryResource() override = default;
    PeakBudgetMemoryResource(const PeakBudgetMemoryResource&) = delete;
    PeakBudgetMemoryResource& operator=(const PeakBudgetMemoryResource&) = delete;
    PeakBudgetMemoryResource(PeakBudgetMemoryResource&&) = delete;
    PeakBudgetMemoryResource& operator=(PeakBudgetMemoryResource&&) = delete;

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        auto* result = source_.allocate(bytes, alignment);
        peak_ = std::max(peak_, budget_.used());
        return result;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        source_.deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    std::pmr::memory_resource& source_;
    const RetainedMemoryBudget& budget_;
    std::size_t& peak_;
};
} // namespace rgn::foundation_detail
