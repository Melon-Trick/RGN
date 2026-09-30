#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace beyond_the_stars::foundation_detail {
/// Immutable dense enum dispatch. Explicit keys make declaration order irrelevant.
/// Missing interior entries, duplicate keys and invalid IDs fail constant evaluation.
/// Public enum/ABI coverage is checked separately by the API parity guard.
template <class Key, class Value, std::size_t Size>
class StaticAlgorithmTable final {
public:
    consteval explicit StaticAlgorithmTable(std::array<std::pair<Key, Value>, Size> entries) {
        std::array<bool, Size> assigned{};
        for (const auto& [key, value] : entries) {
            const auto index = static_cast<std::size_t>(key);
            if (index >= Size || assigned[index])
                throw std::invalid_argument("algorithm table requires unique dense enum keys");
            assigned[index] = true;
            values_[index] = value;
        }
    }
    [[nodiscard]] constexpr const Value* find(Key key) const noexcept {
        const auto index = static_cast<std::size_t>(key);
        return index < Size ? &values_[index] : nullptr;
    }

private:
    std::array<Value, Size> values_{};
};
} // namespace beyond_the_stars::foundation_detail
