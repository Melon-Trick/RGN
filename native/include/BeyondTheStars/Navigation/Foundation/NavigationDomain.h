#pragma once

#include <cstdint>

namespace beyond_the_stars {

enum class NavDomain : std::uint8_t {
    volume,
    ground,
    surface,
    custom,
    count,
};

using NavDomainMask = std::uint32_t;

inline constexpr NavDomainMask allNavDomains =
    (NavDomainMask{1} << static_cast<std::uint8_t>(NavDomain::count)) - 1U;

[[nodiscard]] constexpr NavDomainMask domainBit(NavDomain domain) noexcept {
    const auto index = static_cast<std::uint8_t>(domain);
    return index < static_cast<std::uint8_t>(NavDomain::count)
               ? NavDomainMask{1} << index
               : NavDomainMask{};
}

} // namespace beyond_the_stars
