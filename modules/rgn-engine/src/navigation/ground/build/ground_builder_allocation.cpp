//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#include "ground_builder_allocation.h"

#include <cstddef>
#include <cstdlib>

namespace {
void* rgnGroundBuildAllocDefault(std::size_t size, rgnGroundBuildAllocHint) {
    // This callback ABI preserves the C-compatible malloc/free pair and allocation-failure result.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    return std::malloc(size);
}

void rgnGroundBuildFreeDefault(void* ptr) {
    // Matching C-compatible deallocation for the default allocator callback.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    std::free(ptr);
}

rgnGroundBuildAllocFunc* sGroundBuildAllocFunc = rgnGroundBuildAllocDefault;
rgnGroundBuildFreeFunc* sGroundBuildFreeFunc = rgnGroundBuildFreeDefault;
} // namespace

// Function pointers are borrowed by this linked kernel instance; dispatch is synchronous.
// Registration has no internal synchronization or ownership transfer. Callers serialize changes
// and keep the active free callback compatible with all outstanding allocations.
// A null argument independently restores that member of the default pair.
void rgnGroundBuildAllocSetCustom(rgnGroundBuildAllocFunc* allocFunc,
                                rgnGroundBuildFreeFunc* freeFunc) {
    sGroundBuildAllocFunc = allocFunc ? allocFunc : rgnGroundBuildAllocDefault;
    sGroundBuildFreeFunc = freeFunc ? freeFunc : rgnGroundBuildFreeDefault;
}

void* rgnGroundBuildAlloc(std::size_t size, rgnGroundBuildAllocHint hint) {
    return sGroundBuildAllocFunc(size, hint);
}

void rgnGroundBuildFree(void* ptr) {
    if (ptr != nullptr) {
        sGroundBuildFreeFunc(ptr);
    }
}
