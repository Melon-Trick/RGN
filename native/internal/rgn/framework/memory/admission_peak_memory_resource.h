#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <memory_resource>

namespace rgn::foundation_detail {
/// Single-owner observer around an admitting resource. The borrowed upstream
/// and ledger must outlive this wrapper; the wrapper and peak value must outlive
/// its containers. Allocate/deallocate through this same wrapper. No reclamation
/// or extra allocation is introduced, and the ordinary admission resource keeps
/// its layout and behavior. The upstream owns admission before allocation.
/// Observe after a successful allocation, before returning it to the container:
/// growth's old/new buffers are both live, failed allocations are not counted.
/// O(1) added time/storage per observation; upstream allocation, atomic contention,
/// deallocation/reclamation and eventual owner destruction retain their costs.
class AdmissionPeakMemoryResource final : public std::pmr::memory_resource {
public:
    AdmissionPeakMemoryResource(const RetainedMemoryBudget& budget,
                                std::pmr::memory_resource* upstream,
                                std::size_t& peak) noexcept
        : budget_(budget), upstream_(upstream), peak_(peak) {
        assert(upstream_);
    }
    AdmissionPeakMemoryResource(const AdmissionPeakMemoryResource&) = delete;
    AdmissionPeakMemoryResource& operator=(const AdmissionPeakMemoryResource&) = delete;
    AdmissionPeakMemoryResource(AdmissionPeakMemoryResource&&) = delete;
    AdmissionPeakMemoryResource& operator=(AdmissionPeakMemoryResource&&) = delete;
    ~AdmissionPeakMemoryResource() override = default;

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        void* result = upstream_->allocate(bytes, alignment);
        peak_ = std::max(peak_, budget_.used());
        return result;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        upstream_->deallocate(pointer, bytes, alignment);
    }
    [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    const RetainedMemoryBudget& budget_;
    std::pmr::memory_resource* upstream_;
    std::size_t& peak_;
};
} // namespace rgn::foundation_detail
