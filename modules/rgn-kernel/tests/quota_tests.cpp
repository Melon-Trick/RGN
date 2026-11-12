// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/support/quota_resource.h>
#include "support/tracking_resource.h"
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <type_traits>

namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("quota contract");
}
void limits() {
    static_assert(std::is_base_of_v<std::bad_alloc, rgn::QuotaResource::LimitExceeded>);
    rgn_tests::TrackingResource upstream;
    rgn::QuotaResource quota(16, upstream);
    auto* data = quota.allocate(16, 8);
    require(quota.resident() == 16 && quota.peak() == 16 && upstream.live == 16);
    try {
        (void)quota.allocate(1, 1);
        require(false);
    } catch (const rgn::QuotaResource::LimitExceeded&) {}
    require(quota.exhausted() && !quota.allocationFailed() && upstream.allocations == 1);
    quota.deallocate(data, 16, 8);
    require(upstream.live == 0 && quota.resident() == 0 && quota.peak() == 16 && quota.exhausted());
}
void arenas() {
    rgn_tests::TrackingResource upstream;
    rgn::QuotaResource quota(0, upstream);
    std::pmr::monotonic_buffer_resource first(&quota), second(&first);
    try {
        (void)second.allocate(1, 1);
        require(false);
    } catch (const rgn::QuotaResource::LimitExceeded&) {}
    require(quota.exhausted() && !quota.allocationFailed() && upstream.allocations == 0);
    // Existing callers catching the standard base keep working.
    try {
        (void)quota.allocate(1, 1);
        require(false);
    } catch (const std::bad_alloc&) {}
}
void upstream() {
    rgn::QuotaResource quota(4096, *std::pmr::null_memory_resource());
    std::pmr::monotonic_buffer_resource arena(&quota);
    bool ordinary = false;
    try {
        (void)arena.allocate(1, 1);
        require(false);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        require(false);
    } catch (const std::bad_alloc&) {
        ordinary = true;
    }
    require(ordinary && !quota.exhausted() && quota.allocationFailed() && quota.resident() == 0);
    rgn_tests::TrackingResource memory;
    rgn::QuotaResource parent(0, memory), child(4096, parent);
    try {
        (void)child.allocate(1, 1);
        require(false);
    } catch (const rgn::QuotaResource::LimitExceeded&) {}
    require(parent.exhausted() && child.allocationFailed() && !child.exhausted());
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2);
        const std::string_view category{argv[1]};
        if (category == "limits")
            limits();
        else if (category == "arenas")
            arenas();
        else if (category == "upstream")
            upstream();
        else
            require(false);
        std::cout << "PASS quota " << category << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
