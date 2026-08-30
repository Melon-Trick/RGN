#pragma once

#include <algorithm>
#include <compare>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <string_view>
#include <utility>
#include <vector>

namespace beyond_the_stars {

template <typename Tag>
class NavigationIdentifier final {
public:
    constexpr NavigationIdentifier() noexcept = default;

    [[nodiscard]] static constexpr NavigationIdentifier fromName(std::string_view name) noexcept {
        if (name.empty())
            return {};
        std::uint64_t value = 14695981039346656037ULL;
        for (const char character : name) {
            value ^= static_cast<std::uint8_t>(static_cast<unsigned char>(character));
            value *= 1099511628211ULL;
        }
        return NavigationIdentifier(value == 0 ? 1 : value);
    }

    [[nodiscard]] static constexpr NavigationIdentifier fromValue(std::uint64_t value) noexcept {
        return NavigationIdentifier(value);
    }

    [[nodiscard]] constexpr std::uint64_t value() const noexcept {
        return value_;
    }

    [[nodiscard]] constexpr bool valid() const noexcept {
        return value_ != 0;
    }

    constexpr auto operator<=>(const NavigationIdentifier&) const noexcept = default;

private:
    explicit constexpr NavigationIdentifier(std::uint64_t value) noexcept : value_(value) {}

    std::uint64_t value_{};
};

template <typename Identifier>
class NavigationIdentifierSet final {
public:
    NavigationIdentifierSet() = default;
    explicit NavigationIdentifierSet(Identifier identifier) {
        static_cast<void>(allow(identifier));
    }
    NavigationIdentifierSet(std::initializer_list<Identifier> identifiers) {
        for (const Identifier identifier : identifiers)
            static_cast<void>(allow(identifier));
    }

    [[nodiscard]] static NavigationIdentifierSet all() noexcept {
        NavigationIdentifierSet result;
        result.allowsAll_ = true;
        return result;
    }

    [[nodiscard]] bool allows(Identifier identifier) const noexcept {
        return identifier.valid()
               && (allowsAll_ || std::binary_search(values_.begin(), values_.end(), identifier));
    }

    [[nodiscard]] bool allow(Identifier identifier) {
        if (!identifier.valid() || allowsAll_)
            return false;
        const auto position = std::lower_bound(values_.begin(), values_.end(), identifier);
        if (position != values_.end() && *position == identifier)
            return false;
        values_.insert(position, identifier);
        return true;
    }

    void intersect(const NavigationIdentifierSet& other) {
        if (other.allowsAll_)
            return;
        if (allowsAll_) {
            *this = other;
            return;
        }
        std::vector<Identifier> intersection;
        intersection.reserve(std::min(values_.size(), other.values_.size()));
        std::set_intersection(values_.begin(),
                              values_.end(),
                              other.values_.begin(),
                              other.values_.end(),
                              std::back_inserter(intersection));
        values_ = std::move(intersection);
    }

    [[nodiscard]] bool empty() const noexcept {
        return !allowsAll_ && values_.empty();
    }

    [[nodiscard]] bool allowsAll() const noexcept {
        return allowsAll_;
    }

    [[nodiscard]] const std::vector<Identifier>& values() const noexcept {
        return values_;
    }

private:
    bool allowsAll_{};
    std::vector<Identifier> values_;
};

} // namespace beyond_the_stars
