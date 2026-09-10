#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wold-style-cast"
    #pragma GCC diagnostic ignored "-Wsign-conversion"
    #pragma GCC diagnostic ignored "-Wundef"
    #if defined(__clang__)
        #pragma GCC diagnostic ignored "-Wimplicit-int-float-conversion"
    #endif
#endif
#include <beyond_the_stars/world/spatial/spatial_index_3d.h>
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC diagnostic pop
#endif

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
template <class Word>
bool check(Word code) {
    std::array<std::uint32_t, 3> expected{};
    Word remaining = code;
    std::uint32_t weight = 1;
    // Independent base-8 oracle: each octal digit contributes one bit per axis.
    while (remaining != 0) {
        const auto digit = static_cast<unsigned>(remaining % 8);
        for (unsigned axis = 0, divisor = 1; axis < 3; ++axis, divisor *= 2)
            expected[axis] += ((digit / divisor) % 2) * weight;
        remaining /= 8;
        weight *= 2;
    }
    std::array<std::uint32_t, 3> full{}, early{}, lut{};
    m3D_d_for(code, full[0], full[1], full[2]);
    m3D_d_for_ET(code, early[0], early[1], early[2]);
    if (full != expected || early != expected)
        return false;
    // The production LUT encodes complete XYZ triplets (30/63 useful bits).
    constexpr unsigned usefulBits = (std::numeric_limits<Word>::digits / 3) * 3;
    const Word mask = (Word{1} << usefulBits) - 1;
    m3D_d_LUT(static_cast<Word>(code & mask), lut[0], lut[1], lut[2]);
    m3D_d_for(static_cast<Word>(code & mask), full[0], full[1], full[2]);
    return lut == full;
}
} // namespace

int main() {
    std::size_t cases = 0;
    const auto verify = [&cases](auto code) {
        ++cases;
        if (!check(code)) {
            std::cerr << "Morton decoder mismatch: " << code << '\n';
            return false;
        }
        return true;
    };
    for (std::uint32_t code = 0; code < 65536; ++code)
        if (!verify(code) || !verify(static_cast<std::uint64_t>(code)))
            return EXIT_FAILURE;
    for (unsigned bit = 0; bit < 64; ++bit) {
        const auto code = std::uint64_t{1} << bit;
        if (!verify(code) || !verify(~code))
            return EXIT_FAILURE;
        if (bit < 32
            && (!verify(static_cast<std::uint32_t>(code))
                || !verify(~static_cast<std::uint32_t>(code))))
            return EXIT_FAILURE;
    }
    std::uint64_t state = 0x9e3779b97f4a7c15ULL;
    for (unsigned index = 0; index < 500000; ++index) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        if (!verify(state) || !verify(static_cast<std::uint32_t>(state)))
            return EXIT_FAILURE;
    }
    std::cout << "morton_cases=" << cases << '\n';
}
