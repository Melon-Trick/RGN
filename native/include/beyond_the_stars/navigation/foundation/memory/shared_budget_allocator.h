#pragma once

#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>

#include <atomic>
#include <cassert>
#include <cstddef>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::foundation_detail {

/// Allocator for storage whose last owner may disappear on another thread or after its Engine.
/// Unlike the single-writer BudgetAllocator, copies retain only the ledger's atomic state; no
/// resource object, per-allocation header or registry is added. Standard rebinding charges the
/// complete allocate_shared allocation, including its control block, until the last weak owner.
/// Never calls reclamation/foreign code. Nested allocations using other allocators are excluded.
template <typename T>
class SharedBudgetAllocator {
public:
    using value_type = T;
    // Exchanging container storage also exchanges its owning ledger, even across Engines.
    using propagate_on_container_swap = std::true_type;
    SharedBudgetAllocator() = default;
    explicit SharedBudgetAllocator(const RetainedMemoryBudget* budget) noexcept
        : state_(budget ? budget->state_ : nullptr) {}
    // Preserve implicit rebinding for callers passing allocators across value types.
    template <typename U>
    explicit(false) SharedBudgetAllocator(const SharedBudgetAllocator<U>& other) noexcept
        : state_(other.state_) {}

    [[nodiscard]] T* allocate(std::size_t count) {
        if (count > std::numeric_limits<std::size_t>::max() / sizeof(T))
            throw std::bad_array_new_length{};
        const auto bytes = count * sizeof(T);
        if (state_ && !state_->acquire(bytes))
            throw MemoryBudgetExceeded{};
        try {
            return std::allocator<T>{}.allocate(count);
        } catch (...) {
            release(bytes);
            throw;
        }
    }
    void deallocate(T* pointer, std::size_t count) noexcept {
        std::allocator<T>{}.deallocate(pointer, count);
        release(count * sizeof(T));
    }
    template <typename U>
    [[nodiscard]] bool operator==(const SharedBudgetAllocator<U>& other) const noexcept {
        return state_ == other.state_;
    }

private:
    template <typename U>
    friend class SharedBudgetAllocator;
    void release(std::size_t bytes) noexcept {
        if (state_) {
            const auto previous = state_->used.fetch_sub(bytes, std::memory_order_relaxed);
            assert(previous >= bytes);
            static_cast<void>(previous);
        }
    }
    std::shared_ptr<RetainedMemoryBudget::State> state_;
};

template <typename T>
using SharedBudgetVector = std::vector<T, SharedBudgetAllocator<T>>;
template <typename K, typename V>
using SharedBudgetMap = std::unordered_map<K,
                                           V,
                                           std::hash<K>,
                                           std::equal_to<K>,
                                           SharedBudgetAllocator<std::pair<const K, V>>>;
template <typename K, typename V>
using SharedBudgetOrderedMap =
    std::map<K, V, std::less<K>, SharedBudgetAllocator<std::pair<const K, V>>>;

} // namespace beyond_the_stars::foundation_detail
