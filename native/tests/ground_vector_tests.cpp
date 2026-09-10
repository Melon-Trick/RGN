#include <beyond_the_stars/navigation/ground/build/ground_builder.h>
#include <beyond_the_stars/navigation/ground/query/ground_query_common.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>

namespace {
struct Operations {
    void (*cross)(float*, const float*, const float*);
    float (*dot)(const float*, const float*);
    void (*mad)(float*, const float*, const float*, float);
    void (*add)(float*, const float*, const float*);
    void (*subtract)(float*, const float*, const float*);
    void (*copy)(float*, const float*);
    float (*distanceSquared)(const float*, const float*);
    void (*minimum)(float*, const float*);
    void (*maximum)(float*, const float*);
};

constexpr Operations build{btsGroundBuildVcross,
                           btsGroundBuildVdot,
                           btsGroundBuildVmad,
                           btsGroundBuildVadd,
                           btsGroundBuildVsub,
                           btsGroundBuildVcopy,
                           btsGroundBuildVdistSqr,
                           btsGroundBuildVmin,
                           btsGroundBuildVmax};
constexpr Operations query{btsGroundQueryVcross,
                           btsGroundQueryVdot,
                           btsGroundQueryVmad,
                           btsGroundQueryVadd,
                           btsGroundQueryVsub,
                           btsGroundQueryVcopy,
                           btsGroundQueryVdistSqr,
                           btsGroundQueryVmin,
                           btsGroundQueryVmax};
using Vector = std::array<float, 3>;
using Capture = std::array<std::uint32_t, 59>;

template <class T>
bool endianContract() {
    for (unsigned int pattern = 0; pattern < 65536U; ++pattern) {
        std::array<unsigned char, sizeof(T)> bytes{};
        const unsigned int encoded = pattern | ((pattern ^ 0xffffU) << 16U);
        for (std::size_t index = 0; index < bytes.size(); ++index)
            bytes[index] = static_cast<unsigned char>((encoded >> (index * 8U)) & 0xffU);
        T value = std::bit_cast<T>(bytes);
        btsGroundQuerySwapEndian(&value);
        const auto swapped = std::bit_cast<decltype(bytes)>(value);
        for (std::size_t index = 0; index < bytes.size(); ++index)
            if (swapped[index] != bytes[bytes.size() - index - 1])
                return false;
        btsGroundQuerySwapEndian(&value);
        if (std::bit_cast<decltype(bytes)>(value) != bytes)
            return false;
    }
    return true;
}

bool boundsContracts() {
    struct Interval {
        unsigned short minimum;
        unsigned short maximum;
        unsigned int mask;
    };
    std::array<Interval, 10> intervals{};
    std::size_t count{};
    for (unsigned short minimum = 0; minimum < 4; ++minimum)
        for (unsigned short maximum = minimum; maximum < 4; ++maximum) {
            unsigned int mask{};
            for (unsigned int value = minimum; value <= maximum; ++value)
                mask |= 1U << value;
            intervals[count++] = {minimum, maximum, mask};
        }
    for (unsigned int combination = 0; combination < 1000000U; ++combination) {
        std::array<unsigned short, 3> amin{}, amax{}, bmin{}, bmax{};
        unsigned int remainder = combination;
        bool expected = true;
        for (std::size_t axis = 0; axis < 3; ++axis) {
            const Interval a = intervals[remainder % 10U];
            remainder /= 10U;
            const Interval b = intervals[remainder % 10U];
            remainder /= 10U;
            amin[axis] = a.minimum;
            amax[axis] = a.maximum;
            bmin[axis] = b.minimum;
            bmax[axis] = b.maximum;
            expected = expected && ((a.mask & b.mask) != 0U);
        }
        if (btsGroundQueryOverlapQuantBounds(amin.data(), amax.data(), bmin.data(), bmax.data())
            != expected)
            return false;
        for (float scale : {0.25F, 1.0F, 1024.0F}) {
            Vector fa{}, fax{}, fb{}, fbx{};
            for (std::size_t axis = 0; axis < 3; ++axis) {
                fa[axis] = static_cast<float>(amin[axis]) * scale;
                fax[axis] = static_cast<float>(amax[axis]) * scale;
                fb[axis] = static_cast<float>(bmin[axis]) * scale;
                fbx[axis] = static_cast<float>(bmax[axis]) * scale;
            }
            if (btsGroundQueryOverlapBounds(fa.data(), fax.data(), fb.data(), fbx.data())
                != expected)
                return false;
        }
    }
    Vector amin{0, 0, 0}, amax{1, 1, 1}, bmin{1, 1, 1}, bmax{2, 2, 2};
    // Contact at a corner overlaps; an adjacent representable value opens a gap.
    if (!btsGroundQueryOverlapBounds(amin.data(), amax.data(), bmin.data(), bmax.data()))
        return false;
    bmin[0] = std::nextafter(1.0F, 2.0F);
    if (btsGroundQueryOverlapBounds(amin.data(), amax.data(), bmin.data(), bmax.data()))
        return false;
    bmin[0] = std::numeric_limits<float>::quiet_NaN();
    return btsGroundQueryOverlapBounds(amin.data(), amax.data(), bmin.data(), bmax.data());
}

bool integerContracts() {
    for (unsigned int value = 0; value < 65536U; ++value)
        if (btsGroundQueryIlog2(value)
            != (value == 0 ? 0U : static_cast<unsigned int>(std::bit_width(value)) - 1U))
            return false;
    for (unsigned int bit = 1; bit < 32U; ++bit) {
        const unsigned int value = 1U << bit;
        if (btsGroundQueryIlog2(value - 1U) != bit - 1U || btsGroundQueryIlog2(value) != bit
            || btsGroundQueryIlog2(value + 1U) != bit)
            return false;
    }
    for (int value = -65536; value <= 65536; ++value) {
        const int aligned = value + (4 - value % 4) % 4;
        const int opposite = ((value % 8 + 4) % 8 + 8) % 8;
        if (btsGroundQueryAlign4(value) != aligned || btsGroundQueryOppositeTile(value) != opposite)
            return false;
    }
    for (int value : {std::numeric_limits<int>::min(),
                      std::numeric_limits<int>::min() + 1,
                      std::numeric_limits<int>::max() - 4,
                      std::numeric_limits<int>::max() - 3})
        if (btsGroundQueryAlign4(value) != value + (4 - value % 4) % 4)
            return false;
    for (int value : {std::numeric_limits<int>::min(),
                      std::numeric_limits<int>::min() + 1,
                      std::numeric_limits<int>::max() - 4})
        if (btsGroundQueryOppositeTile(value) != ((value % 8 + 4) % 8 + 8) % 8)
            return false;
    for (unsigned int bit = 0; bit < 32U; ++bit) {
        const unsigned int value = 1U << bit;
        if (btsGroundQueryNextPow2(value) != value
            || (bit > 1 && btsGroundQueryNextPow2(value - 1U) != value)
            || btsGroundQueryNextPow2(value + 1U) != (value << 1U))
            return false;
    }
    return btsGroundQueryNextPow2(0U) == 0U
           && btsGroundQueryNextPow2(std::numeric_limits<unsigned int>::max()) == 0U
           && btsGroundQueryIlog2(std::numeric_limits<unsigned int>::max()) == 31U
           && endianContract<unsigned short>() && endianContract<short>()
           && endianContract<unsigned int>() && endianContract<int>() && endianContract<float>();
}

Capture evaluate(const Operations& operations, Vector a, Vector b, float scale) {
    Capture result{};
    std::size_t offset{};
    const auto append = [&](float value) {
        result[offset++] = std::bit_cast<std::uint32_t>(value);
    };
    Vector cross{};
    // Cross product requires a separate destination; do not broaden its aliasing contract.
    operations.cross(cross.data(), a.data(), b.data());
    for (float value : cross)
        append(value);
    append(operations.dot(a.data(), b.data()));
    append(operations.distanceSquared(a.data(), b.data()));
    for (int alias = -1; alias <= 1; ++alias) {
        const auto capture = [&](auto operation) {
            Vector lhs = a;
            Vector rhs = b;
            Vector separate = a;
            float* destination = alias < 0 ? separate.data() : alias == 0 ? lhs.data() : rhs.data();
            operation(destination, lhs.data(), rhs.data());
            for (std::size_t axis = 0; axis < 3; ++axis)
                append(destination[axis]);
        };
        capture([&](float* dest, const float* lhs, const float* rhs) {
            operations.mad(dest, lhs, rhs, scale);
        });
        capture(operations.add);
        capture(operations.subtract);
        capture([&](float* dest, const float* lhs, const float*) { operations.copy(dest, lhs); });
        capture(
            [&](float* dest, const float*, const float* rhs) { operations.minimum(dest, rhs); });
        capture(
            [&](float* dest, const float*, const float* rhs) { operations.maximum(dest, rhs); });
    }
    if (offset != result.size())
        std::abort();
    return result;
}
} // namespace

