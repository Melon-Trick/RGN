#include <rgn/test_runtime/jolt_runtime.h>

#include <cstddef>
#include <mutex>
#include <stdexcept>

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/Memory.h>
#include <Jolt/RegisterTypes.h>

namespace rgn::test_runtime {
namespace {

void prepareAllocator() {
#ifndef JPH_DISABLE_CUSTOM_ALLOCATOR
    if (JPH::Allocate && JPH::Reallocate && JPH::Free && JPH::AlignedAllocate && JPH::AlignedFree)
        return; // Preserve complete host callbacks and all their allocation pairs.
    if (JPH::Allocate || JPH::Reallocate || JPH::Free || JPH::AlignedAllocate || JPH::AlignedFree)
        throw std::logic_error("Jolt runtime requires a complete allocator contract");
#endif
    JPH::RegisterDefaultAllocator();
}

struct Registration {
    std::mutex mutex;
    std::size_t leases{};
    bool owned{};
};

Registration& registration() {
    // Resource ownership only: no algorithms, dispatch, motion or event authority.
    // The function-static owner is constructed before its first lease, including
    // static consumers, so their lease destructors run before this mutex dies.
    static Registration instance;
    return instance;
}

} // namespace

JoltRuntimeLease::JoltRuntimeLease() {
    auto& state = registration();
    const std::lock_guard lock(state.mutex);
    if (state.leases == 0) {
        prepareAllocator();
        if (JPH::Factory::sInstance == nullptr) {
            JPH::Factory::sInstance = new JPH::Factory;
            try {
                JPH::RegisterTypes();
            } catch (...) {
                JPH::UnregisterTypes();
                delete JPH::Factory::sInstance;
                JPH::Factory::sInstance = nullptr;
                throw;
            }
            state.owned = true;
        }
    }
    ++state.leases;
}

JoltRuntimeLease::~JoltRuntimeLease() {
    auto& state = registration();
    const std::lock_guard lock(state.mutex);
    --state.leases;
    if (state.leases == 0 && state.owned) {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
        state.owned = false;
    }
}

} // namespace rgn::test_runtime
