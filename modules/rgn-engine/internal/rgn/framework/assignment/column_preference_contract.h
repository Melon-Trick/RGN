#pragma once
#include <concepts>
#include <cstddef>
#include <span>

namespace rgn::framework_detail {
/// Break an exact reduced-cost tie between unused, one-based columns. owner is
/// borrowed readonly; zero denotes a free column. current may be zero before
/// any finite minimum is selected: return false in that case. A deterministic
/// pure noexcept result replaces current only when true, without work charges,
/// allocation, retained views or domain reads. Strictly lower costs always win.
template <class Preference>
concept AssignmentColumnPreference = requires(const Preference& preference,
                                              std::size_t candidate,
                                              std::size_t current,
                                              std::span<const std::size_t> owner) {
    { preference(candidate, current, owner) } noexcept -> std::same_as<bool>;
};
} // namespace rgn::framework_detail
