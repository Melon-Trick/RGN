#pragma once
#include <cstddef>

// Isolated executable support, never linked into the kernel. Fails one ordinary scalar C++
// allocation on the calling thread. Disarm before assertions, logging or unrelated cleanup.
namespace allocation_failure {
using Observation = void (*)(void*) noexcept;
// Observe the next successful scalar allocation on this thread without failing it.
// Borrow context until the one-shot callback or disarm(). Callback must not allocate;
// it runs after admission/allocation, before returning storage to the constructor.
void observeNext(Observation callback, void* context) noexcept;
void arm(std::size_t ordinal) noexcept;
// Refuses every ordinary scalar allocation until disarm(), including cleanup after a refusal.
void armPersistent() noexcept;
[[nodiscard]] bool disarm() noexcept;
} // namespace allocation_failure
