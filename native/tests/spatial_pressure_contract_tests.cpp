#include "spatial_pressure_contract_tests.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/spatial_pressure.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace rgn_test {
namespace {
double scalar(rgn::Vec3 from, rgn::Vec3 to, const rgn::Aabb& bounds) {
    const auto interval = rgn::intersectSegmentAabb(from, to, bounds);
    return interval.hit ? static_cast<double>(rgn::distance(from, to))
                              * static_cast<double>(interval.exit - interval.entry)
                        : 0.;
}
void equal(double actual, double expected) {
    if (std::bit_cast<std::uint64_t>(actual) != std::bit_cast<std::uint64_t>(expected)
        && !(std::isnan(actual) && std::isnan(expected)))
        throw std::runtime_error("prepared pressure differs from scalar interval arithmetic");
}
class RoundingRestore {
public:
    RoundingRestore() : before_(std::fegetround()) {}
    // A saved thread rounding mode belongs to this lexical scope.
    RoundingRestore(const RoundingRestore&) = delete;
    RoundingRestore& operator=(const RoundingRestore&) = delete;
    RoundingRestore(RoundingRestore&&) = delete;
    RoundingRestore& operator=(RoundingRestore&&) = delete;
    ~RoundingRestore() {
        static_cast<void>(std::fesetround(before_));
    }

private:
    int before_;
};
struct Binary32Models {
    std::uint32_t seed{0x73846b21U};
    float next() {
        seed = seed * 1664525U + 1013904223U;
        return std::bit_cast<float>(seed);
    }
    rgn::Vec3 point() {
        return {next(), next(), next()};
    }
};
void extremes() {
    Binary32Models model;
    for (std::size_t i = 0; i < 20000; ++i) {
        const auto from = model.point(), to = model.point();
        rgn::planning_detail::SpatialPressureSegment pressure(from, to);
        for (std::size_t j = 0; j < 3; ++j) {
            auto a = model.point(), b = model.point();
            rgn::Aabb bounds{a, b};
            if (j != 2)
                bounds = {{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)},
                          {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}};
            equal(pressure.lengthThrough(bounds), scalar(from, to, bounds));
        }
    }
}
void transformedModels() {
    using rgn::Aabb;
    using rgn::Vec3;
    for (const float scale : {.001F, 1.F, 1000.F})
        for (const Vec3 shift : {Vec3{}, Vec3{32, -64, 16}})
            for (const auto axes : {std::array{0, 1, 2},
                                    std::array{0, 2, 1},
                                    std::array{1, 0, 2},
                                    std::array{1, 2, 0},
                                    std::array{2, 0, 1},
                                    std::array{2, 1, 0}})
                for (const bool reverse : {false, true}) {
                    const auto transform = [&](Vec3 p) {
                        const std::array values{p.x, p.y, p.z};
                        return shift
                               + Vec3{values[static_cast<std::size_t>(axes[0])],
                                      values[static_cast<std::size_t>(axes[1])],
                                      values[static_cast<std::size_t>(axes[2])]}
                                     * scale;
                    };
                    const auto from = transform({reverse ? 4.F : 0.F, 0, 0});
                    const auto to = transform({reverse ? 0.F : 4.F, 0, 0});
                    rgn::planning_detail::SpatialPressureSegment pressure(from, to);
                    double total{}, reference{};
                    for (const auto region : {Aabb{{1, -1, -1}, {3, 1, 1}},
                                              Aabb{{20, -1, -1}, {30, 1, 1}},
                                              Aabb{{1, -1, -1}, {3, 1, 1}},
                                              Aabb{{4, -1, -1}, {4, 1, 1}}}) {
                        const Aabb bounds{transform(region.min), transform(region.max)};
                        const auto actual = pressure.lengthThrough(bounds);
                        const auto expected = scalar(from, to, bounds);
                        equal(actual, expected);
                        total += actual * 1.25;
                        reference += expected * 1.25;
                    }
                    equal(total, reference);
                }
}
void boundaryModels() {
    using rgn::Aabb;
    using rgn::Vec3;
    for (const float scale :
         {1e-10F, 1.F, 1048576.F, 0x1p62F, 0x1p63F, std::numeric_limits<float>::max()})
        for (const float shift : {0.F, -scale, scale}) {
            const Vec3 from{shift, 0, 0}, to{shift + scale, scale, 0};
            rgn::planning_detail::SpatialPressureSegment pressure(from, to);
            for (const auto face :
                 {from.x,
                  to.x,
                  std::nextafter(to.x, std::numeric_limits<float>::infinity()),
                  std::nextafter(to.x, -std::numeric_limits<float>::infinity())}) {
                const Aabb bounds{{face, -scale, -scale}, {face, scale, scale}};
                equal(pressure.lengthThrough(bounds), scalar(from, to, bounds));
            }
        }
}
} // namespace
void spatialPressureContracts() {
    const RoundingRestore restore;
    for (const auto rounding : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        if (std::fesetround(rounding))
            throw std::runtime_error("cannot exercise pressure rounding contract");
        extremes();
        transformedModels();
        boundaryModels();
    }
}
} // namespace rgn_test
