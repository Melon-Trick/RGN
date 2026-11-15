// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <memory>
#include <memory_resource>
#include <utility>

namespace rgn::navigation_detail {
// O(1) fixed-owner work/storage, excluding allocator and refcount metadata.
// Variable inputs use their quota. The owner destroys them before that quota;
// upstream must remain valid through the last weak reference to the owner.
template <class T>
std::shared_ptr<T> allocateInputCapture(std::pmr::memory_resource& upstream,
                                        std::shared_ptr<std::pmr::memory_resource> memory,
                                        std::size_t& controlBytes) {
    struct Capture {
        explicit Capture(std::shared_ptr<std::pmr::memory_resource> quota)
            : memory(std::move(quota)), value(*memory) {}
        std::shared_ptr<std::pmr::memory_resource> memory;
        T value;
    };
    auto owner = std::allocate_shared<Capture>(std::pmr::polymorphic_allocator<Capture>(&upstream),
                                               std::move(memory));
    auto* value = &owner->value;
    controlBytes = sizeof(Capture);
    return std::shared_ptr<T>(std::move(owner), value);
}
}
