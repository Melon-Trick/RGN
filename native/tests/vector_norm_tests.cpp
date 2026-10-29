#include <rgn/navigation/foundation/navigation_types.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
using rgn::Vec3;
struct Counts {
    std::size_t cases{};
    std::size_t failures{};
    void check(bool value) noexcept {
        ++cases;
        failures += !value;
    }
};

double oracle(Vec3 value) {
    return std::hypot(double(value.x), double(value.y), double(value.z));
}
bool unit(Vec3 value) {
    return value.finite()
           && std::abs(oracle(value) - 1.) <= 2 * double(std::numeric_limits<float>::epsilon());
}
void axisPowers(Counts& count) {
    // Every binary32 power, including denorm_min and square-overflow inputs.
    for (int exponent = -149; exponent <= 127; ++exponent)
        for (float sign : {-1.F, 1.F})
            for (std::size_t axis = 0; axis < 3; ++axis) {
                std::array<float, 3> components{};
                components[axis] = sign * std::ldexp(1.F, exponent);
                const Vec3 value{components[0], components[1], components[2]};
                std::array<float, 3> expected{};
                expected[axis] = sign;
                count.check(value.length() == std::abs(components[axis])
                            && value.normalized(0) == Vec3{expected[0], expected[1], expected[2]});
            }
}
void mixedPowers(Counts& count) {
    for (int exponent : {-149, -140, -100, -75, -64, -63, -62, -10, 0, 10, 60, 62, 63, 64, 100, 125})
        for (float sign : {-1.F, 1.F})
            for (unsigned permutation = 0; permutation < 3; ++permutation) {
                std::array<float, 3> values{std::ldexp(sign, exponent),
                                           std::ldexp(2.F, exponent), std::ldexp(-3.F, exponent)};
                const Vec3 value{values[permutation], values[(permutation+1)%3], values[(permutation+2)%3]};
                const float expected = static_cast<float>(oracle(value));
                const float ulp = std::nextafter(expected, std::numeric_limits<float>::infinity()) - expected;
                const auto direction = value.normalized(0);
                const double norm = oracle(value);
                count.check(std::abs(value.length()-expected) <= ulp && unit(direction)
                            && std::abs(double(direction.x)-double(value.x)/norm) <= double(std::numeric_limits<float>::epsilon())
                            && std::abs(double(direction.y)-double(value.y)/norm) <= double(std::numeric_limits<float>::epsilon())
                            && std::abs(double(direction.z)-double(value.z)/norm) <= double(std::numeric_limits<float>::epsilon()));
            }
}
void overflowingNorms(Counts& count) {
    const auto largest = std::numeric_limits<float>::max();
    for (const Vec3 value : {Vec3{largest, largest, 0}, Vec3{-largest, largest, largest}})
        count.check(std::isinf(value.length()) && unit(value.normalized(0))
                    && unit(value.normalized(largest)));
}
void epsilonAndZero(Counts& count) {
    for (float epsilon : {0.F, std::numeric_limits<float>::denorm_min(), 1.F, std::numeric_limits<float>::max()})
        count.check(Vec3{}.length() == 0 && Vec3{}.normalized(epsilon) == Vec3{}
                    && Vec3{-0.F, 0.F, -0.F}.normalized(epsilon) == Vec3{});
    for (int exponent : {-149, -100, -63, 0, 63, 100, 127}) {
        const auto magnitude = std::ldexp(1.F, exponent);
        const Vec3 value{magnitude, 0, 0};
        count.check(value.normalized(magnitude) == Vec3{}
                    && value.normalized(std::nextafter(magnitude, 0.F)) == Vec3{1, 0, 0});
    }
}
void ordinaryBits(Counts& count) {
    for (unsigned i = 1; i <= 4096; ++i) {
        const int exponent = static_cast<int>(i%61)-30;
        const Vec3 value{std::ldexp(static_cast<float>(i%17+1), exponent),
                         std::ldexp(-static_cast<float>(i%23+1), exponent),
                         std::ldexp(static_cast<float>(i%29+1), exponent)};
        const float magnitude = std::sqrt(rgn::dot(value, value));
        const auto expected = value/magnitude;
        const auto actual = value.normalized(0);
        count.check(std::bit_cast<std::uint32_t>(value.length()) == std::bit_cast<std::uint32_t>(magnitude)
                    && std::bit_cast<std::uint32_t>(actual.x) == std::bit_cast<std::uint32_t>(expected.x)
                    && std::bit_cast<std::uint32_t>(actual.y) == std::bit_cast<std::uint32_t>(expected.y)
                    && std::bit_cast<std::uint32_t>(actual.z) == std::bit_cast<std::uint32_t>(expected.z));
    }
}
} // namespace

int main() {
    std::array<Counts, 5> counts{};
    axisPowers(counts[0]);
    mixedPowers(counts[1]);
    overflowingNorms(counts[2]);
    epsilonAndZero(counts[3]);
    ordinaryBits(counts[4]);
    bool valid = true;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        std::cout << "vector_norm_category=" << i << " cases=" << counts[i].cases
                  << " failures=" << counts[i].failures << '\n';
        valid = valid && counts[i].failures == 0;
    }
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
