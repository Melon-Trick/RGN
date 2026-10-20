#pragma once

#include <rgn/framework/math/projected_line_separation.h>
#include <rgn/framework/math/timed_linear_separation.h>

#include <array>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "binary64_interval_fixture.h"

#if defined(__SSE__) || defined(_M_X64)
    #include <xmmintrin.h>
#endif

namespace framework_test::projected_line {
using Point = std::array<double, 3>;
using rgn::framework_detail::separatedFromProjectedLine;

inline bool checked(const Point& from, const Point& to, const Point& point, double radius) {
    const auto certified = separatedFromProjectedLine(from, to, point, radius);
    if (certified) {
        const auto exact = rgn::framework_detail::compareTimedLinearSeparationExact(
            {from, 0}, {to, 1}, {point, 0}, {point, 1}, radius);
        if (!exact || *exact <= 0)
            throw std::runtime_error("projected bound must prove strict primitive separation");
    }
    return certified;
}
inline void contacts() {
    for (int power : {-20, 0, 20})
        for (unsigned plane = 0; plane < 3; ++plane)
            for (unsigned turn = 0; turn < 4; ++turn) {
                const auto scale = std::ldexp(1., power);
                const auto pose = [&](Point point) {
                    for (unsigned i = 0; i < turn; ++i)
                        point = {-point[1], point[0], point[2]};
                    for (unsigned i = 0; i < plane; ++i)
                        point = {point[2], point[0], point[1]};
                    for (auto& value : point)
                        value *= scale;
                    return point;
                };
                const auto from = pose({-3, -4, 0}), to = pose({3, 4, 0});
                const auto point = pose({4, -3, 0});
                const auto radius = 5 * scale;
                if (!checked(from, to, point, 4 * scale) || checked(from, to, point, radius)
                    || checked(from,
                               to,
                               point,
                               std::nextafter(radius, std::numeric_limits<double>::infinity())))
                    throw std::runtime_error("outside/tangent/interior projected contact");
                checked(from, to, point, std::nextafter(radius, 0.));
                if (checked(from, from, point, 0) || checked(from, to, from, 0))
                    throw std::runtime_error("degenerate or collinear bound cannot certify");
            }
}
inline void primitiveCampaign() {
    std::uint64_t seed = 841091;
    const auto random = [&] {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<double>(static_cast<std::int32_t>(seed >> 32)) / 1048576.;
    };
    std::size_t certificates{};
    constexpr std::size_t samples = 30000;
    for (std::size_t i = 0; i < samples; ++i) {
        const auto scale = std::ldexp(1., static_cast<int>(i % 241) - 120);
        Point from{}, to{}, point{};
        for (std::size_t axis = 0; axis < from.size(); ++axis) {
            from[axis] = random() * scale;
            to[axis] = random() * scale;
            point[axis] = random() * scale;
        }
        certificates += checked(from, to, point, std::abs(random()) * scale / 8);
    }
    if (certificates == 0)
        throw std::runtime_error("projected primitive campaign never reached a positive proof");
    std::cout << "projected line primitives=" << samples << " certificates=" << certificates
              << '\n';
}
inline void extremes() {
    for (int power : {-1074, -1022, -500, 0, 500, 1023}) {
        const auto scale = std::ldexp(1., power);
        const Point from{-scale, -scale, 0}, to{scale, scale, 0}, point{scale, -scale, 0};
        checked(from, to, point, scale / 4);
        checked(to, from, point, 0);
    }
    const auto huge = std::numeric_limits<double>::max();
    for (double radius : {0., 1., huge})
        checked({-huge, 0, 0}, {huge, 0, 0}, {0, 1, 0}, radius);
}
inline void invalid() {
    const Point from{-4, -4, 0}, to{4, 4, 0}, point{2, -2, 0};
    for (double value :
         {-1., std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})
        if (separatedFromProjectedLine(from, to, point, value))
            throw std::runtime_error("invalid projected radius certified");
    for (double value : {std::numeric_limits<double>::infinity(),
                         -std::numeric_limits<double>::infinity(),
                         std::numeric_limits<double>::quiet_NaN()})
        for (std::size_t axis = 0; axis < from.size(); ++axis) {
            auto changed = point;
            changed[axis] = value;
            if (separatedFromProjectedLine(changed, to, point, 1)
                || separatedFromProjectedLine(from, changed, point, 1)
                || separatedFromProjectedLine(from, to, changed, 1))
                throw std::runtime_error("invalid projected point certified");
        }
}
inline void environments() {
    binary64_interval::Environment restore;
    const Point from{-4, -4, 0}, to{4, 4, 0}, point{2, -2, 0};
    for (int rounding : {FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        if (std::fesetround(rounding) != 0)
            continue;
        if (separatedFromProjectedLine(from, to, point, .2) || std::fegetround() != rounding)
            throw std::runtime_error("unsupported rounding must decline without mutation");
    }
    std::fesetround(FE_TONEAREST);
#if defined(__SSE__) || defined(_M_X64)
    const unsigned original = _mm_getcsr();
    constexpr unsigned flushToZero = 1U << 15U, denormalsAreZero = 1U << 6U;
    for (unsigned mode : {flushToZero, denormalsAreZero, flushToZero | denormalsAreZero}) {
        _mm_setcsr(original | mode);
        const auto admitted = _mm_getcsr();
        const auto supported = rgn::framework_detail::NonnegativeFloatBounds::supported();
        const auto certified = separatedFromProjectedLine(from, to, point, .2);
        const auto after = _mm_getcsr();
        _mm_setcsr(original);
        if ((!supported && certified)
            || (admitted & (flushToZero | denormalsAreZero))
                   != (after & (flushToZero | denormalsAreZero)))
            throw std::runtime_error("unsupported subnormals must decline without mutation");
    }
#endif
}
inline void verify() {
    contacts();
    primitiveCampaign();
    extremes();
    invalid();
    environments();
}
} // namespace framework_test::projected_line
