#pragma once

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Allocate exactly the ABI prefix being tested. Initialize it by byte copy from a real full object,
// never by accessing members through a pointer whose allocation cannot hold that object. Keeping
// the allocation short lets sanitizers/Memcheck detect reads or writes into the omitted tail.
static inline void*
bts_test_copy_prefix(const void* source, size_t source_size, size_t prefix_size) {
    if (!source || prefix_size == 0 || prefix_size > source_size)
        return NULL;
    void* buffer = malloc(prefix_size);
    if (buffer) {
        // Copying an object's representation also preserves padding without interpreting it.
        // Both source extent and destination allocation are checked above.
        // NOLINTNEXTLINE(clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling)
        memcpy(buffer, source, prefix_size);
    }
    return buffer;
}
