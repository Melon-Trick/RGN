#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>

#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <new>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars::foundation_detail {

/// Standard allocator adapter borrowing one query's final admission resource. Typed dispatch lets
/// the compiler inline admission instead of an indirect call at every container allocation/free.
/// A null resource uses std::allocator directly; no global resource, arena or allocation registry.
/// Rebinding preserves the resource, including unordered-map nodes/buckets. It must outlive
/// storage.
template <typename T>
class BudgetAllocator {
public:
    using value_type = T;
    BudgetAllocator() = default;
    BudgetAllocator(BudgetMemoryResource* resource) noexcept : resource_(resource) {}
    template <typename U>
    BudgetAllocator(const BudgetAllocator<U>& other) noexcept : resource_(other.resource()) {}

    [[nodiscard]] T* allocate(std::size_t count) {
        if (count > std::numeric_limits<std::size_t>::max() / sizeof(T))
            throw std::bad_array_new_length{};
        return resource_ ? static_cast<T*>(resource_->allocate(count * sizeof(T), alignof(T)))
                         : std::allocator<T>{}.allocate(count);
    }
    void deallocate(T* pointer, std::size_t count) noexcept {
        if (resource_)
            resource_->deallocate(static_cast<void*>(pointer), count * sizeof(T), alignof(T));
        else
            std::allocator<T>{}.deallocate(pointer, count);
    }
    [[nodiscard]] BudgetMemoryResource* resource() const noexcept {
        return resource_;
    }
    template <typename U>
    [[nodiscard]] bool operator==(const BudgetAllocator<U>& other) const noexcept {
        return resource_ == other.resource();
    }

private:
    BudgetMemoryResource* resource_{};
};

template <typename T>
using BudgetVector = std::vector<T, BudgetAllocator<T>>;
template <typename Key, typename Value, typename Hash = std::hash<Key>>
using BudgetMap = std::unordered_map<Key,
                                     Value,
                                     Hash,
                                     std::equal_to<Key>,
                                     BudgetAllocator<std::pair<const Key, Value>>>;

template <typename Key, typename Hash = std::hash<Key>>
using BudgetSet = std::unordered_set<Key, Hash, std::equal_to<Key>, BudgetAllocator<Key>>;

} // namespace beyond_the_stars::foundation_detail
