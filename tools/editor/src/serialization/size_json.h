#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace rgn_editor {
/// Integral, nonnegative count within the host ABI. Zero remains representable:
/// the owning settings contract decides whether it is valid in that context.
/// Omission uses the caller's schema-owned default; no rounding or signed wrap.
[[nodiscard]] inline std::size_t
readJsonSize(const nlohmann::json& source, const char* name, std::size_t fallback) {
    const auto value = source.value(name, nlohmann::json(fallback));
    if ((!value.is_number_unsigned() && !value.is_number_integer())
        || (value.is_number_integer() && !value.is_number_unsigned()
            && value.get<std::int64_t>() < 0))
        throw std::runtime_error("Un plafond attend un entier non negatif");
    const auto count = value.get<std::uint64_t>();
    if (count > std::numeric_limits<std::size_t>::max())
        throw std::runtime_error("Plafond hors capacite de l'ABI");
    return static_cast<std::size_t>(count);
}
} // namespace rgn_editor
