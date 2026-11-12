// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <limits>
#include <memory>
#include <memory_resource>
#include <utility>

namespace rgn {
// Standard allocator adapter. The stored owner survives shared_ptr's final WEAK
// reference as well as the object; no allocation points at a builder-local PMR.
// O(1) adapter work/storage; upstream allocation/refcount costs are additional.
// It owns the resource, not that resource's potentially borrowed upstream.
// Resource accounting/reclamation still needs its required thread discipline;
// shared ownership does not make a non-thread-safe PMR safe for concurrent use.
template <class T>
struct SharedResourceAllocator {
    using value_type = T;
    std::shared_ptr<std::pmr::memory_resource> resource;
    explicit SharedResourceAllocator(std::shared_ptr<std::pmr::memory_resource> r)
        : resource(std::move(r)) {}
    template <class U>
    SharedResourceAllocator(const SharedResourceAllocator<U>& other) noexcept
        : resource(other.resource) {}
    T* allocate(std::size_t count) {
        if (!resource || count > std::numeric_limits<std::size_t>::max() / sizeof(T))
            throw std::bad_alloc();
        return static_cast<T*>(resource->allocate(count * sizeof(T), alignof(T)));
    }
    void deallocate(T* pointer, std::size_t count) const noexcept {
        resource->deallocate(pointer, count * sizeof(T), alignof(T));
    }
    template <class U>
    bool operator==(const SharedResourceAllocator<U>& other) const noexcept {
        return resource == other.resource;
    }
};
}
