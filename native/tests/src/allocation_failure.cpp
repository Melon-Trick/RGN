#include "allocation_failure.h"

#include <cstdlib>
#include <new>

namespace {
thread_local bool armed;
thread_local bool injected;
thread_local bool persistent;
thread_local std::size_t remaining;
} // namespace

void allocation_failure::arm(std::size_t ordinal) noexcept {
    remaining = ordinal;
    injected = false;
    persistent = false;
    armed = true;
}

void allocation_failure::armPersistent() noexcept {
    arm(0);
    persistent = true;
}

bool allocation_failure::disarm() noexcept {
    armed = false;
    return injected;
}

// No owning C++ container inside replacement allocation operators.
// NOLINTBEGIN(cppcoreguidelines-no-malloc)
void* operator new(std::size_t bytes) {
    if (armed && remaining == 0) {
        armed = persistent;
        injected = true;
        throw std::bad_alloc{};
    }
    if (armed)
        --remaining;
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
