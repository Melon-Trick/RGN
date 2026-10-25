#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/clearance/voxel_obstacle_distance.h>
#include <rgn/world/geometry/voxel_grid_geometry.h>
#include <rgn/world/spatial/voxel_page_layout.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cerrno>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {

struct CountedOccupancy {
    rgn::Int3 dimensions;
    std::vector<rgn::Int3> obstacles;
    std::vector<bool> cells;
    mutable std::uint64_t probes{};
    mutable std::uint64_t rowProbes{};
    mutable rgn::Int3 lastRow{};

    // Fixture contract: nonnegative dimensions/cells, in-bounds cells and a total
    // count representable in size_t. Widen operands before all products/sums;
    // the final cast alone would leave signed int32 arithmetic able to overflow.
    [[nodiscard]] static std::size_t cellCount(rgn::Int3 size) noexcept {
        return static_cast<std::size_t>(size.x) * static_cast<std::size_t>(size.y)
               * static_cast<std::size_t>(size.z);
    }
    [[nodiscard]] static std::size_t cellIndex(rgn::Int3 size, rgn::Int3 cell) noexcept {
        return (static_cast<std::size_t>(cell.z) * static_cast<std::size_t>(size.y)
                + static_cast<std::size_t>(cell.y))
                   * static_cast<std::size_t>(size.x)
               + static_cast<std::size_t>(cell.x);
    }

    explicit CountedOccupancy(rgn::Int3 size)
        : dimensions(size), cells(cellCount(size)) {}

    void insert(rgn::Int3 cell) {
        const auto index = cellIndex(dimensions, cell);
        if (!cells[index])
            obstacles.push_back(cell);
        cells[index] = true;
    }
    [[nodiscard]] bool empty() const noexcept {
        return obstacles.empty();
    }
    [[nodiscard]] bool occupied(rgn::Int3 cell) const noexcept {
        ++probes;
        return cells[cellIndex(dimensions, cell)];
    }
    [[nodiscard]] rgn::VoxelPageLayout::RowMask occupiedRowMask(rgn::Int3 row) const noexcept {
        ++rowProbes;
        lastRow = row;
        rgn::VoxelPageLayout::RowMask mask{};
        for (std::int32_t x = 0; x < rgn::VoxelPageLayout::width; ++x) {
            const auto cellX = row.x + x;
            if (cellX < dimensions.x && cells[cellIndex(dimensions, {cellX, row.y, row.z})])
                mask |= static_cast<rgn::VoxelPageLayout::RowMask>(1U << x);
        }
        return mask;
    }
};
static_assert(rgn::detail::ReadonlyVoxelOccupancy<CountedOccupancy>);

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

// Retained original public formulas, independent of the inline candidate ports.
// Keep these as the numeric oracle even when the exported facade delegates.
rgn::Vec3 originalClosest(rgn::Aabb bounds, rgn::Vec3 point) {
    return {std::clamp(point.x, bounds.min.x, bounds.max.x),
            std::clamp(point.y, bounds.min.y, bounds.max.y),
            std::clamp(point.z, bounds.min.z, bounds.max.z)};
}
float originalSquaredDistance(rgn::Vec3 a, rgn::Vec3 b) {
    const auto delta = a - b;
    return rgn::dot(delta, delta);
}
float originalDistance(rgn::Vec3 a, rgn::Vec3 b) {
    return std::sqrt(originalSquaredDistance(a, b));
}

// Independent oracle enumerates the occupied boxes, never the candidate's rows.
float oracle(rgn::Vec3 point,
             rgn::Int3 cell,
             float maximum,
             float size,
             rgn::Vec3 origin,
             const CountedOccupancy& occupancy) {
    const auto radius = static_cast<std::int32_t>(std::ceil(maximum / size)) + 1;
    float result = maximum;
    for (const auto obstacle : occupancy.obstacles) {
        if (std::abs(obstacle.x - cell.x) > radius || std::abs(obstacle.y - cell.y) > radius
            || std::abs(obstacle.z - cell.z) > radius)
            continue;
        result = std::min(
            result,
            originalDistance(
                point,
                originalClosest(rgn::detail::gridVoxelBounds(origin, size, obstacle), point)));
    }
    return result;
}

