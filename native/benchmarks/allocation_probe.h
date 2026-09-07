#pragma once

#include <cstddef>

// Single-threaded benchmark probe. Enable only around the operation being measured, after
// fixture construction/warm-up. It counts scalar operator-new requests, not process RSS or
// allocations performed by an unrelated allocator. Never linked into the production library.
namespace allocation_probe {
extern bool measuring;
extern std::size_t allocations;
extern std::size_t allocatedBytes;
} // namespace allocation_probe
