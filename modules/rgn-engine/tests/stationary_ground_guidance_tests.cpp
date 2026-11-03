#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/constraints/separation_rounding.h>
#include <rgn/motion/control/guidance/owned_stationary_path.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using namespace rgn;
using motion_detail::separationRoundingMargin;
static_assert(std::is_move_constructible_v<motion_detail::OwnedStationaryGroundPath>);
static_assert(!std::is_move_assignable_v<motion_detail::OwnedStationaryGroundPath>);
static_assert(!std::is_copy_constructible_v<motion_detail::OwnedStationaryGroundPath>);
static_assert(!std::is_copy_assignable_v<motion_detail::OwnedStationaryGroundPath>);
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Plane final : public TrajectoryConstraint {
public:
    mutable std::uint64_t revision{1};
    mutable std::size_t calls{};
    bool change{}, deny{};
    std::function<void()> onPermit;
    std::function<void()> onStamp;
    std::shared_ptr<std::atomic_bool> cancel;
    TrajectoryConstraintStamp stamp() const override {
        if (onStamp)
            onStamp();
        return {navigation_domains::ground, 1, revision};
    }
    bool contains(Vec3 p) const override {
        return p.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        ++calls;
        if (onPermit)
            onPermit();
        if (cancel)
            cancel->store(true);
        if (change)
            ++revision;
        return !deny && a.finite() && b.finite() && std::isfinite(radius) && radius >= 0;
    }
};
Vec3 transform(Vec3 p, float scale, unsigned turn, Vec3 offset) {
    for (unsigned i = 0; i < turn; ++i)
        p = {-p.y, p.x, p.z};
    return p * scale + offset;
}
NavigationStationaryGroundBody body(Vec3 p, float radius, Vec3 centerOffset = {}) {
    return {p, {}, {}, centerOffset, radius};
}
// Independent long-double segment projection. This intentionally does not invoke
// the production LinearSeparation primitive or infer separation from endpoints.
long double closest(Vec3 from, Vec3 to, Vec3 center) {
    const std::array<long double, 3> a{static_cast<long double>(from.x),
                                       static_cast<long double>(from.y),
                                       static_cast<long double>(from.z)},
        b{static_cast<long double>(to.x),
          static_cast<long double>(to.y),
          static_cast<long double>(to.z)},
        c{static_cast<long double>(center.x),
          static_cast<long double>(center.y),
          static_cast<long double>(center.z)};
    long double square{}, dot{};
    for (std::size_t k = 0; k < 3; ++k) {
        const auto d = b[k] - a[k];
        square += d * d;
        dot += (c[k] - a[k]) * d;
    }
    const auto t = square > 0 ? std::clamp(dot / square, 0.L, 1.L) : 0.L;
    long double result{};
    for (std::size_t k = 0; k < 3; ++k) {
        const auto d = a[k] + t * (b[k] - a[k]) - c[k];
        result += d * d;
    }
    return result;
}
void audit(std::span<const Vec3> route,
           const NavigationStationaryGroundBody& mover,
           std::span<const NavigationStationaryGroundBody> obstacles) {
    for (std::size_t i = 1; i < route.size(); ++i)
        for (const auto& obstacle : obstacles) {
            const auto a = route[i - 1] + mover.centerOffset, b = route[i] + mover.centerOffset,
                       c = obstacle.position + obstacle.centerOffset;
            const auto reserve = 2.L
                                 * static_cast<long double>(separationRoundingMargin(
                                     std::max(a.length(), b.length()), c.length()));
            const auto radius = static_cast<long double>(mover.radius)
                                + static_cast<long double>(obstacle.radius) + reserve;
            require(closest(a, b, c) >= radius * radius,
                    "all chords satisfy independent continuous sphere oracle");
        }
}
#include "stationary_endpoint_fixture.h"