bool differential() {
    using namespace rgn;
    constexpr Int3 dimensions{9, 11, 7};
    std::uint32_t random = 73;
    const auto next = [&] {
        random = random * 1664525U + 1013904223U;
        return random;
    };
    std::uint64_t checked{};
    // Ordinary, non-dyadic, underflowing and overflowing squared distances. These
    // are kernel units; public Volume admission is exercised by historical tests.
    for (const float size : {0x1p-80F, 0x1p-60F, .015625F, .1F, 1.F, 3.7F, 128.F, 0x1p60F}) {
        for (const bool translated : {false, true}) {
            const Vec3 origin = translated ? Vec3{13, -7, 29} * size : Vec3{};
            for (const int density : {0, 1, 3, 9}) {
                CountedOccupancy occupancy(dimensions);
                for (int z = 0; z < dimensions.z; ++z)
                    for (int y = 0; y < dimensions.y; ++y)
                        for (int x = 0; x < dimensions.x; ++x)
                            if (density && next() % static_cast<unsigned>(density * 5) == 0)
                                occupancy.insert({x, y, z});
                for (int trial = 0; trial < 200; ++trial) {
                    const Int3 cell{static_cast<int>(next() % 9),
                                    static_cast<int>(next() % 11),
                                    static_cast<int>(next() % 7)};
                    const float fraction = trial % 4 == 0   ? .5F
                                           : trial % 4 == 1 ? 0.F
                                           : trial % 4 == 2 ? .999999F
                                                            : .3125F;
                    const Vec3 point = origin
                                       + Vec3{static_cast<float>(cell.x) + fraction,
                                              static_cast<float>(cell.y) + fraction,
                                              static_cast<float>(cell.z) + fraction}
                                             * size;
                    const auto bounds = Aabb{origin, origin + Vec3{9, 11, 7} * size};
                    const float maximum = std::min({3.125F * size,
                                                    point.x - bounds.min.x,
                                                    bounds.max.x - point.x,
                                                    point.y - bounds.min.y,
                                                    bounds.max.y - point.y,
                                                    point.z - bounds.min.z,
                                                    bounds.max.z - point.z});
                    for (const float limit :
                         {maximum, std::nextafter(maximum, 0.F), maximum * .25F}) {
                        const float expected = oracle(point, cell, limit, size, origin, occupancy);
                        const float actual = detail::voxelObstacleDistance(
                            point, cell, limit, size, dimensions, origin, occupancy);
                        if (!require(std::bit_cast<std::uint32_t>(actual)
                                         == std::bit_cast<std::uint32_t>(expected),
                                     "clearance must match the occupied-box oracle bit for bit"))
                            return false;
                        ++checked;
                    }
                }
                std::reverse(occupancy.obstacles.begin(), occupancy.obstacles.end());
                const Vec3 point = origin + Vec3{4.5F, 5.5F, 3.5F} * size;
                const float expected = oracle(point, {4, 5, 3}, 3 * size, size, origin, occupancy);
                if (!require(detail::voxelObstacleDistance(
                                 point, {4, 5, 3}, 3 * size, size, dimensions, origin, occupancy)
                                 == expected,
                             "obstacle enumeration order must not change clearance"))
                    return false;
            }
        }
    }
    std::cout << "bit_exact_queries=" << checked << '\n';
    return true;
}

bool pruningAndTransitions() {
    using namespace rgn;
    constexpr Int3 dimensions{33, 33, 33};
    constexpr Int3 cell{16, 16, 16};
    constexpr Vec3 point{16.5F, 16.5F, 16.5F};
    CountedOccupancy empty(dimensions);
    bool ok =
        require(detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, empty) == 12.F
                    && empty.probes == 0,
                "empty snapshot must require no occupancy probes");
    empty.insert({16, 17, 16});
    const auto snapshot = empty;
    const float result =
        detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, empty);
    // Before row pruning this performs 27^3 occupied() calls (19,683). The bound
    // allows fewer than half without depending on elapsed time or machine speed.
    ok &= require(result == .5F && empty.probes < 19683 / 2,
                  "a nearby obstacle must prune provably irrelevant rows");
    std::cout << "nearby_obstacle_probes=" << empty.probes << " exhaustive_probes=19683\n";
    ok &= require(empty.probes == 0 && empty.rowProbes < 6737 / 2,
                  "page masks must replace per-cell occupancy probes in exact clearance");
    std::cout << "nearby_obstacle_row_probes=" << empty.rowProbes << '\n';
    ok &= require(empty.lastRow.z == cell.z && empty.lastRow.y == cell.y + 1,
                  "a reduced distance must refresh the bound before visiting later rows");
    empty = CountedOccupancy(dimensions);
    ok &= require(
        detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, empty) == 12.F
            && detail::voxelObstacleDistance(point, cell, 12.F, 1.F, dimensions, {}, snapshot)
                   == .5F,
        "different borrowed snapshots must not share a cached verdict");
    // Equality must not make a nextafter-sized improvement disappear.
    for (const float maximum : {.5F, std::nextafter(.5F, 1.F), std::nextafter(.5F, 0.F)})
        ok &= require(
            detail::voxelObstacleDistance(point, cell, maximum, 1.F, dimensions, {}, snapshot)
                == std::min(maximum, .5F),
            "inclusive row bound must retain rounded ties");
    return ok;
}

