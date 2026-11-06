// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "motion/avoidance/detail/velocity_projection.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <limits>
#include <new>
#include <stdexcept>
#include <string_view>

// Development-only observation of ordinary C++ allocations. The native backend
// has no PMR/callback/heap interface; its fixed local storage is inspected too.
std::atomic_size_t allocationCalls{};
void* operator new(std::size_t size) {
    ++allocationCalls;
    if (auto* result = std::malloc(size ? size : 1))
        return result;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size) {
    return ::operator new(size);
}
void operator delete(void* value) noexcept {
    std::free(value);
}
void operator delete[](void* value) noexcept {
    ::operator delete(value);
}
void operator delete(void* value, std::size_t) noexcept {
    ::operator delete(value);
}
void operator delete[](void* value, std::size_t) noexcept {
    ::operator delete(value);
}

namespace {
using namespace rgn;
using namespace rgn::avoidance_detail;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
ProjectedVelocity project(std::span<const VelocityPlane> planes,
                          Vec3 preferred,
                          double speed = 2,
                          double tolerance = 1e-9,
                          std::optional<AvoidanceVelocityPlane> velocityPlane = {}) {
    // Explicit development corpus settings, not product defaults.
    WorkBudget work(1000000);
    return projectVelocity({planes, preferred, speed, tolerance, planes.size(), velocityPlane},
                           work);
}
void candidate(const ProjectedVelocity& result) {
    require(result.status == ProjectionStatus::candidate && result.velocity.has_value(),
            "bounded projection candidate");
}
void close(Vec3 a, Vec3 b, double tolerance = 1e-8) {
    require((a - b).length() <= tolerance, "projection geometry");
}
void geometry() {
    auto result = project({}, {1, .5, .25});
    candidate(result);
    close(*result.velocity, {1, .5, .25});
    result = project({}, {3, 4, 0});
    candidate(result);
    close(*result.velocity, {1.2, 1.6, 0});
    const std::array one{VelocityPlane{{1, 0, 0}, .5}};
    result = project(one, {2, 1, 0});
    candidate(result);
    close(*result.velocity, {.5, 1, 0});
    const std::array three{
        VelocityPlane{{1, 0, 0}, .5}, VelocityPlane{{0, 2, 0}, .5}, VelocityPlane{{0, 0, 4}, .5}};
    result = project(three, {3, 3, 3});
    candidate(result);
    close(*result.velocity, {.5, .25, .125});
    const std::array outside{VelocityPlane{{1, 0, 0}, -3}};
    result = project(outside, {});
    require(result.status == ProjectionStatus::noCandidate && !result.velocity,
            "plane excludes speed ball, no fake candidate");
    const std::array contradictory{VelocityPlane{{1, 0, 0}, -.5}, VelocityPlane{{-1, 0, 0}, -.5}};
    result = project(contradictory, {});
    require(result.status == ProjectionStatus::noCandidate && !result.velocity,
            "contradictory constraints explicit");
    const std::array tangent{VelocityPlane{{1, 0, 0}, -2}};
    result = project(tangent, {1, 1, 1});
    candidate(result);
    close(*result.velocity, {-2, 0, 0});
}
void dimensions() {
    for (const auto normal : {Vec3{0, 0, 1}, Vec3{1, 0, 0}, Vec3{1, 2, -1}}) {
        const std::array plane{VelocityPlane{normal, 0}, VelocityPlane{normal * -1, 0}};
        const auto result = project(plane, {3, -1, 2});
        candidate(result);
        require(std::abs(dot(normal, *result.velocity)) < 1e-8,
                "same 3D service respects an embedded planar subspace");
    }
    const auto zero = project({}, {2, 3, 4}, 0, 0);
    candidate(zero);
    close(*zero.velocity, {});
    const std::array cone{VelocityPlane{{1, 0, 1}, 0}, VelocityPlane{{0, 1, 1}, 0}};
    const auto spatial = project(cone, {1, 1, 2});
    candidate(spatial);
    close(*spatial.velocity, {});
    auto left = std::async(std::launch::async, [&] { return project(cone, {1, 1, 2}); });
    auto right = std::async(std::launch::async, [&] { return project(cone, {1, 1, 2}); });
    const auto first = left.get(), second = right.get();
    candidate(first);
    candidate(second);
    close(*first.velocity, *second.velocity, 0);
}

void planarGeometry() {
    const std::array neighbor{VelocityPlane{{1, 1, 0}, .5}};
    const Vec3 preferred{1, 0, 0};
    const auto spatial = project(neighbor, preferred);
    candidate(spatial);
    close(*spatial.velocity, {.75, -.25, 0});
    const AvoidanceVelocityPlane ground{{0, 1, 0}, 0, 0};
    const auto planar = project(neighbor, preferred, 2, 1e-9, ground);
    candidate(planar);
    close(*planar.velocity, {.5, 0, 0});
    require(dot(neighbor.front().normal, {spatial.velocity->x, 0, 0}) > neighbor.front().offset,
            "dropping the spatial normal component would violate the neighbor constraint");

    const AvoidanceVelocityPlane tilted{{1, 1, 0}, 1, 1e-12};
    const std::array parallelAndSide{VelocityPlane{{1, 1, 0}, 1}, VelocityPlane{{0, 0, 1}, .25}};
    const auto tiltedResult = project(parallelAndSide, {2, 2, 1}, 2, 1e-9, tilted);
    candidate(tiltedResult);
    close(*tiltedResult.velocity, {.5, .5, .25});
    require(tiltedResult.statistics.planeSolves == 1 && tiltedResult.statistics.lineSolves == 1,
            "a satisfied parallel plane needs no segment solve");
    const auto tangent =
        project({}, {5, 0, 0}, 2, 1e-9, AvoidanceVelocityPlane{{0, 1, 0}, 1, 1e-12});
    candidate(tangent);
    close(*tangent.velocity, {std::sqrt(3.), 1, 0});
}

void planarRefusals() {
    const AvoidanceVelocityPlane plane{{0, 1, 0}, 0, 0};
    const std::array parallel{VelocityPlane{{0, 1, 0}, -1}};
    const std::array contradictory{VelocityPlane{{1, 0, 0}, -.5}, VelocityPlane{{-1, 0, 0}, -.5}};
    for (const auto constraints : {std::span<const VelocityPlane>{parallel},
                                   std::span<const VelocityPlane>{contradictory}}) {
        const auto result = project(constraints, {}, 2, 1e-9, plane);
        require(result.status == ProjectionStatus::noCandidate && !result.velocity,
                "empty disk intersection gives no candidate");
    }
    const auto outside = project({}, {}, 2, 1e-9, AvoidanceVelocityPlane{{0, 1, 0}, 3, 0});
    require(outside.status == ProjectionStatus::noCandidate && !outside.velocity,
            "an affine plane beyond the speed ball gives no candidate");
    const auto invalid = project({}, {}, 2, 1e-9, AvoidanceVelocityPlane{{}, 0, 0});
    require(invalid.status == ProjectionStatus::invalidInput && !invalid.velocity,
            "a zero plane normal cannot define a capability");
    const VelocityProjection input{{}, {1, 0, 0}, 2, 1e-9, 0, plane};
    WorkBudget full(100);
    candidate(projectVelocity(input, full));
    WorkBudget shortGrant(full.used() - 1);
    const auto exhausted = projectVelocity(input, shortGrant);
    require(exhausted.status == ProjectionStatus::workLimit && !exhausted.velocity,
            "world-space plane certification consumes work");
}

void reachableGeometry() {
    const std::array neighbor{VelocityPlane{{1, 0, 0}, .6}};
    const VelocityReach reach{{1, 0, 0}, .5, 1e-9};
    const Vec3 spatialWish{1, .3, .4};
    const auto unconstrained = project(neighbor, spatialWish);
    candidate(unconstrained);
    require((*unconstrained.velocity - reach.center).length() > reach.radius,
            "projecting onto the neighbor alone leaves the attainable ball");
    WorkBudget work(1000);
    const auto spatial = projectVelocity({neighbor, spatialWish, 2, 1e-9, 1, {}, reach}, work);
    candidate(spatial);
    close(*spatial.velocity, {.6, .18, .24});
    const AvoidanceVelocityPlane ground{{0, 1, 0}, 0, 0};
    const auto planar = projectVelocity({neighbor, {1, 0, .5}, 2, 1e-9, 1, ground, reach}, work);
    candidate(planar);
    close(*planar.velocity, {.6, 0, .3});

    const VelocityReach overlap{{1, 0, 0}, 1, 1e-9};
    const Vec3 wish{.5, 0, 2};
    const Vec3 nearest{.5, 0, std::sqrt(.75)};
    for (const auto plane : {std::optional<AvoidanceVelocityPlane>{}, std::optional{ground}}) {
        const auto result = projectVelocity({{}, wish, 1, 1e-9, 0, plane, overlap}, work);
        candidate(result);
        close(*result.velocity, nearest);
    }
    WorkBudget shortGrant(planar.statistics.work - 1);
    const auto exhausted =
        projectVelocity({neighbor, {1, 0, .5}, 2, 1e-9, 1, ground, reach}, shortGrant);
    require(exhausted.status == ProjectionStatus::workLimit && !exhausted.velocity,
            "a shortened grant refuses even at the final reach certificate");
}

void reachableRefusals() {
    WorkBudget work(1000);
    const VelocityReach overspeed{{3, 0, 0}, .5, 1e-9};
    const auto disjoint = projectVelocity({{}, {}, 2, 1e-9, 0, {}, overspeed}, work);
    require(disjoint.status == ProjectionStatus::noCandidate && !disjoint.velocity,
            "the observed overspeed cannot brake into the configured cap");
    auto braking = overspeed;
    braking.radius = 1.25;
    const auto slowed = projectVelocity({{}, {}, 2, 1e-9, 0, {}, braking}, work);
    candidate(slowed);
    close(*slowed.velocity, {1.75, 0, 0});

    const AvoidanceVelocityPlane tilted{{1, -1, 0}, 0, 1e-12};
    const VelocityReach fixed{{.3, .3, 0}, 0, 1e-9};
    const auto exact = projectVelocity({{}, {1, 0, 0}, 2, 1e-9, 0, tilted, fixed}, work);
    candidate(exact);
    require(*exact.velocity == fixed.center, "zero reach keeps the observed velocity exactly");
    const std::array blocked{VelocityPlane{{1, 0, 0}, .25}};
    const auto refused = projectVelocity({blocked, {}, 2, 1e-9, 1, tilted, fixed}, work);
    require(!refused.velocity, "zero reach cannot be widened to evade a constraint");
}

// Independent finite-corpus oracle: enumerate active sets using Gram matrices/
// Cramer's rule and sphere intersections. It does NOT call the native projection,
// face basis, clipping, interval verifier, Vec3::unit or dot implementation.
struct LongPoint {
    long double x{}, y{}, z{};
};
LongPoint lift(Vec3 value) {
    return {value.x, value.y, value.z};
}
LongPoint operator+(LongPoint a, LongPoint b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
LongPoint operator-(LongPoint a, LongPoint b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
LongPoint operator*(LongPoint a, long double scale) {
    return {a.x * scale, a.y * scale, a.z * scale};
}
long double product(LongPoint a, LongPoint b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
LongPoint vectorProduct(LongPoint a, LongPoint b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
long double norm(LongPoint point) {
    return std::sqrt(product(point, point));
}
struct Oracle {
    std::span<const VelocityPlane> planes;
    LongPoint preferred;
    long double speed, best{std::numeric_limits<long double>::infinity()};
    void offer(LongPoint point) {
        if (norm(point) > speed + 1e-10L)
            return;
        for (const auto& plane : planes)
            if (product(lift(plane.normal), point) > plane.offset + 1e-10L)
                return;
        best = std::min(best, norm(point - preferred));
    }
    void run() {
        offer(preferred);
        const auto length = norm(preferred);
        if (length > 0)
            offer(preferred * (speed / length));
        for (std::size_t i = 0; i < planes.size(); ++i) {
            const auto a = lift(planes[i].normal);
            const auto aa = product(a, a), b = static_cast<long double>(planes[i].offset);
            offer(preferred - a * ((product(a, preferred) - b) / aa));
            const auto center = a * (b / aa);
            const auto radiusSquared = speed * speed - product(center, center);
            auto tangent = preferred - a * (product(a, preferred) / aa);
            if (norm(tangent) == 0)
                tangent = vectorProduct(
                    a, std::abs(a.x) > std::abs(a.y) ? LongPoint{0, 1, 0} : LongPoint{1, 0, 0});
            if (radiusSquared >= 0 && norm(tangent) > 0)
                offer(center + tangent * (std::sqrt(radiusSquared) / norm(tangent)));
            for (std::size_t j = 0; j < i; ++j) {
                const auto c = lift(planes[j].normal);
                const auto cc = product(c, c), ac = product(a, c);
                const auto d = static_cast<long double>(planes[j].offset);
                const auto determinant = aa * cc - ac * ac;
                if (determinant == 0)
                    continue;
                const auto first = product(a, preferred) - b;
                const auto second = product(c, preferred) - d;
                offer(preferred - a * ((first * cc - second * ac) / determinant)
                      - c * ((second * aa - first * ac) / determinant));
                const auto origin =
                    a * ((b * cc - d * ac) / determinant) + c * ((d * aa - b * ac) / determinant);
                const auto direction = vectorProduct(a, c);
                const auto remaining = speed * speed - product(origin, origin);
                if (remaining >= 0) {
                    const auto extent = std::sqrt(remaining) / norm(direction);
                    offer(origin + direction * extent);
                    offer(origin - direction * extent);
                }
                for (std::size_t k = 0; k < j; ++k) {
                    const auto e = lift(planes[k].normal);
                    const auto volume = product(a, vectorProduct(c, e));
                    if (volume != 0)
                        offer((vectorProduct(c, e) * b + vectorProduct(e, a) * d
                               + vectorProduct(a, c) * planes[k].offset)
                              * (1 / volume));
                }
            }
        }
    }
};
void optimality() {
    std::uint64_t seed = 617;
    const auto next = [&]() mutable {
        seed = seed * 6364136223846793005ULL + 1;
        return seed;
    };
    auto draw = next;
    std::size_t cases{};
    for (std::size_t episode = 0; episode < 512; ++episode) {
        std::array<VelocityPlane, 7> storage;
        const auto count = episode % (storage.size() + 1);
        auto planes = std::span(storage).first(count);
        for (auto& plane : planes) {
            const auto coordinate = [&] { return double(int((draw() >> 32) % 5) - 2); };
            auto normal = Vec3{coordinate(), coordinate(), coordinate()};
            if (normal == Vec3{})
                normal = {1, 0, 0};
            plane = {normal, double((draw() >> 32) % 8 + 1) / 4}; // Strictly contains zero.
        }
        const Vec3 preferred{double(int((draw() >> 32) % 25) - 12) / 4,
                             double(int((draw() >> 32) % 25) - 12) / 4,
                             double(int((draw() >> 32) % 25) - 12) / 4};
        Oracle oracle{planes, lift(preferred), 2};
        oracle.run();
        require(std::isfinite(oracle.best), "active-set oracle finds feasible bounded optimum");
        for (unsigned order = 0; order < 2; ++order) {
            const auto result = project(planes, preferred);
            if (result.status != ProjectionStatus::candidate)
                std::fprintf(
                    stderr, "episode=%zu order=%u status=%d\n", episode, order, int(result.status));
            candidate(result);
            const auto distance = norm(lift(*result.velocity) - lift(preferred));
            require(std::abs(distance - oracle.best) < 1e-7L,
                    "independent closest-distance oracle");
            for (const auto& plane : planes)
                require(product(lift(plane.normal), lift(*result.velocity)) <= plane.offset + 1e-9L,
                        "independent output half-space test");
            require(norm(lift(*result.velocity)) <= 2 + 1e-9L, "independent speed ball");
            ++cases;
            std::reverse(planes.begin(), planes.end());
        }
    }
    std::printf("projection independent active-set comparisons=%zu\n", cases);
}
void validity() {
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto infinity = std::numeric_limits<double>::infinity();
    for (const auto preferred : {Vec3{nan, 0, 0}, Vec3{0, infinity, 0}})
        require(project({}, preferred).status == ProjectionStatus::invalidInput,
                "invalid preference");
    for (const auto plane : {VelocityPlane{{}, 0},
                             VelocityPlane{{nan, 1, 0}, 1},
                             VelocityPlane{{1, 0, 0}, infinity}}) {
        const std::array input{plane};
        require(project(input, {}).status == ProjectionStatus::invalidInput,
                "invalid coefficients");
    }
    require(project({}, {}, -1).status == ProjectionStatus::invalidInput, "negative speed");
    require(project({}, {}, 1, -1).status == ProjectionStatus::invalidInput, "negative allowance");
    const std::array planes{VelocityPlane{{1, 1, 0}, .25}};
    WorkBudget work(100);
    const auto limited = projectVelocity({planes, {}, 2, 1e-9, 0}, work);
    require(limited.status == ProjectionStatus::planeLimit && !limited.velocity,
            "literal plane cap");
    const auto exact = project(planes, {2, 1, 0}, 2, 0);
    require(!exact.velocity || exact.maximumViolationBound == 0,
            "zero numerical allowance is never silently widened");
    const auto huge = project({}, {1, 0, 0}, std::numeric_limits<double>::max());
    require(huge.status == ProjectionStatus::numericRange && !huge.velocity,
            "unrepresentable verification intermediate refuses");
}
void resources() {
    const std::array planes{
        VelocityPlane{{1, 0, 0}, .5}, VelocityPlane{{0, 1, 0}, .5}, VelocityPlane{{0, 0, 1}, .5}};
    const VelocityProjection input{planes, {3, 3, 3}, 2, 1e-9, planes.size()};
    WorkBudget measured(100000);
    const auto before = allocationCalls.load();
    const auto result = projectVelocity(input, measured);
    const auto after = allocationCalls.load();
    candidate(result);
    require(before == after, "projection has no ordinary C++ allocations");
    for (std::uint64_t limit = 0; limit < result.statistics.work; ++limit) {
        WorkBudget work(limit);
        const auto refused = projectVelocity(input, work);
        require(refused.status == ProjectionStatus::workLimit && !refused.velocity,
                "every insufficient grant refuses without partial candidate");
    }
    WorkBudget exact(result.statistics.work);
    candidate(projectVelocity(input, exact));
    const auto refused = projectVelocity(input, exact);
    require(refused.status == ProjectionStatus::workLimit && !refused.velocity,
            "credits cumulative across calls without reset");
    std::array<VelocityPlane, 1024> many;
    many.fill({{1, 0, 0}, .5});
    WorkBudget shared(1000000);
    for (const std::size_t count : {8U, 64U, 1024U}) {
        const auto allocationBefore = allocationCalls.load();
        const auto scaled =
            projectVelocity({std::span(many).first(count), {3, 0, 0}, 2, 1e-9, count}, shared);
        const auto allocationAfter = allocationCalls.load();
        candidate(scaled);
        close(*scaled.velocity, {.5, 0, 0});
        require(allocationBefore == allocationAfter,
                "increasing borrowed plane count never allocates native storage");
        std::printf("projection scale_planes=%zu work=%llu heap_calls=0\n",
                    count,
                    static_cast<unsigned long long>(scaled.statistics.work));
    }
    std::printf(
        "projection work=%llu planes=%llu lines=%llu faces=%llu segments=%llu heap_calls=0 retained_bytes=0\n",
        static_cast<unsigned long long>(result.statistics.work),
        static_cast<unsigned long long>(result.statistics.planeTests),
        static_cast<unsigned long long>(result.statistics.lineTests),
        static_cast<unsigned long long>(result.statistics.planeSolves),
        static_cast<unsigned long long>(result.statistics.lineSolves));
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    try {
        const std::array cases{std::pair{"geometry", &geometry},
                               std::pair{"dimensions", &dimensions},
                               std::pair{"planar-geometry", &planarGeometry},
                               std::pair{"planar-refusals", &planarRefusals},
                               std::pair{"reachable-geometry", &reachableGeometry},
                               std::pair{"reachable-refusals", &reachableRefusals},
                               std::pair{"optimality", &optimality},
                               std::pair{"validity", &validity},
                               std::pair{"resources", &resources}};
        for (const auto& [name, test] : cases)
            if (std::string_view(argv[1]) == name) {
                test();
                std::printf("projection %s passed\n", name);
                return 0;
            }
        return 2;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        return 1;
    }
}
