// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "owner_call.h"
namespace rgn_java::support {
namespace {
thread_local bool active{};
}
OwnerCallGuard::OwnerCallGuard() noexcept : previous_(active) {
    active = true;
}
OwnerCallGuard::~OwnerCallGuard() {
    // D nested scopes: O(1) time/retained TLS per boundary, O(D) stack state;
    // no allocation, shared counter or global lock. Restore the enclosing call
    // rather than admitting a callback between nested native services. Host,
    // VM, algorithms and work/scratch budgets are outside this guard's costs.
    active = previous_;
}
bool OwnerCallGuard::busy() noexcept {
    return active;
}
}
