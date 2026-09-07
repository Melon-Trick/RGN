#include "allocation_probe.h"

#include <cstdlib>
#include <new>

namespace allocation_probe {
bool measuring;
std::size_t allocations;
std::size_t allocatedBytes;
} // namespace allocation_probe

// NOLINTBEGIN(cppcoreguidelines-no-malloc): replacement new must not recursively invoke itself.
void* operator new(std::size_t bytes) {
    if (allocation_probe::measuring) {
        ++allocation_probe::allocations;
        allocation_probe::allocatedBytes += bytes;
    }
    if (void* memory = std::malloc(bytes == 0 ? 1 : bytes))
        return memory;
    throw std::bad_alloc{};
}
void operator delete(void* memory) noexcept {
    std::free(memory);
}
void operator delete(void* memory, std::size_t) noexcept {
    std::free(memory);
}
// NOLINTEND(cppcoreguidelines-no-malloc)
