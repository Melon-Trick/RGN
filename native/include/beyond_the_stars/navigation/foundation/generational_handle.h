#pragma once

#include <cstdint>
#include <limits>

namespace beyond_the_stars {

template <typename Tag>
class GenerationalHandle final {
public:
    using Index = std::uint32_t;
    using Generation = std::uint32_t;

    static constexpr Index invalidIndex = std::numeric_limits<Index>::max();

    constexpr GenerationalHandle() noexcept = default;
    constexpr GenerationalHandle(Index index, Generation generation) noexcept
        : index_(index), generation_(generation) {}

    [[nodiscard]] constexpr bool valid() const noexcept {
        return index_ != invalidIndex && generation_ != 0;
    }
    [[nodiscard]] constexpr explicit operator bool() const noexcept {
        return valid();
    }
    [[nodiscard]] constexpr Index index() const noexcept {
        return index_;
    }
    [[nodiscard]] constexpr Generation generation() const noexcept {
        return generation_;
    }

    constexpr bool operator==(const GenerationalHandle&) const noexcept = default;

private:
    Index index_{invalidIndex};
    Generation generation_{};
};

} // namespace beyond_the_stars
