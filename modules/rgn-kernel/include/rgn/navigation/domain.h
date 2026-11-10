// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstdint>

namespace rgn {
enum class NavigationSourceDomain {
    ground,
    volume
};

enum class NavigationRoutingDomains : std::uint8_t {
    ground = 1,
    volume = 2,
    groundAndVolume = 3
};

[[nodiscard]] constexpr bool validRoutingDomains(NavigationRoutingDomains domains) noexcept {
    return domains == NavigationRoutingDomains::ground
           || domains == NavigationRoutingDomains::volume
           || domains == NavigationRoutingDomains::groundAndVolume;
}

[[nodiscard]] constexpr bool allowsRoutingDomains(NavigationRoutingDomains policy,
                                                  NavigationRoutingDomains selection) noexcept {
    return (static_cast<unsigned>(policy) & static_cast<unsigned>(selection))
           == static_cast<unsigned>(selection);
}

[[nodiscard]] constexpr bool allowsRoutingDomain(NavigationRoutingDomains policy,
                                                 NavigationSourceDomain domain) noexcept {
    switch (domain) {
        case NavigationSourceDomain::ground:
            return allowsRoutingDomains(policy, NavigationRoutingDomains::ground);
        case NavigationSourceDomain::volume:
            return allowsRoutingDomains(policy, NavigationRoutingDomains::volume);
    }
    return false;
}
}