bool roundedBounds() {
    const auto initialRounding = std::fegetround();
    bool ok = true;
    std::uint32_t random = 953;
    std::uint64_t checked{};
    const auto next = [&] {
        random = random * 1664525U + 1013904223U;
        return std::bit_cast<float>(random & 0x7fffffffU);
    };
    const auto check = [&](float squared, float threshold) {
        if (!std::isfinite(threshold))
            return;
        ok &= require(
            rgn::geometry_detail::RoundedDistanceThreshold(threshold).reachedBySquaredNorm(squared)
                == (std::sqrt(squared) >= threshold),
            "squared rejection must preserve the rounded-root decision");
        ++checked;
    };
    for (const auto rounding : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        ok &= require(std::fesetround(rounding) == 0, "rounding mode must be available");
        for (int i = 0; i < 100000; ++i) {
            const float squared = next();
            check(squared, next());
            const float root = std::sqrt(squared);
            check(squared, root);
            check(squared, std::nextafter(root, 0.F));
            check(squared, std::nextafter(root, std::numeric_limits<float>::infinity()));
        }
        for (const float threshold : {0.F,
                                      std::numeric_limits<float>::denorm_min(),
                                      std::numeric_limits<float>::min(),
                                      .1F,
                                      .5F,
                                      1.F,
                                      std::numeric_limits<float>::max()}) {
            for (const float squared : {0.F,
                                        std::numeric_limits<float>::denorm_min(),
                                        std::numeric_limits<float>::min(),
                                        threshold * threshold,
                                        std::numeric_limits<float>::max(),
                                        std::numeric_limits<float>::infinity()})
                check(squared, threshold);
        }
    }
    ok &= require(std::fesetround(initialRounding) == 0, "restore the caller's rounding mode");
    std::cout << "rounded_root_decisions=" << checked << '\n';
    return ok;
}

bool rowGeometry() {
    using namespace rgn;
    const auto initialRounding = std::fegetround();
    bool ok = true;
    std::uint32_t random = 131;
    std::uint64_t checked{};
    const auto next = [&] {
        random = random * 1664525U + 1013904223U;
        return random;
    };
    for (const int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        ok &= require(std::fesetround(mode) == 0, "rounding mode must be available");
        for (int i = 0; i < 10000; ++i) {
            const float size = std::bit_cast<float>(next() & 0x7fffffffU);
            if (!(size > 0) || !std::isfinite(size))
                continue;
            const Vec3 origin{std::bit_cast<float>(next()),
                              std::bit_cast<float>(next()),
                              std::bit_cast<float>(next())};
            const Int3 row{static_cast<int>(next() % 128),
                           static_cast<int>(next() % 128),
                           static_cast<int>(next() % 128)};
            const auto bounds = detail::gridVoxelBounds(origin, size, row);
            if (!bounds.valid())
                continue;
            for (const Vec3 point : {bounds.min,
                                     bounds.max,
                                     origin,
                                     origin + Vec3{.5F, .25F, .75F} * size,
                                     Vec3{std::bit_cast<float>(next()),
                                          std::bit_cast<float>(next()),
                                          std::bit_cast<float>(next())}}) {
                if (!point.finite())
                    continue;
                auto expected = originalClosest(bounds, point);
                expected.x = point.x;
                const auto actual = detail::gridVoxelRowClosestPoint(origin, size, row, point);
                ok &= require(std::bit_cast<std::array<std::uint32_t, 3>>(actual)
                                  == std::bit_cast<std::array<std::uint32_t, 3>>(expected),
                              "row projection must preserve the rounded box projection");
                const Vec3 displacement = point - actual;
                ok &= require(
                    std::bit_cast<std::uint32_t>(dot(displacement, displacement))
                        == std::bit_cast<std::uint32_t>(originalSquaredDistance(point, expected)),
                    "inline norm must match the public distance kernel bit for bit");
                ++checked;
            }
        }
    }
    ok &= require(std::fesetround(initialRounding) == 0, "restore the caller's rounding mode");
    std::cout << "bit_exact_row_geometry=" << checked << '\n';
    return ok;
}