int main(int argc, char** argv) {
    if (!integerContracts() || !boundsContracts())
        return EXIT_FAILURE;
    std::ofstream output;
    if (argc > 1) {
        output.open(argv[1], std::ios::binary);
        if (!output)
            return EXIT_FAILURE;
    }
    std::size_t cases{};
    const auto compare = [&](Vector a, Vector b, float scale) {
        const Capture expected = evaluate(build, a, b, scale);
        if (expected != evaluate(query, a, b, scale)) {
            std::cerr << "builder/query vector mismatch at case " << cases << '\n';
            return false;
        }
        if (output.is_open())
            output.write(reinterpret_cast<const char*>(expected.data()), sizeof(expected));
        ++cases;
        return true;
    };
    std::uint32_t state = 0x9316AC27U;
    const auto sample = [&]() {
        state = state * 1664525U + 1013904223U;
        return static_cast<float>(static_cast<int>(state % 20001U) - 10000) / 100.0F;
    };
    for (const float magnitude : {0.001F, 1.0F, 10000.0F}) {
        for (int index = 0; index < 10000; ++index) {
            Vector a{};
            Vector b{};
            for (std::size_t axis = 0; axis < 3; ++axis) {
                a[axis] = sample() * magnitude;
                b[axis] = sample() * magnitude;
            }
            if (!compare(a, b, sample()))
                return EXIT_FAILURE;
        }
    }
    for (float value : {0.0F,
                        -0.0F,
                        std::numeric_limits<float>::denorm_min(),
                        std::numeric_limits<float>::min(),
                        std::numeric_limits<float>::max(),
                        std::numeric_limits<float>::infinity(),
                        -std::numeric_limits<float>::infinity(),
                        std::numeric_limits<float>::quiet_NaN()}) {
        if (!compare({value, -0.0F, 1.0F}, {0.0F, value, -1.0F}, value))
            return EXIT_FAILURE;
    }
    // Independent anchors for orientation, accumulation and squared distance.
    const Capture anchor = evaluate(build, {1, 2, 3}, {4, 5, 6}, 2);
    const std::array<float, 5> expected{-3, 6, -3, 32, 27};
    for (std::size_t index = 0; index < expected.size(); ++index)
        if (anchor[index] != std::bit_cast<std::uint32_t>(expected[index]))
            return EXIT_FAILURE;
    if (output.is_open()) {
        output.flush();
        if (!output)
            return EXIT_FAILURE;
    }
    std::cout << "cases=" << cases << " components=" << cases * Capture{}.size() << '\n';
    return cases == 30008 ? EXIT_SUCCESS : EXIT_FAILURE;
}
