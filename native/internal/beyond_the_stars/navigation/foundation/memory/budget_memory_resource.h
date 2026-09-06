#pragma once

#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>

#include <cassert>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <new>
#include <utility>

namespace beyond_the_stars::foundation_detail {

/// Distinguishes admission refusal from an upstream allocator failure.
class MemoryBudgetExceeded final : public std::bad_alloc {
public:
    [[nodiscard]] const char* what() const noexcept override {
        return "shared memory admission budget exceeded";
    }
};

/// Single-owner PMR admission adapter. Separate resources may share the atomic ledger across jobs.
/// Charges allocation requests before forwarding, including vector growth's old/new overlap and
/// unordered-container buckets. Deallocation and upstream exceptions release the exact charge.
/// No per-block registry/header is allocated. Allocator metadata, padding and nested allocations
/// using another resource are not counted. This resource must outlive its containers; the borrowed
/// upstream and budget must outlive this resource.
class BudgetMemoryResource final : public std::pmr::memory_resource {
public:
    enum class Reclamation {
        forbidden,
        allowed
    };

    explicit BudgetMemoryResource(
        const RetainedMemoryBudget& budget,
        Reclamation reclamation = Reclamation::forbidden,
        std::pmr::memory_resource* upstream = std::pmr::get_default_resource())
        : budget_(budget), reclamation_(reclamation), upstream_(upstream) {
        assert(upstream_);
        auto zero = budget_.tryReserve(0);
        if (!zero)
            throw MemoryBudgetExceeded{};
        reservation_ = std::move(*zero);
    }
    ~BudgetMemoryResource() override {
        assert(reservation_.bytes() == 0 && "PMR resource must outlive its allocated containers");
    }
    BudgetMemoryResource(const BudgetMemoryResource&) = delete;
    BudgetMemoryResource& operator=(const BudgetMemoryResource&) = delete;
    BudgetMemoryResource(BudgetMemoryResource&&) = delete;
    BudgetMemoryResource& operator=(BudgetMemoryResource&&) = delete;

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        const auto previous = reservation_.bytes();
        if (bytes > std::numeric_limits<std::size_t>::max() - previous)
            throw MemoryBudgetExceeded{};
        const auto total = previous + bytes;
        if (!reservation_.resize(total)) {
            if (reclamation_ == Reclamation::forbidden)
                throw MemoryBudgetExceeded{};
            // Allowed only outside participant locks. Reclaim at most once, then retry atomic
            // growth; a competing job may win that space. No ledger lock spans a callback.
            {
                auto room = budget_.reserve(bytes);
                if (!room)
                    throw MemoryBudgetExceeded{};
            }
            if (!reservation_.resize(total))
                throw MemoryBudgetExceeded{};
        }
        try {
            return upstream_->allocate(bytes, alignment);
        } catch (...) {
            static_cast<void>(reservation_.resize(previous));
            throw;
        }
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        assert(bytes <= reservation_.bytes());
        upstream_->deallocate(pointer, bytes, alignment);
        static_cast<void>(reservation_.resize(reservation_.bytes() - bytes));
    }
    [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

    const RetainedMemoryBudget& budget_;
    Reclamation reclamation_;
    std::pmr::memory_resource* upstream_;
    RetainedMemoryBudget::Reservation reservation_;
};

} // namespace beyond_the_stars::foundation_detail
