#pragma once

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <limits>
#include <ostream>
#include <span>

namespace beyond_the_stars::detail {

class LittleEndianWriter final {
public:
    explicit LittleEndianWriter(std::ostream& output) noexcept
        : output_(output) {}

    [[nodiscard]] bool bytes(std::span<const char> value) {
        if (value.size() > static_cast<std::size_t>(
                               std::numeric_limits<std::streamsize>::max()))
            return false;
        output_.write(value.data(), static_cast<std::streamsize>(value.size()));
        return static_cast<bool>(output_);
    }

    [[nodiscard]] bool u8(std::uint8_t value) {
        output_.put(static_cast<char>(value));
        return static_cast<bool>(output_);
    }

    [[nodiscard]] bool u32(std::uint32_t value) {
        for (unsigned shift = 0; shift < 32; shift += 8)
            output_.put(static_cast<char>(value >> shift));
        return static_cast<bool>(output_);
    }

    [[nodiscard]] bool u64(std::uint64_t value) {
        for (unsigned shift = 0; shift < 64; shift += 8)
            output_.put(static_cast<char>(value >> shift));
        return static_cast<bool>(output_);
    }

    [[nodiscard]] bool i32(std::int32_t value) {
        return u32(std::bit_cast<std::uint32_t>(value));
    }

    [[nodiscard]] bool f32(float value) {
        return u32(std::bit_cast<std::uint32_t>(value));
    }

    [[nodiscard]] bool count(std::size_t value) {
        return value <= std::numeric_limits<std::uint32_t>::max() &&
               u32(static_cast<std::uint32_t>(value));
    }

    [[nodiscard]] bool valid() const noexcept {
        return static_cast<bool>(output_);
    }

private:
    std::ostream& output_;
};

class LittleEndianReader final {
public:
    explicit LittleEndianReader(std::istream& input) noexcept
        : input_(input) {}

    [[nodiscard]] bool bytes(std::span<char> value) {
        if (value.size() > static_cast<std::size_t>(
                               std::numeric_limits<std::streamsize>::max()))
            return false;
        input_.read(value.data(), static_cast<std::streamsize>(value.size()));
        return static_cast<bool>(input_);
    }

    [[nodiscard]] bool u8(std::uint8_t& value) {
        const int byte = input_.get();
        if (byte == std::char_traits<char>::eof()) return false;
        value = static_cast<std::uint8_t>(static_cast<unsigned char>(byte));
        return true;
    }

    [[nodiscard]] bool u32(std::uint32_t& value) {
        value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8) {
            std::uint8_t byte{};
            if (!u8(byte)) return false;
            value |= static_cast<std::uint32_t>(byte) << shift;
        }
        return true;
    }

    [[nodiscard]] bool u64(std::uint64_t& value) {
        value = 0;
        for (unsigned shift = 0; shift < 64; shift += 8) {
            std::uint8_t byte{};
            if (!u8(byte)) return false;
            value |= static_cast<std::uint64_t>(byte) << shift;
        }
        return true;
    }

    [[nodiscard]] bool i32(std::int32_t& value) {
        std::uint32_t bits{};
        if (!u32(bits)) return false;
        value = std::bit_cast<std::int32_t>(bits);
        return true;
    }

    [[nodiscard]] bool f32(float& value, bool requireFinite = true) {
        std::uint32_t bits{};
        if (!u32(bits)) return false;
        value = std::bit_cast<float>(bits);
        return !requireFinite || std::isfinite(value);
    }

    [[nodiscard]] bool valid() const noexcept {
        return static_cast<bool>(input_);
    }

private:
    std::istream& input_;
};

} // namespace beyond_the_stars::detail
