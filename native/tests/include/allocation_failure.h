#pragma once
#include <cstddef>

// Isolated executable support, never linked into the kernel. Fails one ordinary scalar C++
// allocation on the calling thread. Disarm before assertions, logging or unrelated cleanup.
namespace allocation_failure {
void arm(std::size_t ordinal) noexcept;
[[nodiscard]] bool disarm() noexcept;
} // namespace allocation_failure
