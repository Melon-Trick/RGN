#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wold-style-cast"
    #pragma GCC diagnostic ignored "-Wsign-conversion"
    #pragma GCC diagnostic ignored "-Wundef"
    #if defined(__clang__)
        #pragma GCC diagnostic ignored "-Wimplicit-int-float-conversion"
    #endif
#endif
#include <rgn/world/spatial/spatial_index.h>
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic pop
#endif

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
template <unsigned Dimensions,
          class Word,
          class Coordinate,
          auto Encode,
          auto Decode,
          unsigned CodeBits = std::numeric_limits<Word>::digits>
bool verify(std::uint64_t input) {
    // Complete coordinate groups are the shared domain of the production LUTs.
    constexpr unsigned digits = std::numeric_limits<Word>::digits;
    constexpr unsigned usefulBits = (CodeBits / Dimensions) * Dimensions;
    constexpr Word mask = std::numeric_limits<Word>::max() >> (digits - usefulBits);
    const Word code = static_cast<Word>(input) & mask;
    std::array<Coordinate, Dimensions> expected{}, actual{};
    Word remaining = code;
    Coordinate weight = 1;
    // Independent radix-4/radix-8 oracle; no LUT or bit-interleaving implementation.
    while (remaining != 0) {
        for (auto& coordinate : expected) {
            coordinate = static_cast<Coordinate>(coordinate + (remaining % 2) * weight);
            remaining /= 2;
        }
        weight = static_cast<Coordinate>(weight * 2);
    }
    Word encoded = 0;
    if constexpr (Dimensions == 2) {
        Decode(code, actual[0], actual[1]);
        encoded = Encode(expected[0], expected[1]);
    } else {
        Decode(code, actual[0], actual[1], actual[2]);
        encoded = Encode(expected[0], expected[1], expected[2]);
    }
    if (actual != expected || encoded != code) {
        std::cerr << "Morton LUT mismatch: dimensions=" << Dimensions << " word_bits=" << digits
                  << " coordinate_bits=" << std::numeric_limits<Coordinate>::digits
                  << " code=" << code << " encoded=" << encoded << '\n';
        for (unsigned axis = 0; axis < Dimensions; ++axis)
            std::cerr << "axis=" << axis << " expected=" << expected[axis]
                      << " actual=" << actual[axis] << '\n';
        return false;
    }
    return true;
}

bool verifyAll(std::uint64_t code) {
    return verify<2,
                  std::uint32_t,
                  std::uint16_t,
                  m2D_e_sLUT<std::uint32_t, std::uint16_t>,
                  m2D_d_sLUT<std::uint32_t, std::uint16_t>>(code)
           && verify<2,
                     std::uint64_t,
                     std::uint32_t,
                     m2D_e_sLUT<std::uint64_t, std::uint32_t>,
                     m2D_d_sLUT<std::uint64_t, std::uint32_t>>(code)
           && verify<3,
                     std::uint32_t,
                     std::uint16_t,
                     m3D_e_sLUT<std::uint32_t, std::uint16_t>,
                     m3D_d_sLUT<std::uint32_t, std::uint16_t>>(code)
           && verify<3,
                     std::uint64_t,
                     std::uint32_t,
                     m3D_e_sLUT<std::uint64_t, std::uint32_t>,
                     m3D_d_sLUT<std::uint64_t, std::uint32_t>>(code)
           && verify<2,
                     std::uint_fast32_t,
                     std::uint_fast16_t,
                     morton2D_32_encode,
                     morton2D_32_decode,
                     32>(code)
           && verify<2,
                     std::uint_fast64_t,
                     std::uint_fast32_t,
                     morton2D_64_encode,
                     morton2D_64_decode>(code)
           && verify<3,
                     std::uint_fast32_t,
                     std::uint_fast16_t,
                     morton3D_32_encode,
                     morton3D_32_decode,
                     32>(code)
           && verify<3,
                     std::uint_fast64_t,
                     std::uint_fast32_t,
                     morton3D_64_encode,
                     morton3D_64_decode>(code);
}

