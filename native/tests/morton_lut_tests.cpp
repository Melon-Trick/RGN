#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wold-style-cast"
    #pragma GCC diagnostic ignored "-Wsign-conversion"
    #pragma GCC diagnostic ignored "-Wundef"
    #if defined(__clang__)
        #pragma GCC diagnostic ignored "-Wimplicit-int-float-conversion"
    #endif
#endif
#include <beyond_the_stars/world/spatial/spatial_index.h>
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
}
