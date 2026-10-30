#pragma once

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>

#include <cstddef>
#include <limits>
#include <optional>

namespace rgn::motion_detail {
/// Identifier payload copied by a controller, excluding inline fields, shared plans and
/// allocator metadata. Overflow is a refusal. This counts stored values, not process RSS.
/// O(1) size/arithmetic queries; the actual copy still costs O(domains + actions).
[[nodiscard]] inline std::optional<std::size_t>
controllerIdentifierStorage(const NavigationAgentProfile& source) noexcept {
    const auto domains = source.domains.values().size();
    const auto actions = source.actions.values().size();
    constexpr auto maximum = std::numeric_limits<std::size_t>::max();
    if (domains > maximum / sizeof(NavDomain) || actions > maximum / sizeof(NavAction)
        || actions * sizeof(NavAction) > maximum - domains * sizeof(NavDomain))
        return std::nullopt;
    return domains * sizeof(NavDomain) + actions * sizeof(NavAction);
}
} // namespace rgn::motion_detail
