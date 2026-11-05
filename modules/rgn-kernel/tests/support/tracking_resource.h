// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <algorithm>
#include <cstddef>
#include <memory_resource>
#include <limits>
#include <new>
namespace rgn_tests {
struct TrackingResource final : std::pmr::memory_resource {
    std::size_t live{}, peak{}, allocations{};
    bool refuse{};
    std::size_t successfulLimit{std::numeric_limits<std::size_t>::max()};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (refuse || allocations >= successfulLimit)
            throw std::bad_alloc();
        auto* pointer = std::pmr::new_delete_resource()->allocate(bytes, alignment);
        live += bytes;
        peak = std::max(peak, live);
        ++allocations;
        return pointer;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        std::pmr::new_delete_resource()->deallocate(pointer, bytes, alignment);
        live -= bytes;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
} // namespace rgn_tests
