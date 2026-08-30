#pragma once

#include <cstdint>
#include <limits>

namespace beyond_the_stars {

/// Non-owning slot-map handle that detects stale indices after slot reuse.
///
/// Registries increment a slot's generation when recycling it. Consumers compare both components;
/// the handle does not retain the referenced object and is meaningful only to its issuing registry.
template <typename Tag>
class GenerationalHandle final {
public:
    /// Slot index representation.
    using Index = std::uint32_t;
    /// Slot generation representation. Generation zero is reserved as invalid.
    using Generation = std::uint32_t;

    /// Sentinel used by default-constructed and invalid handles.
    static constexpr Index invalidIndex = std::numeric_limits<Index>::max();

    /// Constructs the invalid handle.
    constexpr GenerationalHandle() noexcept = default;
    /// Constructs a handle from registry-issued components.
    constexpr GenerationalHandle(Index index, Generation generation) noexcept
        : index_(index), generation_(generation) {}

    /// Returns true when both components are representable as a live registry handle.
    /// @note This does not query a registry and therefore cannot prove that the slot is still live.
    [[nodiscard]] constexpr bool valid() const noexcept {
        return index_ != invalidIndex && generation_ != 0;
    }
    /// Enables idiomatic validity checks such as `if (handle)`.
    [[nodiscard]] constexpr explicit operator bool() const noexcept {
        return valid();
    }
    /// Returns the slot index, including invalidIndex for the default handle.
    [[nodiscard]] constexpr Index index() const noexcept {
        return index_;
    }
    /// Returns the slot generation, including zero for the default handle.
    [[nodiscard]] constexpr Generation generation() const noexcept {
        return generation_;
    }

    constexpr bool operator==(const GenerationalHandle&) const noexcept = default;

private:
    Index index_{invalidIndex};
    Generation generation_{};
};

} // namespace beyond_the_stars