void projectedDirectChordBudget() {
    std::size_t count{};
    for (float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (unsigned planeIndex = 0; planeIndex < 3; ++planeIndex)
                for (bool translated : {false, true})
                    for (bool reversed : {false, true})
                        for (float radius : {.1F, .3F}) {
                            const auto plane = [planeIndex](Vec3 point) {
                                for (unsigned i = 0; i < planeIndex; ++i)
                                    point = {point.z, point.x, point.y};
                                return point;
                            };
                            const auto point = [&](Vec3 value) {
                                return plane(
                                    transform(value,
                                              scale,
                                              turn,
                                              translated ? Vec3{4096, -2048, 512} : Vec3{}));
                            };
                            auto from = point({-4, -4, 0}), to = point({4, 4, 0});
                            const auto offset = plane({0, 0, .25F * scale});
                            std::array obstacles{body(point({2, -2, 0}), radius * scale, offset),
                                                 body(point({-2, 2, 0}), radius * scale, offset)};
                            if (reversed) {
                                std::swap(from, to);
                                std::reverse(obstacles.begin(), obstacles.end());
                            }
                            auto budget = std::make_shared<RetainedMemoryBudget>(1048576);
                            NavigationIncrementalSettings routing;
                            routing.memory(budget);
                            QueryControl execution;
                            execution.memoryBudget = budget;
                            Plane terrain;
                            std::array<Vec3, 2> output{};
                            NavigationStationaryGroundWork work;
                            const auto result = proposeNavigationStationaryGroundRoute(
                                {body(from, radius * scale, offset),
                                 to,
                                 obstacles,
                                 terrain,
                                 0,
                                 .05F * scale,
                                 3,
                                 1,
                                 routing,
                                 execution},
                                output,
                                work);
                            require(result.status == PathStatus::success && result.written == 2
                                        && output.front() == from && output.back() == to
                                        && work.pairChecks == 0 && work.broadVisits == 2
                                        && work.terrainChecks == 1 && budget->used() == 0,
                                    "projected clearance rejects diagonal AABB false positives "
                                    "without consuming a narrow credit or changing endpoints");
                            ++count;
                        }
    std::cout << "projected direct-chord variants=" << count << '\n';
}

void variant(
    IncrementalAlgorithm algorithm, float scale, float endpointRise, unsigned turn, bool reverse) {
    const Vec3 offset{512, -256, 16};
    auto budget = std::make_shared<RetainedMemoryBudget>(3 * 1024 * 1024);
    NavigationIncrementalSettings settings;
    settings.strategy(algorithm).nodes(64).portals(4096).expansions(4096).memory(budget);
    QueryControl execution;
    execution.memoryBudget = budget;
    Plane plane;
    auto from = transform({-5, 0, 0}, scale, turn, offset),
         to = transform({5, 0, 0}, scale, turn, offset);
    to.z = endpointRise == std::numeric_limits<float>::epsilon()
               ? std::nextafter(to.z, std::numeric_limits<float>::infinity())
               : to.z + endpointRise * scale;
    if (reverse)
        std::swap(from, to);
    const auto mover = body(from, .25F * scale, {0, 0, .5F * scale});
    std::vector<NavigationStationaryGroundBody> obstacles{
        body(transform({}, scale, turn, offset), .75F * scale, {0, 0, .5F * scale}),
        body(transform({0, 4, 0}, scale, turn, offset), .25F * scale, {0, 0, .5F * scale})};
    if (reverse)
        std::reverse(obstacles.begin(), obstacles.end());
    std::array<Vec3, 64> output{};
    NavigationStationaryGroundWork work;
    const NavigationStationaryGroundQuery query{
        mover, to, obstacles, plane, 0, .05F * scale, 16, 100000, settings, execution};
    const auto result = proposeNavigationStationaryGroundRoute(query, output, work);
    require(result.status == PathStatus::success && result.written > 2 && result.expandedNodes > 0,
            "blocked direct chord yields a routed detour");
    require(output[0] == from && output[result.written - 1] == to, "exact endpoints preserved");
    audit(std::span(output).first(result.written), mover, obstacles);
    require(work.pairChecks > 0 && work.terrainChecks > 0 && budget->used() == 0,
            "all dynamic proposal buffers retire to the owner ledger");
    {
        NavigationStationaryGroundWork ownedWork;
        const auto owned = motion_detail::proposeOwnedStationaryGroundPath(query, ownedWork);
        require(owned.result.status == result.status && owned.result.written == result.written
                    && owned.result.expandedNodes == result.expandedNodes
                    && owned.path.points.size() == result.written,
                "owning and external outputs use the same solver and route");
        for (std::size_t i = 0; i < result.written; ++i)
            require(owned.path.points[i].position == output[i], "owned points are identical");
        require(ownedWork.pairChecks == work.pairChecks && ownedWork.broadVisits == work.broadVisits
                    && ownedWork.terrainChecks == work.terrainChecks,
                "output ownership does not change geometry work");
        require(budget->used() == result.written * sizeof(PathPoint)
                    && owned.sourceStorage.bytes() == budget->used(),
                "only the actual owned path survives graph retirement");
    }
    require(budget->used() == 0, "owned path releases its source lease");
}
void variants() {
    std::size_t count{};
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa,
                                 IncrementalAlgorithm::dStarLite,
                                 IncrementalAlgorithm::batchBellmanFord})
        for (const float scale : {0.5F, 1.F, 3.F})
            for (const float endpointRise : {0.F, std::numeric_limits<float>::epsilon(), .01F})
                for (unsigned turn = 0; turn < 4; ++turn)
                    for (const bool reverse : {false, true}) {
                        variant(algorithm, scale, endpointRise, turn, reverse);
                        ++count;
                    }
    std::cout << "detour variants=" << count << '\n';
}
void refusalAndControl() {
    auto budget = std::make_shared<RetainedMemoryBudget>(3 * 1024 * 1024);
    NavigationIncrementalSettings settings;
    settings.nodes(64).portals(4096).expansions(4096).memory(budget);
    QueryControl execution;
    execution.memoryBudget = budget;
    auto flag = std::make_shared<std::atomic_bool>(false);
    execution.cancellationFlag = flag;
    Plane plane;
    auto mover = body({-5, 0, 0}, .25F);
    std::array obstacles{body({}, .75F)};
    std::array<Vec3, 64> output;
    output.fill({123, 456, 789});
    const auto sentinel = output;
    NavigationStationaryGroundWork work;
    NavigationStationaryGroundQuery query{
        mover, {5, 0, 0}, obstacles, plane, 0, 0, 16, 100000, settings, execution};
    auto expect = [&](PathStatus status) {
        const auto r = proposeNavigationStationaryGroundRoute(query, output, work);
        require(r.status == status && r.written == 0 && output == sentinel && budget->used() == 0,
                "refusal keeps output untouched and releases dynamic payload");
    };
    flag->store(true);
    execution.deadline = std::chrono::steady_clock::now();
    expect(PathStatus::cancelled);
    flag->store(false);
    expect(PathStatus::timedOut);
    execution.deadline = std::chrono::steady_clock::time_point::max();
    query.maximumPairChecks = 0;
    expect(PathStatus::budgetExceeded);
    query.maximumPairChecks = 100000;
    plane.change = true;
    expect(PathStatus::staleVolume);
    plane.change = false;
    plane.cancel = flag;
    expect(PathStatus::cancelled);
    plane.cancel.reset();
    flag->store(false);
    query.maximumBodies = 1;
    expect(PathStatus::invalidRequest);
    query.maximumBodies = 16;
    execution.memoryBudget = std::make_shared<RetainedMemoryBudget>(1000);
    expect(PathStatus::invalidRequest);
    execution.memoryBudget = budget;
    obstacles[0].velocity = {1, 0, 0};
    expect(PathStatus::invalidRequest);
    obstacles[0].velocity = {};
    query.target.z = std::numeric_limits<float>::quiet_NaN();
    expect(PathStatus::invalidRequest);
    query.target.z = 0;
    query.routing.nodes(2);
    expect(PathStatus::budgetExceeded);
    query.routing.nodes(64);
    const auto shortResult =
        proposeNavigationStationaryGroundRoute(query, std::span(output).first(2), work);
    require(shortResult.status == PathStatus::budgetExceeded && shortResult.written == 0
                && output == sentinel && budget->used() == 0,
            "short external output never exposes a prefix");
    plane.deny = true;
    expect(PathStatus::noPath);
    plane.deny = false;
    auto held = budget->tryReserve(budget->maximum());
    require(held.has_value(), "admit occupied owner budget");
    const auto noRoom = proposeNavigationStationaryGroundRoute(query, output, work);
    require(noRoom.status == PathStatus::budgetExceeded && output == sentinel,
            "graph allocation cannot bypass preexisting owner use");
    held.reset();
    auto alternate = std::make_shared<RetainedMemoryBudget>(0);
    plane.onPermit = [&] { settings.memory(alternate); };
    const auto recovered = proposeNavigationStationaryGroundRoute(query, output, work);
    require(recovered.status == PathStatus::success && budget->used() == 0,
            "same read-set can resume after refusals");
    require(query.routing.memoryBudget == budget && alternate->used() == 0,
            "settings snapshot pins its ledger before oracle mutations of the original config");
    std::cout << "refusal, control, generation and ownership contracts passed\n";
}
void directAndBudget() {
    auto budget = std::make_shared<RetainedMemoryBudget>(0);
    NavigationIncrementalSettings settings;
    settings.nodes(2).portals(1).expansions(1).memory(budget);
    QueryControl execution;
    execution.memoryBudget = budget;
    Plane plane;
    std::array<Vec3, 2> output{};
    NavigationStationaryGroundWork work;
    NavigationStationaryGroundQuery query{
        body({}, .25F), {3, 0, 0}, {}, plane, 0, 0, 1, 0, settings, execution};
    const auto direct = proposeNavigationStationaryGroundRoute(query, output, work);
    require(direct.status == PathStatus::success && direct.written == 2 && direct.expandedNodes == 0
                && work.terrainChecks == 1 && budget->used() == 0,
            "safe direct chord needs no graph or owning payload");
    query.target = {};
    const auto same = proposeNavigationStationaryGroundRoute(query, output, work);
    require(same.status == PathStatus::success && same.written == 1,
            "point query keeps one endpoint");
    query.routing.fineGraph(true);
    const auto fine = proposeNavigationStationaryGroundRoute(query, output, work);
    require(fine.status == PathStatus::invalidRequest && fine.written == 0,
            "provider-only fine capture cannot be silently ignored by this proposal");
    query.routing.fineGraph(false);
    query.routing.compute(NavigationComputeBackend::vulkan);
    bool refused{};
    try {
        static_cast<void>(proposeNavigationStationaryGroundRoute(query, output, work));
    } catch (const NavigationComputeNotSupported&) {
        refused = true;
    }
    require(refused, "a direct chord cannot silently accept an unsupported mode/backend pair");
    query.routing.compute(NavigationComputeBackend::cpu);
    query.target = {std::numeric_limits<float>::max(), 0, 0};
    const auto largeAxis = proposeNavigationStationaryGroundRoute(query, output, work);
    require(largeAxis.status == PathStatus::success && largeAxis.written == 2
                && output.back() == query.target,
            "a representable axis norm survives overflowing float squares");
    query.target = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), 0};
    const auto overflow = proposeNavigationStationaryGroundRoute(query, output, work);
    require(overflow.status == PathStatus::invalidRequest && overflow.written == 0,
            "nonrepresentable physical-center norm is refused");
}
void physicalCenterRange() {
    struct Case {
        Vec3 target, offset;
        bool supported;
    };
    const float maximum = std::numeric_limits<float>::max();
    const std::array cases{Case{{maximum, 0, 0}, {}, true},
                           Case{{maximum / 2, maximum / 2, 0}, {}, true},
                           Case{{maximum, maximum, 0}, {}, false},
                           Case{{maximum, maximum, maximum}, {}, false},
                           Case{{maximum, 0, 0}, {maximum, 0, 0}, false}};
    const auto permute = [](Vec3 value, std::size_t axis) {
        const std::array components{value.x, value.y, value.z};
        return Vec3{components[axis],
                    components[(axis + 1) % components.size()],
                    components[(axis + 2) % components.size()]};
    };
    std::size_t variants{};
    for (const auto& entry : cases)
        for (std::size_t axis = 0; axis < 3; ++axis)
            for (const float sign : {-1.F, 1.F}) {
                auto budget = std::make_shared<RetainedMemoryBudget>(0);
                NavigationIncrementalSettings routing;
                routing.nodes(2).portals(1).expansions(1).memory(budget);
                QueryControl execution;
                execution.memoryBudget = budget;
                Plane plane;
                const auto offset = permute(entry.offset, axis) * sign;
                const auto target = permute(entry.target, axis) * sign;
                const auto center = target + offset;
                const bool representable =
                    center.finite()
                    && std::hypot(double(center.x), double(center.y), double(center.z))
                           <= double(maximum);
                require(representable == entry.supported,
                        "fixture distinguishes square overflow, norm overflow and center overflow");
                const std::array sentinel{Vec3{7, 8, 9}, Vec3{10, 11, 12}};
                auto output = sentinel;
                NavigationStationaryGroundWork work;
                NavigationStationaryGroundQuery query{
                    body({}, .25F, offset), target, {}, plane, 0, 0, 1, 0, routing, execution};
                const auto result = proposeNavigationStationaryGroundRoute(query, output, work);
                if (entry.supported)
                    require(result.status == PathStatus::success && result.written == 2
                                && output.back() == target && work.terrainChecks == 1,
                            "finite representable center retains the allocation-free direct path");
                else
                    require(result.status == PathStatus::invalidRequest && result.written == 0
                                && output == sentinel && plane.calls == 0
                                && work.terrainChecks == 0,
                            "unrepresentable center refuses before callback or publication");
                require(budget->used() == 0 && work.pairChecks == 0,
                        "range validation creates no graph or hidden payload");
                ++variants;
            }
    std::cout << "physical-center range variants=" << variants << '\n';
}
void ownedAdmissionAndPublication() {
    for (const bool same : {false, true}) {
        const auto count = same ? 1U : 2U;
        for (const bool insufficient : {false, true}) {
            const auto bytes = count * sizeof(PathPoint);
            auto budget = std::make_shared<RetainedMemoryBudget>(bytes - (insufficient ? 1U : 0U));
            NavigationIncrementalSettings routing;
            routing.nodes(2).portals(2).expansions(2).memory(budget);
            Plane plane;
            QueryControl execution;
            execution.memoryBudget = budget;
            const NavigationStationaryGroundQuery query{body({}, .25F),
                                                        same ? Vec3{} : Vec3{2, 0, 0},
                                                        {},
                                                        plane,
                                                        0,
                                                        0,
                                                        1,
                                                        8,
                                                        routing,
                                                        execution};
            {
                NavigationStationaryGroundWork work;
                auto source = motion_detail::proposeOwnedStationaryGroundPath(query, work);
                auto owned = std::move(source);
                // Reservation's move constructor exchanges its source byte count
                // with zero. Inspect only that guaranteed moved-from lease state.
                // NOLINTNEXTLINE(bugprone-use-after-move)
                require(source.sourceStorage.bytes() == 0,
                        "move construction transfers the source lease without refunding it");
                require(
                    owned.result.status
                        == (insufficient ? PathStatus::budgetExceeded : PathStatus::success),
                    "owned output admits its exact point count, never worst-case graph capacity");
                require(owned.path.points.size() == (insufficient ? 0U : count)
                            && owned.sourceStorage.bytes() == (insufficient ? 0U : bytes),
                        "admission refusal retains no path or lease");
            }
            require(budget->used() == 0, "direct owning output releases all payload");
        }
    }
    for (const bool cancel : {false, true}) {
        auto budget = std::make_shared<RetainedMemoryBudget>(2 * sizeof(PathPoint));
        NavigationIncrementalSettings routing;
        routing.nodes(2).portals(2).expansions(2).memory(budget);
        auto flag = std::make_shared<std::atomic_bool>(false);
        QueryControl execution;
        execution.memoryBudget = budget;
        execution.cancellationFlag = flag;
        Plane plane;
        bool reachedStaging{};
        plane.onStamp = [&] {
            if (budget->used() == 0)
                return;
            reachedStaging = true;
            if (cancel)
                flag->store(true);
            else
                ++plane.revision;
        };
        NavigationStationaryGroundWork work;
        const auto owned = motion_detail::proposeOwnedStationaryGroundPath(
            {body({}, .25F), {2, 0, 0}, {}, plane, 0, 0, 1, 8, routing, execution}, work);
        require(reachedStaging
                    && owned.result.status
                           == (cancel ? PathStatus::cancelled : PathStatus::staleVolume)
                    && owned.path.points.empty() && owned.sourceStorage.bytes() == 0
                    && budget->used() == 0,
                "late source/control refusal releases admitted private output before publication");
    }
}
void narrowPassages() {
    std::size_t variants{};
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa,
                                 IncrementalAlgorithm::dStarLite,
                                 IncrementalAlgorithm::batchBellmanFord})
        for (const float scale : {.5F, 1.F, 2.F})
            for (unsigned turn = 0; turn < 4; ++turn)
                for (bool reverse : {false, true}) {
                    const auto pose = [&](Vec3 p) { return transform(p, scale, turn, {}); };
                    const auto from = pose({45.5906296F, -10.2597475F, .200000048F});
                    const auto target = pose({45.F, -7.5999999F, .200000048F});
                    const auto offset = Vec3{0, 0, .300000012F * scale};
                    const auto mover = body(from, .300000012F * scale, offset);
                    std::array obstacles{body(pose({46.1907463F, -10.2422333F, .199999988F}),
                                              .300000012F * scale,
                                              offset),
                                         body(pose({44.9903297F, -10.2476282F, .200000048F}),
                                              .300000012F * scale,
                                              offset)};
                    if (reverse)
                        std::reverse(obstacles.begin(), obstacles.end());
                    auto budget = std::make_shared<RetainedMemoryBudget>(3 * 1024 * 1024);
                    NavigationIncrementalSettings routing;
                    routing.strategy(algorithm).nodes(64).portals(4096).expansions(4096).memory(
                        budget);
                    QueryControl execution;
                    execution.memoryBudget = budget;
                    Plane plane;
                    std::array<Vec3, 64> output{};
                    NavigationStationaryGroundWork work;
                    NavigationStationaryGroundQuery query{mover,
                                                          target,
                                                          obstacles,
                                                          plane,
                                                          0,
                                                          .0250000004F * scale,
                                                          16,
                                                          100000,
                                                          routing,
                                                          execution};
                    const auto result = proposeNavigationStationaryGroundRoute(query, output, work);
                    require(result.status == PathStatus::success && result.written > 2,
                            "narrow free neck needs an escape seed beyond circumscribed corners");
                    require(output.front() == from && output[result.written - 1] == target,
                            "neck route keeps exact endpoints");
                    audit(std::span(output).first(result.written), mover, obstacles);
                    require(budget->used() == 0, "neck graph retires all admitted storage");
                    NavigationStationaryGroundWork ownedWork;
                    {
                        const auto owned =
                            motion_detail::proposeOwnedStationaryGroundPath(query, ownedWork);
                        require(owned.result.status == result.status
                                    && owned.result.expandedNodes == result.expandedNodes
                                    && owned.path.points.size() == result.written,
                                "augmented graph shares owning/span output contracts");
                        for (std::size_t i = 0; i < result.written; ++i)
                            require(owned.path.points[i].position == output[i],
                                    "identical neck output");
                    }
                    require(ownedWork.pairChecks == work.pairChecks
                                && ownedWork.broadVisits == work.broadVisits
                                && ownedWork.terrainChecks == work.terrainChecks
                                && budget->used() == 0,
                            "augmented output ownership preserves work and releases storage");
                    output.fill({123, 456, 789});
                    const auto sentinel = output;
                    auto expect = [&](PathStatus status) {
                        NavigationStationaryGroundWork counts;
                        const auto refused =
                            proposeNavigationStationaryGroundRoute(query, output, counts);
                        require(refused.status == status && refused.written == 0
                                    && output == sentinel && budget->used() == 0,
                                "second-phase refusal is atomic and retires both graphs");
                        return refused;
                    };
                    require(result.expandedNodes > 1 && work.pairChecks > 1,
                            "two-phase work observed");
                    query.routing.maximumExpansions = result.expandedNodes - 1;
                    const auto limited = expect(PathStatus::budgetExceeded);
                    require(limited.expandedNodes <= query.routing.maximumExpansions,
                            "completed first-phase expansions are not refunded or overrun");
                    query.routing.maximumExpansions = result.expandedNodes;
                    NavigationStationaryGroundWork exactWork;
                    const auto exact =
                        proposeNavigationStationaryGroundRoute(query, output, exactWork);
                    require(exact.status == PathStatus::success
                                && exact.expandedNodes == result.expandedNodes,
                            "exact cumulative expansion quota is sufficient");
                    output = sentinel;
                    query.maximumPairChecks = work.pairChecks - 1;
                    expect(PathStatus::budgetExceeded);
                    query.maximumPairChecks = 100000;
                    // Fire from the last successful sweep: both phases have run,
                    // and final publication must still reject the observation.
                    plane.calls = 0;
                    const auto finalSweep = work.terrainChecks;
                    plane.onPermit = [&] {
                        if (plane.calls == finalSweep)
                            ++plane.revision;
                    };
                    expect(PathStatus::staleVolume);
                    plane.onPermit = {};
                    auto cancellation = std::make_shared<std::atomic_bool>(false);
                    execution.cancellationFlag = cancellation;
                    plane.calls = 0;
                    plane.onPermit = [&] {
                        if (plane.calls == finalSweep)
                            cancellation->store(true);
                    };
                    expect(PathStatus::cancelled);
                    ++variants;
                }
    std::cout << "narrow passage variants=" << variants << '\n';
}

} // namespace
int main() {
    try {
        const auto maximum = std::numeric_limits<std::size_t>::max();
        require(navigationStationaryGroundRouteCapacity(0, maximum) == 2
                    && navigationStationaryGroundRouteCapacity(1, maximum) == 14
                    && navigationStationaryGroundRouteCapacity(2, maximum) == 29
                    && navigationStationaryGroundRouteCapacity(3, maximum) == 47
                    && navigationStationaryGroundRouteCapacity(maximum, 0) == 0
                    && navigationStationaryGroundRouteCapacity(maximum, 64) == 64
                    && navigationStationaryGroundRouteCapacity(maximum, maximum) == maximum,
                "registered seed capacity is capped and overflow-safe");
        projectedDirectChordBudget();
        endpoint_fixture::run();
        narrowPassages();
        variants();
        refusalAndControl();
        directAndBudget();
        physicalCenterRange();
        ownedAdmissionAndPublication();
        std::cout << "stationary ground guidance passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
