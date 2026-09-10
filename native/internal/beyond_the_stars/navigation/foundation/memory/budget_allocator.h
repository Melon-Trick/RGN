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

/// Standard allocator adapter borrowing one owner's admission resource. Typed dispatch lets
/// the compiler inline admission instead of an indirect call at every container allocation/free.
/// A null resource uses std::allocator directly; no global resource, arena or allocation registry.
/// Rebinding preserves the resource, including unordered-map nodes/buckets. It must outlive
/// storage.
template <typename T>
class BudgetAllocator {
public:
    using value_type = T;
    BudgetAllocator() = default;
    // Container constructors accept the owner's resource directly, like a PMR allocator.
    explicit(false) BudgetAllocator(BudgetMemoryResource* resource) noexcept
        : resource_(resource) {}
    // Rebinding changes the value type without changing the borrowed resource.
    template <typename U>
    explicit(false) BudgetAllocator(const BudgetAllocator<U>& other) noexcept
        : resource_(other.resource()) {}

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

/// Unique ownership using the same admission and alignment contract as budgeted containers.
/// The borrowed resource must outlive the object, including moves of its owning pointer.
template <typename T>
struct BudgetObjectDeleter {
    BudgetAllocator<T> allocator;
    void operator()(T* value) noexcept {
        std::destroy_at(value);
        allocator.deallocate(value, 1);
    }
};

template <typename T>
using BudgetUniquePtr = std::unique_ptr<T, BudgetObjectDeleter<T>>;

/// Admit before constructing; constructor/upstream failure returns the exact charge. Only the
/// object's allocation is covered here, not nested storage using a different allocator.
template <typename T, typename... Arguments>
[[nodiscard]] BudgetUniquePtr<T> makeBudgetUnique(BudgetMemoryResource* resource,
                                                  Arguments&&... arguments) {
    BudgetAllocator<T> allocator(resource);
    T* value = allocator.allocate(1);
    try {
        std::construct_at(value, std::forward<Arguments>(arguments)...);
    } catch (...) {
        allocator.deallocate(value, 1);
        throw;
    }
    return BudgetUniquePtr<T>(value, BudgetObjectDeleter<T>{allocator});
}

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