template <class Word, class Coordinate>
bool verifyEncode(std::array<Coordinate, 3> coordinate) {
    auto remaining = coordinate;
    Word expected = 0;
    Word weight = 1;
    // Independent radix-8 construction, including the final partial XYZ group.
    // Unsigned narrowing retains exactly the bits representable by Word.
    while (weight != 0) {
        unsigned digit = 0;
        unsigned divisor = 1;
        for (auto& value : remaining) {
            digit += static_cast<unsigned>(value % 2) * divisor;
            value = static_cast<Coordinate>(value / 2);
            divisor *= 2;
        }
        expected = static_cast<Word>(expected + static_cast<Word>(weight * digit));
        weight = static_cast<Word>(weight * 8U);
    }
    const auto actual = m3D_e_sLUT<Word, Coordinate>(coordinate[0], coordinate[1], coordinate[2]);
    if (actual != expected) {
        std::cerr << "Morton encoder mismatch: word_bits=" << std::numeric_limits<Word>::digits
                  << " coordinate_bits=" << std::numeric_limits<Coordinate>::digits
                  << " expected=" << static_cast<std::uint64_t>(expected)
                  << " actual=" << static_cast<std::uint64_t>(actual) << '\n';
        return false;
    }
    return true;
}

bool verifyWidths(std::array<std::uint64_t, 3> coordinate) {
    const auto narrow = [&]<class Coordinate>() {
        return std::array<Coordinate, 3>{static_cast<Coordinate>(coordinate[0]),
                                         static_cast<Coordinate>(coordinate[1]),
                                         static_cast<Coordinate>(coordinate[2])};
    };
    return verifyEncode<std::uint64_t>(coordinate)
           && verifyEncode<std::uint64_t>(narrow.template operator()<std::uint8_t>())
           && verifyEncode<std::uint64_t>(narrow.template operator()<std::uint16_t>())
           && verifyEncode<std::uint64_t>(narrow.template operator()<std::uint32_t>())
           && verifyEncode<std::uint32_t>(narrow.template operator()<std::uint16_t>())
           && verifyEncode<std::uint32_t>(narrow.template operator()<std::uint8_t>());
}
} // namespace

int main() {
    std::size_t inputs = 0;
    const auto check = [&inputs](std::uint64_t code) {
        ++inputs;
        return verifyAll(code);
    };
    for (std::uint64_t code = 0; code < 65536; ++code)
        if (!check(code))
            return EXIT_FAILURE;
    for (unsigned bit = 0; bit < 64; ++bit) {
        const auto code = std::uint64_t{1} << bit;
        if (!check(code) || !check(~code) || !check(code - 1))
            return EXIT_FAILURE;
    }
    std::uint64_t state = 0x243f6a8885a308d3ULL;
    for (unsigned index = 0; index < 250000; ++index) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        if (!check(state))
            return EXIT_FAILURE;
    }
    std::cout << "morton_lut_inputs=" << inputs << " morton_lut_cases=" << inputs * 8 << '\n';

    std::size_t encodeInputs = 0;
    const auto checkEncode = [&encodeInputs](std::array<std::uint64_t, 3> coordinate) {
        ++encodeInputs;
        return verifyWidths(coordinate);
    };
    for (std::uint64_t x = 0; x < 32; ++x)
        for (std::uint64_t y = 0; y < 32; ++y)
            for (std::uint64_t z = 0; z < 32; ++z)
                if (!checkEncode({x, y, z}))
                    return EXIT_FAILURE;
    for (unsigned bit = 0; bit < 64; ++bit) {
        const auto value = std::uint64_t{1} << bit;
        for (unsigned axis = 0; axis < 3; ++axis) {
            std::array<std::uint64_t, 3> coordinate{};
            coordinate[axis] = value;
            if (!checkEncode(coordinate))
                return EXIT_FAILURE;
            coordinate[axis] = ~value;
            if (!checkEncode(coordinate) || !checkEncode({value - 1, value, ~value}))
                return EXIT_FAILURE;
        }
    }
    for (unsigned index = 0; index < 250000; ++index) {
        std::array<std::uint64_t, 3> coordinate{};
        for (auto& value : coordinate) {
            state = state * 6364136223846793005ULL + 1442695040888963407ULL;
            value = state;
        }
        if (!checkEncode(coordinate))
            return EXIT_FAILURE;
    }
    std::cout << "morton_encode_inputs=" << encodeInputs
              << " morton_encode_cases=" << encodeInputs * 6 << '\n';
}
