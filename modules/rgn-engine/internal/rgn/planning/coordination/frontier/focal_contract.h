#pragma once
#include <concepts>
#include <type_traits>

namespace rgn::coordination_detail {
// Immutable admitted priorities: Floor is an admissible finite nonnegative
// objective estimate. Bound owns its factor/configuration and conservatively
// maps the current minimum to [minimum, factor*minimum]. Preferred is a strict
// weak order on eligible payloads. Floor/Preferred are stateless and pure;
// none of these services allocates, reads geometry or changes work accounting.
template <class Floor, class Bound, class Preferred, class Node>
concept CbsFocalPriority =
    std::is_empty_v<Floor> && std::is_empty_v<Preferred> && std::copy_constructible<Bound>
    && requires(const Floor& floor,
                const Bound& bound,
                const Preferred& preferred,
                const Node& a,
                const Node& b) {
           { floor(a) } noexcept -> std::same_as<double>;
           { bound(double{}) } noexcept -> std::same_as<double>;
           { preferred(a, b) } noexcept -> std::same_as<bool>;
       };
} // namespace rgn::coordination_detail
