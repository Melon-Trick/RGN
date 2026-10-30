#pragma once

#include <cstddef>
#include <memory_resource>
#include <new>

namespace cbs_test {
// Shared ordinary-allocation failure probe for owned CBS scratch values.
class CbsScratchResource final : public std::pmr::memory_resource {
public:
    std::size_t failAt{}, allocations{}, liveBytes{};

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (++allocations == failAt)
            throw std::bad_alloc();
        auto* result = std::pmr::get_default_resource()->allocate(bytes, alignment);
        liveBytes += bytes;
        return result;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        liveBytes -= bytes;
        std::pmr::get_default_resource()->deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
} // namespace cbs_test