template <class Operation>
auto invokeLeafGeometry(Operation operation) {
    return operation();
}

bool leafGeometry() {
    using namespace rgn;
    std::fenv_t saved{};
    if (std::fegetenv(&saved))
        return false;
    const int savedError = errno;
    bool ok = true;
    std::uint64_t checked{};
    const auto compare = [&](auto original, auto candidate) {
        // An opaque indirect call is required for each measurement: otherwise
        // identical inline formulas may be CSE'd across feclearexcept even with
        // -frounding-math, hiding the second evaluation's exceptions.
        auto (*volatile expectedCall)(decltype(original)) = invokeLeafGeometry<decltype(original)>;
        auto (*volatile actualCall)(decltype(candidate)) = invokeLeafGeometry<decltype(candidate)>;
        std::feclearexcept(FE_ALL_EXCEPT);
        errno = EDOM;
        const auto expected = expectedCall(original);
        const int flags = std::fetestexcept(FE_ALL_EXCEPT), error = errno;
        std::feclearexcept(FE_ALL_EXCEPT);
        errno = EDOM;
        const auto actual = actualCall(candidate);
        const bool same = [&] {
            if constexpr (sizeof(expected) == sizeof(float))
                return std::bit_cast<std::uint32_t>(actual)
                       == std::bit_cast<std::uint32_t>(expected);
            else
                return std::bit_cast<std::array<std::uint32_t, 3>>(actual)
                       == std::bit_cast<std::array<std::uint32_t, 3>>(expected);
        }();
        const int actualFlags = std::fetestexcept(FE_ALL_EXCEPT), actualError = errno;
        if (!same || flags != actualFlags || error != actualError) {
            if (ok)
                std::cerr << "leaf first mismatch: size=" << sizeof(actual)
                          << " rounding=" << std::fegetround() << " same_bits=" << same
                          << " flags=" << flags << '/' << actualFlags << " errno=" << error << '/'
                          << actualError << '\n';
            ok = false;
        }
        ++checked;
    };
    for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        ok &= require(std::fesetround(mode) == 0, "leaf rounding mode must be available");
        std::uint32_t state = 131;
        const auto scalar = [&] {
            state = state * 1664525U + 1013904223U;
            auto bits = state;
            if ((bits & 0x7f800000U) == 0x7f800000U)
                bits ^= 0x00800000U;
            return std::bit_cast<float>(bits);
        };
        const auto vector = [&] { return Vec3{scalar(), scalar(), scalar()}; };
        for (int i = 0; i < 50000; ++i) {
            const auto a = vector(), b = vector(), point = vector();
            const Aabb box{{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)},
                           {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}};
            compare([&] { return originalClosest(box, point); },
                    [&] { return box.closestPoint(point); });
            compare([&] { return originalDistance(a, b); },
                    [&] { return distance(a, b); });
            compare([&] { return originalSquaredDistance(a, b); },
                    [&] { return distanceSquared(a, b); });
        }
        for (float value : {0.F,
                            -0.F,
                            std::numeric_limits<float>::denorm_min(),
                            std::numeric_limits<float>::min(),
                            std::numeric_limits<float>::max()}) {
            const Vec3 a{value, -value, value}, b{-value, value, -value};
            compare([&] { return originalDistance(a, b); },
                    [&] { return distance(a, b); });
        }
    }
    std::fesetenv(&saved);
    errno = savedError;
    std::cout << "binary_fenv_errno_leaf_geometry=" << checked << '\n';
    return ok;
}

} // namespace

int main() {
    const bool differentialOk = differential();
    const bool pruningOk = pruningAndTransitions();
    const bool roundedOk = roundedBounds();
    const bool geometryOk = rowGeometry();
    const bool leafOk = leafGeometry();
    return differentialOk && pruningOk && roundedOk && geometryOk && leafOk ? EXIT_SUCCESS
                                                                            : EXIT_FAILURE;
}
