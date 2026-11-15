// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/coordination_permit.h>
#include <cstddef>
namespace rgn_java::jni::navigation::execution {
struct PermitControls {
    std::size_t peerBytes;
};
struct PermitPeer {
    explicit PermitPeer(std::uint64_t identity) : value(identity) {}
    rgn::CoordinationPermitRegistration value;
};
}
