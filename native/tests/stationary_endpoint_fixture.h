#pragma once

// Included after the shared Plane/body/transform/audit fixture in the owning TU.
namespace endpoint_fixture {
struct Capture {
    Vec3 source, target;
    std::vector<Vec3> obstacles;
};
class NeckCorridor final : public TrajectoryConstraint {
public:
    NeckCorridor(const Plane& plane, Vec3 extents) : plane_(plane), extents_(extents) {}
    TrajectoryConstraintStamp stamp() const override {
        return plane_.stamp();
    }
    bool contains(Vec3 point) const override {
        return plane_.contains(point) && std::abs(point.x) <= extents_.x
               && std::abs(point.y) <= extents_.y;
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        return contains(from) && contains(to) && plane_.permitsSegment(from, to, radius);
    }

private:
    const Plane& plane_;
    Vec3 extents_;
};
inline void interiorNeck(IncrementalAlgorithm algorithm, float scale, bool reverse) {
    Plane plane;
    NeckCorridor corridor(plane, {.5F * scale, 3.F * scale, 0});
    auto budget = std::make_shared<RetainedMemoryBudget>(3 * 1024 * 1024);
    NavigationIncrementalSettings routing;
    routing.strategy(algorithm).nodes(64).portals(4096).expansions(4096).memory(budget);
    QueryControl execution;
    execution.memoryBudget = budget;
    const auto mover = body({.4F * scale, -2.F * scale, 0}, .3F * scale);
    std::array obstacles{body({-.6002F * scale, 0, 0}, .3F * scale),
                         body({.6002F * scale, 0, 0}, .3F * scale)};
    if (reverse)
        std::reverse(obstacles.begin(), obstacles.end());
    NavigationStationaryGroundQuery query{mover,
                                          {-.4F * scale, 2.F * scale, 0},
                                          obstacles,
                                          corridor,
                                          0,
                                          .025F * scale,
                                          3,
                                          100000,
                                          routing,
                                          execution};
    std::array<Vec3, 64> output{};
    NavigationStationaryGroundWork work;
    const auto result = proposeNavigationStationaryGroundRoute(query, output, work);
    require(result.status == PathStatus::success && result.written > 2,
            "interior neck still requires the pair family with distant connected endpoints");
    const auto points = std::span(output).first(result.written);
    require(std::ranges::any_of(points, [](Vec3 point) { return point.x == 0; }),
            "an interior spine point is absent from corners and endpoint tangent envelopes");
    audit(points, mover, obstacles);
    require(budget->used() == 0, "interior graph storage retires");
    // The corridor admits exactly six original vertices: two endpoints and
    // four inside corners. Endpoints are connected to their respective sides,
    // but a full route needs the additional pair-neck spine. Endpoint tangents
    // emit nothing here because both endpoints lie outside their envelopes.
    query.routing.maximumNodes = 6;
    output.fill({123, 456, 789});
    const auto sentinel = output;
    NavigationStationaryGroundWork limited;
    const auto refused = proposeNavigationStationaryGroundRoute(query, output, limited);
    require(refused.status == PathStatus::budgetExceeded && refused.written == 0
                && output == sentinel && budget->used() == 0,
            "interior augmentation keeps atomic refusal under the original node quota");
}
inline void interiorNecks() {
    std::size_t count{};
    for (const auto algorithm : {IncrementalAlgorithm::reverseLpa,
                                 IncrementalAlgorithm::dStarLite,
                                 IncrementalAlgorithm::batchBellmanFord})
        for (const float scale : {.5F, 1.F, 2.F})
            for (const bool reverse : {false, true}) {
                interiorNeck(algorithm, scale, reverse);
                ++count;
            }
    std::cout << "interior pair-neck variants=" << count << '\n';
}
inline bool admissibleEndpoint(Vec3 point,
                               const NavigationStationaryGroundBody& mover,
                               std::span<const NavigationStationaryGroundBody> obstacles) {
    const auto center = point + mover.centerOffset;
    for (const auto& obstacle : obstacles) {
        const auto other = obstacle.position + obstacle.centerOffset;
        const auto reserve =
            2.L
            * static_cast<long double>(separationRoundingMargin(center.length(), other.length()));
        const auto radius = static_cast<long double>(mover.radius)
                            + static_cast<long double>(obstacle.radius) + reserve;
        if (closest(center, center, other) < radius * radius)
            return false;
    }
    return true;
}
inline bool variant(const Capture& capture,
                    IncrementalAlgorithm algorithm,
                    float scale,
                    unsigned turn,
                    bool reverseOrder,
                    bool reverseRoute,
                    bool mixedRadii) {
    const Vec3 shift = turn % 2 ? Vec3{32, -16, 4} : Vec3{};
    const auto pose = [&](Vec3 p) { return transform(p, scale, turn, shift); };
    auto from = pose(capture.source), to = pose(capture.target);
    if (reverseRoute)
        std::swap(from, to);
    const float radius = .300000012F * scale;
    const float moverRadius = mixedRadii ? radius * .75F : radius;
    const Vec3 offset{0, 0, radius};
    const auto mover = body(from, moverRadius, offset);
    std::vector<NavigationStationaryGroundBody> obstacles;
    // For n captured obstacles, construction and retained storage remain O(n),
    // with O(1) auxiliary storage outside this vector/allocator. Reserve removes
    // growth/copies, not an asymptotic cost; values/order/radii stay unchanged.
    // Allocation/reclamation and later query/callback work are excluded. These
    // caller-owned inputs precede admission into the query's memory ledger.
    // Measurements: test/benchmarks/reports/stationary-fixture-20261025/README.md.
    obstacles.reserve(capture.obstacles.size());
    for (const auto point : capture.obstacles)
        obstacles.push_back(body(pose(point), radius + (radius - moverRadius), offset));
    if (reverseOrder)
        std::reverse(obstacles.begin(), obstacles.end());
    auto budget = std::make_shared<RetainedMemoryBudget>(3 * 1024 * 1024);
    NavigationIncrementalSettings routing;
    routing.strategy(algorithm).nodes(128).portals(4096).expansions(4096).memory(budget);
    QueryControl execution;
    execution.memoryBudget = budget;
    Plane plane;
    NavigationStationaryGroundWork work;
    const NavigationStationaryGroundQuery query{
        mover, to, obstacles, plane, 0, .0250000004F * scale, 16, 100000, routing, execution};
    std::array<Vec3, 128> output{};
    const auto result = proposeNavigationStationaryGroundRoute(query, output, work);
    // A float world translation can consume the original sub-millimetre gap.
    // Such inputs must retain the native refusal; only admissible endpoints are
    // positive route expectations. Independent endpoint and swept audits share
    // their projection fixture, not the production exact-contact primitive.
    if (!admissibleEndpoint(from, mover, obstacles) || !admissibleEndpoint(to, mover, obstacles)) {
        require(result.status == PathStatus::noPath && result.written == 0
                    && std::ranges::all_of(output, [](Vec3 p) { return p == Vec3{}; })
                    && budget->used() == 0,
                "world-coordinate reserves cannot be bypassed by endpoint seeds");
        return false;
    }
    if (result.status != PathStatus::success)
        std::cerr << "endpoint source=" << capture.source.x << " scale=" << scale
                  << " turn=" << turn << " order=" << reverseOrder << " reverse=" << reverseRoute
                  << " mixed=" << mixedRadii << " algorithm=" << static_cast<unsigned>(algorithm)
                  << " status=" << static_cast<unsigned>(result.status) << '\n';
    require(result.status == PathStatus::success && result.written > 2,
            "isolated endpoint needs tangent proposals, not a larger quota");
    require(output.front() == from && output[result.written - 1] == to,
            "endpoint repair preserves exact endpoints");
    audit(std::span(output).first(result.written), mover, obstacles);
    require(budget->used() == 0, "endpoint augmentation retires all graph storage");
    return true;
}
struct Counts {
    std::size_t routes{}, refusals{};
};
inline Counts
poseVariants(const Capture& capture, IncrementalAlgorithm algorithm, float scale, unsigned turn) {
    Counts counts;
    for (const bool reverseOrder : {false, true})
        for (const bool reverseRoute : {false, true})
            for (const bool mixedRadii : {false, true}) {
                if (variant(
                        capture, algorithm, scale, turn, reverseOrder, reverseRoute, mixedRadii))
                    ++counts.routes;
                else
                    ++counts.refusals;
            }
    return counts;
}
inline void run() {
    interiorNecks();
    // Minimized from real stopped-body captures: removing any one obstacle lets
    // the old finite graph succeed. No actor identity reaches production code.
    const std::array captures{Capture{{-14.8728514F, 1.288517F, .200000048F},
                                      {-17.6000004F, .600000024F, .200000048F},
                                      {{-14.9761848F, .697334349F, .200000048F},
                                       {-13.9376898F, 1.63271976F, .200000048F},
                                       {-15.3708286F, 1.6234467F, .200000048F}}},
                              Capture{{-13.9607239F, 1.25306535F, .200000048F},
                                      {-20.F, .600000024F, .200000048F},
                                      {{-13.7598906F, 1.81857085F, .200000048F},
                                       {-13.7561512F, .617842734F, .200000048F}}}};
    Counts counts;
    for (const auto& capture : captures)
        for (const auto algorithm : {IncrementalAlgorithm::reverseLpa,
                                     IncrementalAlgorithm::dStarLite,
                                     IncrementalAlgorithm::batchBellmanFord})
            for (const float scale : {.5F, 1.F, 2.F})
                for (unsigned turn = 0; turn < 4; ++turn) {
                    const auto pose = poseVariants(capture, algorithm, scale, turn);
                    counts.routes += pose.routes;
                    counts.refusals += pose.refusals;
                }
    require(counts.routes > 0 && counts.refusals > 0,
            "endpoint matrix exercises both feasible routes and numerical refusals");
    std::cout << "isolated endpoint routes=" << counts.routes << " refusals=" << counts.refusals
              << '\n';
}
} // namespace endpoint_fixture
