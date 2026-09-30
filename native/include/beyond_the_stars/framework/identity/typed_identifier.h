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

/// Strongly typed, deterministic 64-bit identifier for an application-defined concept.
///
/// Different Tag types cannot be mixed accidentally. Value zero is reserved as invalid. Named
/// identifiers use FNV-1a so the same UTF-8 byte sequence produces the same value in every process;
/// this is a stable identifier mechanism, not a cryptographic hash and collisions must be treated
/// as configuration errors by registries.
template <typename Tag>
class NavigationIdentifier final {
public:
    /// Phantom type that separates otherwise identical identifier families at compile time.
    ///
    /// Tag is intentionally not stored: each template instantiation remains a zero-overhead,
    /// distinct C++ type while retaining the same 64-bit runtime representation.
    using TagType = Tag;

    /// Constructs the invalid identifier.
    constexpr NavigationIdentifier() noexcept = default;

    /// Derives a deterministic identifier from a non-empty, application-owned name.
    /// @param name Stable case-sensitive name. The bytes are hashed without normalization.
    /// @return Invalid for an empty name; otherwise a nonzero deterministic identifier.
    [[nodiscard]] static constexpr NavigationIdentifier fromName(std::string_view name) noexcept {
        if (name.empty())
            return {};
        std::uint64_t value = 14695981039346656037ULL;
        for (const char character : name) {
            value ^= static_cast<unsigned char>(character);
            value *= 1099511628211ULL;
        }
        return NavigationIdentifier(value == 0 ? 1 : value);
    }

    /// Reconstructs an identifier from its serialized or foreign-language representation.
    /// @param value Raw value; zero deliberately reconstructs the invalid identifier.
    [[nodiscard]] static constexpr NavigationIdentifier fromValue(std::uint64_t value) noexcept {
        return NavigationIdentifier(value);
    }

    /// Returns the stable raw representation used for persistence and ABI boundaries.
    [[nodiscard]] constexpr std::uint64_t value() const noexcept {
        return value_;
    }

    /// Returns whether this identifier may participate in registries and allow-lists.
    [[nodiscard]] constexpr bool valid() const noexcept {
        return value_ != 0;
    }

    constexpr auto operator<=>(const NavigationIdentifier&) const noexcept = default;

private:
    explicit constexpr NavigationIdentifier(std::uint64_t value) noexcept : value_(value) {}

    std::uint64_t value_{};
};

/// Sorted allow-list for one strongly typed identifier family.
///
/// The explicit "all" state differs from an empty set: an empty set rejects everything, while
/// all() accepts every valid identifier. Stored values remain sorted and unique, making reads
/// deterministic and allocation-free.
template <typename Identifier>
class NavigationIdentifierSet final {
public:
    /// Constructs a set that rejects every identifier.
    NavigationIdentifierSet() = default;
    /// Constructs a set containing one valid identifier, or empty when it is invalid.
    explicit NavigationIdentifierSet(Identifier identifier) {
        static_cast<void>(allow(identifier));
    }
    /// Constructs a sorted unique set from the supplied identifiers; invalid values are ignored.
    NavigationIdentifierSet(std::initializer_list<Identifier> identifiers) {
        for (const Identifier identifier : identifiers)
            static_cast<void>(allow(identifier));
    }

    /// Constructs a set that accepts every valid identifier without storing individual values.
    [[nodiscard]] static NavigationIdentifierSet all() noexcept {
        NavigationIdentifierSet result;
        result.allowsAll_ = true;
        return result;
    }

    /// Tests membership. Invalid identifiers are always rejected, including by an all-set.
    [[nodiscard]] bool allows(Identifier identifier) const noexcept {
        return identifier.valid()
               && (allowsAll_ || std::binary_search(values_.begin(), values_.end(), identifier));
    }

    /// Adds one identifier while preserving sorted uniqueness.
    /// @return true only when a valid value was newly inserted.
    [[nodiscard]] bool allow(Identifier identifier) {
        if (!identifier.valid() || allowsAll_)
            return false;
        const auto position = std::lower_bound(values_.begin(), values_.end(), identifier);
        if (position != values_.end() && *position == identifier)
            return false;
        values_.insert(position, identifier);
        return true;
    }

    /// Replaces this set with its logical intersection with @p other.
    ///
    /// The all-state acts as the universal set and is preserved only when both operands allow all.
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

    /// Returns true when this set rejects every identifier.
    [[nodiscard]] bool empty() const noexcept {
        return !allowsAll_ && values_.empty();
    }

    /// Returns true when this set accepts every valid identifier.
    [[nodiscard]] bool allowsAll() const noexcept {
        return allowsAll_;
    }

    /// Returns the sorted explicit values. An all-set intentionally returns an empty vector.
    [[nodiscard]] const std::vector<Identifier>& values() const noexcept {
        return values_;
    }

private:
    bool allowsAll_{};
    std::vector<Identifier> values_;
};

} // namespace beyond_the_stars
