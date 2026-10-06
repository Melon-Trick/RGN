#pragma once
#include <concepts>
#include <cstddef>
#include <type_traits>
namespace rgn::coordination_detail {
// Stateless layout admission: return the count of whole identity records whose
// graph prefix and records fit the already pinned borrowed view, or zero.
// Result <= (total-prefix)/record when total>=prefix and record>0; no allocation,
// host, work or ownership. The query owner keeps this extent stable after first
// ordinary paid admission. A selected layout never truncates identity fields.
template <class Policy>
concept CbsPairHistoryExtent =
    std::is_empty_v<Policy> && std::default_initializable<Policy>
    && requires(const Policy& policy, std::size_t total, std::size_t prefix, std::size_t record) {
           { policy(total, prefix, record) } noexcept -> std::same_as<std::size_t>;
       };
} // namespace rgn::coordination_detail
