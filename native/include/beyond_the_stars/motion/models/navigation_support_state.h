#pragma once

#include <cstdint>

namespace beyond_the_stars {

/// Fresh host-observed physical contact, independent of gravity axes or navigation domain.
/// Unknown is not proof of support. Collision proximity and zero velocity must not infer contact.
enum class NavigationSupportState : std::uint32_t {
    unknown,
    unsupported,
    supported,
};

/// Rejects values outside the physical observation contract, including foreign ABI integers.
[[nodiscard]] constexpr bool validSupportState(NavigationSupportState state) noexcept {
    return state == NavigationSupportState::unknown || state == NavigationSupportState::unsupported
           || state == NavigationSupportState::supported;
}

} // namespace beyond_the_stars
