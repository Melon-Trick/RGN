#pragma once
#include <rgn/motion/trajectory/uncertified_curve_candidate.h>
#include <rgn/navigation/navigation.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

namespace rgn_test::trajectory_certificate {
inline bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
// Analytic half-space oracle. For the Hermite source (0,0),(1,1),(2,0),
// x(t)=t and y(t)=t+t*t-t*t*t on the first span; the second is its mirror.
// Thus the whole curve lies in 0<=y<=1 although its coarse swept tube crosses
// y=1.125. No sample-only permission or coordinate-specific production rule.
class CurvePlane final : public rgn::TrajectoryConstraint, public rgn::ClassifiedTrajectoryQueries {
public:
    rgn::Vec3 origin{}, normal{0, 1, 0};
    float ceiling{1.125F};
    rgn::TrajectorySegmentStatus refusal{rgn::TrajectorySegmentStatus::rejected};
    bool throws{}, changeOnPoint{};
    mutable std::uint64_t revision{1};
    rgn::TrajectorySegmentStatus pointRefusal{rgn::TrajectorySegmentStatus::permitted};
    mutable unsigned afterPointQueries{};
    mutable unsigned rejected{}, pointQueries{}, segmentQueries{};
    bool concurrentTrajectoryQueries() const noexcept override {
        return false;
    }
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {rgn::navigation_domains::volume, 81, revision};
    }
    double project(rgn::Vec3 point) const {
        return (static_cast<double>(point.x) - static_cast<double>(origin.x))
                   * static_cast<double>(normal.x)
               + (static_cast<double>(point.y) - static_cast<double>(origin.y))
                     * static_cast<double>(normal.y)
               + (static_cast<double>(point.z) - static_cast<double>(origin.z))
                     * static_cast<double>(normal.z);
    }
    bool contains(rgn::Vec3 point) const override {
        return point.finite() && project(point) <= static_cast<double>(ceiling);
    }
    rgn::TrajectorySegmentStatus
    classifySegment(rgn::Vec3 from, rgn::Vec3 to, float radius) const override {
        ++segmentQueries;
        if (pointQueries > 0)
            ++afterPointQueries;
        if (from == to) {
            ++pointQueries;
            if (changeOnPoint)
                ++revision;
            if (pointRefusal != rgn::TrajectorySegmentStatus::permitted)
                return pointRefusal;
        }
        if (std::max(project(from), project(to)) + static_cast<double>(radius)
            <= static_cast<double>(ceiling))
            return rgn::TrajectorySegmentStatus::permitted;
        ++rejected;
        if (throws)
            throw std::runtime_error("curve certificate sentinel");
        return refusal;
    }
    bool permitsSegment(rgn::Vec3 from, rgn::Vec3 to, float radius) const override {
        return classifySegment(from, to, radius) == rgn::TrajectorySegmentStatus::permitted;
    }
};
class LegacyCurvePlane final : public rgn::TrajectoryConstraint {
public:
    CurvePlane source;
    rgn::TrajectoryConstraintStamp stamp() const override {
        return source.stamp();
    }
    bool contains(rgn::Vec3 point) const override {
        return source.contains(point);
    }
    bool permitsSegment(rgn::Vec3 from, rgn::Vec3 to, float radius) const override {
        return source.permitsSegment(from, to, radius);
    }
};
inline bool adaptiveCurveCertificate() {
    using namespace rgn;
    bool ok = true;
    std::size_t variants{};
    NavigationTrajectorySettings settings;
    settings.agentRadius = .0625F;
    settings.tangentScale = 1;
    settings.maximumCurveDeviation = .5F;
    settings.maximumChordLength = 4;
    settings.maximumSamples = 64;
    settings.maximumRepairIterations = 1;
    SmoothingSettings smoothing;
    smoothing.mode = SmoothingMode::cubicHermite;
    // Host-proposed knots stay fixed; the shared fitter still owns certification.
    unsigned smoothingCalls{};
    smoothing.strategy =
        std::make_shared<const SmoothingStrategy>([&](const SmoothingContext&, std::span<Vec3>) {
            ++smoothingCalls;
            return true;
        });
    for (const auto& axes : {std::pair{Vec3{1, 0, 0}, Vec3{0, 1, 0}},
                             std::pair{Vec3{0, 1, 0}, Vec3{0, 0, 1}},
                             std::pair{Vec3{0, 0, 1}, Vec3{1, 0, 0}}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.25F, 1.F, 4.F})
                for (const Vec3 origin : {Vec3{}, Vec3{13, -7, 17}})
                    for (const bool reverse : {false, true}) {
                        const auto forward = axes.first, normal = axes.second * sign;
                        Path path;
                        path.points = {{origin},
                                       {origin + (forward + normal) * scale},
                                       {origin + forward * (2 * scale)}};
                        if (reverse)
                            std::reverse(path.points.begin(), path.points.end());
                        auto configured = settings;
                        configured.agentRadius *= scale;
                        configured.maximumCurveDeviation *= scale;
                        configured.maximumChordLength *= scale;
                        CurvePlane plane;
                        plane.origin = origin;
                        plane.normal = normal;
                        plane.ceiling *= scale;
                        smoothingCalls = 0;
                        const auto result =
                            NavigationTrajectory::build(path, plane, configured, smoothing);
                        ok &= require(smoothingCalls == 1,
                                      "certification reuses the single host proposal");
                        ok &= require(static_cast<bool>(result),
                                      "coarse tube rejection must refine a safe curve");
                        if (!result)
                            continue;
                        ok &= require(plane.rejected > 0 && plane.pointQueries > 0,
                                      "fixture exercises rejected majorants and midpoint guards");
                        for (std::size_t span = 0; span < 2; ++span)
                            for (int step = 0; step <= 32; ++step) {
                                const float parameter = static_cast<float>(step) / 32.F;
                                const float t = reverse ? 1 - parameter : parameter;
                                const auto sourceSpan = reverse ? 1 - span : span;
                                const float y = sourceSpan == 0 ? t + t * t - t * t * t
                                                                : 1 - 2 * t * t + t * t * t;
                                const auto expected =
                                    origin
                                    + forward * ((static_cast<float>(sourceSpan) + t) * scale)
                                    + normal * (y * scale);
                                const auto sample = result.trajectory->sampleSpan(span, parameter);
                                ok &= require(
                                    sample
                                        && distance(sample->position, expected)
                                               < .0001F * std::max(1.F, scale)
                                        && plane.project(sample->position)
                                                   + static_cast<double>(configured.agentRadius)
                                               <= static_cast<double>(plane.ceiling),
                                    "refinement preserves the analytic curve and full body "
                                    "clearance");
                            }
                        auto repairable = configured;
                        repairable.maximumRepairIterations = 12;
                        CurvePlane incumbentPlane = plane;
                        incumbentPlane.rejected = incumbentPlane.pointQueries =
                            incumbentPlane.segmentQueries = 0;
                        LegacyCurvePlane historical;
                        historical.source = incumbentPlane;
                        const auto incumbent = NavigationTrajectory::build(
                            path, incumbentPlane, repairable, smoothing);
                        const auto original =
                            NavigationTrajectory::build(path, historical, repairable, smoothing);
                        ok &= require(incumbent && original,
                                      "ordinary repairs must retain their certified incumbent");
                        ok &= require(incumbentPlane.segmentQueries
                                          == historical.source.segmentQueries,
                                      "an existing certificate spends no extra oracle queries");
                        if (incumbent && original) {
                            ok &= require(incumbent.trajectory->sampleCount()
                                              == original.trajectory->sampleCount(),
                                          "incumbent sample storage is unchanged");
                            for (std::size_t span = 0; span < 2; ++span)
                                for (int parameter = 0; parameter <= 16; ++parameter) {
                                    const auto a = incumbent.trajectory->sampleSpan(
                                        span, float(parameter) / 16);
                                    const auto b = original.trajectory->sampleSpan(
                                        span, float(parameter) / 16);
                                    ok &= require(a && b && a->position == b->position
                                                      && a->tangent == b->tangent
                                                      && a->curvature == b->curvature
                                                      && a->distance == b->distance,
                                                  "a tighter certificate never replaces the "
                                                  "certified incumbent");
                                }
                        }
                        ++variants;
                    }
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 1, 0}}, {{2, 0, 0}}};
    for (const auto refusal : {TrajectorySegmentStatus::budgetExceeded,
                               TrajectorySegmentStatus::staleSource,
                               TrajectorySegmentStatus::cancelled,
                               TrajectorySegmentStatus::timedOut,
                               TrajectorySegmentStatus::invalidRequest,
                               TrajectorySegmentStatus::unclassifiedRefusal}) {
        CurvePlane plane;
        plane.refusal = refusal;
        const auto result = NavigationTrajectory::build(path, plane, settings, smoothing);
        ok &= require(
            !result && plane.pointQueries == 0,
            "resource/execution/unknown refusals cannot authorize extra subdivision probes");
    }
    LegacyCurvePlane legacy;
    ok &= require(!NavigationTrajectory::build(path, legacy, settings, smoothing)
                      && legacy.source.pointQueries == 0,
                  "legacy false keeps conservative certification");
    CurvePlane intersected;
    intersected.ceiling = 1.0625F;
    auto crossing = path;
    crossing.points.back().position = {2, 1, 0};
    const auto collision = NavigationTrajectory::build(crossing, intersected, settings, smoothing);
    ok &= require(!collision
                      && collision.status == NavigationTrajectoryBuildStatus::noCollisionFreeCurve,
                  "an interior curve collision remains rejected");
    CurvePlane exhausted;
    auto limited = settings;
    limited.maximumSamples = 3;
    const auto overBudget = NavigationTrajectory::build(path, exhausted, limited, smoothing);
    ok &= require(!overBudget
                      && overBudget.status == NavigationTrajectoryBuildStatus::sampleBudgetExceeded,
                  "adaptive certificate cannot exceed the caller's sample quota");
    CurvePlane throwing;
    throwing.throws = true;
    bool caught{};
    try {
        static_cast<void>(NavigationTrajectory::build(path, throwing, settings, smoothing));
    } catch (const std::runtime_error& error) {
        caught = std::string_view(error.what()) == "curve certificate sentinel";
    }
    ok &= require(caught, "certificate callback exception propagates unchanged");
    ok &= require(variants == 72, "all transformed certificate variants execute");
    std::cout << "adaptive_curve_certificate_variants=" << variants << '\n';
    std::cout << "incumbent_certificate_variants=" << variants << '\n';
    return ok;
}

inline bool repairedCertificateVariants() {
    using namespace rgn;
    using namespace rgn_test::trajectory_certificate;
    bool ok = true;
    std::size_t variants{};
    for (const auto& axes : {std::pair{Vec3{1, 0, 0}, Vec3{0, 1, 0}},
                             std::pair{Vec3{0, 1, 0}, Vec3{0, 0, 1}},
                             std::pair{Vec3{0, 0, 1}, Vec3{1, 0, 0}}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.25F, 1.F, 4.F})
                for (const Vec3 origin : {Vec3{}, Vec3{13, -7, 17}})
                    for (const bool reverse : {false, true}) {
                        const auto forward = axes.first, normal = axes.second * sign;
                        Path path;
                        path.points = {{origin},
                                       {origin + (forward + normal) * scale},
                                       {origin + (forward * 2 + normal) * scale},
                                       {origin + forward * (3 * scale)}};
                        if (reverse)
                            std::reverse(path.points.begin(), path.points.end());
                        NavigationTrajectorySettings settings;
                        settings.agentRadius = .0625F * scale;
                        settings.maximumChordLength = 4 * scale;
                        settings.maximumCurveDeviation = .5F * scale;
                        settings.maximumRepairIterations = 1;
                        settings.maximumSamples = 64;
                        settings.tangentScale = 1;
                        SmoothingSettings smoothing;
                        smoothing.mode = SmoothingMode::cubicHermite;
                        unsigned calls{};
                        smoothing.strategy = std::make_shared<const SmoothingStrategy>(
                            [&](const SmoothingContext&, std::span<Vec3>) {
                                ++calls;
                                return true;
                            });
                        CurvePlane plane;
                        plane.origin = origin;
                        plane.normal = normal;
                        plane.ceiling = 1.140625F * scale;
                        const auto result =
                            NavigationTrajectory::build(path, plane, settings, smoothing);
                        ok &= rgn_test::trajectory_certificate::require(
                            static_cast<bool>(result),
                            "last repaired cubic must receive its own certificate");
                        ok &= rgn_test::trajectory_certificate::require(
                            calls == 1, "repair certificate must reuse the sole host proposal");
                        if (result) {
                            const auto& source = result.trajectory->sourcePath();
                            ok &=
                                require(source.points.size() == path.points.size(),
                                        "candidate exchange preserves authored source cardinality");
                            for (std::size_t i = 0; i < path.points.size(); ++i)
                                ok &= require(
                                    source.points[i].position == path.points[i].position,
                                    "candidate exchange never mutates the authored source path");
                            const auto middle = result.trajectory->sampleSpan(1, .5F);
                            ok &= rgn_test::trajectory_certificate::require(
                                middle
                                    && std::abs(plane.project(middle->position)
                                                    / static_cast<double>(scale)
                                                - 1.0625)
                                           < .0001,
                                "last certificate keeps the configured half-tangent repair");
                            for (std::size_t span = 0; span < 3; ++span)
                                for (unsigned i = 0; i <= 32; ++i) {
                                    const auto sample = result.trajectory->sampleSpan(
                                        span, static_cast<float>(i) / 32);
                                    ok &= rgn_test::trajectory_certificate::require(
                                        sample
                                            && plane.project(sample->position)
                                                       + static_cast<double>(settings.agentRadius)
                                                   <= static_cast<double>(plane.ceiling),
                                        "repaired cubic maintains full physical clearance");
                                }
                        }
                        ++variants;
                    }
    std::cout << "repaired_certificate_variants=" << variants << '\n';
    return ok && variants == 72;
}

inline bool candidateStateContracts() {
    using namespace rgn;
    bool ok = true;
    Path workspace;
    workspace.points = {{{0, 0, 0}}, {{1, 1, 0}}, {{2, 0, 0}}};
    workspace.points[1].referenceFrame = 42;
    std::vector<Vec3> positions{{0, 0, 0}, {1, 1, 0}, {2, 0, 0}};
    std::vector<float> factors(3, 1.F);
    const auto positionsData = positions.data();
    const auto workspaceData = workspace.points.data();
    const auto factorData = factors.data();
    {
        trajectory_detail::CurveCertificationCandidates candidates(
            positions, factors, workspace.points);
        positions[1].y = .75F;
        factors[1] = .5F;
        ok &= require(!candidates.refining() && !candidates.selectRepaired()
                          && candidates.tangentFactor(1) == .5F,
                      "ordinary repairs remain visible through borrowed candidate views");
        const auto repaired = positions;
        candidates.selectOriginal();
        ok &= require(candidates.refining() && positions[1].y == 1
                          && workspace.points[1].position.y == .75F && factors[1] == .5F
                          && candidates.tangentFactor(1) == 1,
                      "original selection exchanges private buffers and preserves repair factors");
        ok &=
            require(positions.data() == positionsData && workspace.points.data() == workspaceData
                        && factors.data() == factorData && workspace.points[1].referenceFrame == 42,
                    "selection retains buffer owners and untouched PathPoint metadata");
        ok &= require(candidates.selectRepaired() && positions == repaired
                          && candidates.tangentFactor(1) == .5F,
                      "the final repaired state is selected without recreating its geometry");
        ok &= require(!candidates.selectRepaired(),
                      "a consumed repaired candidate cannot be rearmed");
    }
    positions[1].y = 1;
    factors[1] = 1;
    {
        trajectory_detail::CurveCertificationCandidates candidates(
            positions, factors, workspace.points);
        candidates.selectOriginal();
        ok &= require(!candidates.selectRepaired() && positions[1].y == 1
                          && candidates.tangentFactor(1) == 1,
                      "identical candidates have no duplicate alternative");
    }
    factors[1] = .5F;
    {
        trajectory_detail::CurveCertificationCandidates candidates(
            positions, factors, workspace.points);
        candidates.selectOriginal();
        const auto originalFactor = candidates.tangentFactor(1);
        ok &= require(candidates.selectRepaired() && originalFactor == 1
                          && candidates.tangentFactor(1) == .5F,
                      "a tangent-only repair remains a distinct candidate");
    }
    static_assert(
        std::is_trivially_destructible_v<trajectory_detail::CurveCertificationCandidates>);
    std::cout << "candidate_state_contracts=7\n";
    return ok;
}

inline bool lateCertificateRefusals() {
    using namespace rgn;
    bool ok = true;
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 1, 0}}, {{2, 1, 0}}, {{3, 0, 0}}};
    NavigationTrajectorySettings settings;
    settings.agentRadius = .0625F;
    settings.tangentScale = 1;
    settings.maximumChordLength = 4;
    settings.maximumCurveDeviation = .5F;
    settings.maximumSamples = 64;
    settings.maximumRepairIterations = 1;
    SmoothingSettings smoothing;
    smoothing.mode = SmoothingMode::cubicHermite;
    unsigned calls{};
    smoothing.strategy =
        std::make_shared<const SmoothingStrategy>([&](const SmoothingContext&, std::span<Vec3>) {
            ++calls;
            return true;
        });
    for (const auto status : {TrajectorySegmentStatus::budgetExceeded,
                              TrajectorySegmentStatus::staleSource,
                              TrajectorySegmentStatus::cancelled,
                              TrajectorySegmentStatus::timedOut,
                              TrajectorySegmentStatus::invalidRequest,
                              TrajectorySegmentStatus::unclassifiedRefusal}) {
        CurvePlane plane;
        plane.ceiling = 1.140625F;
        plane.pointRefusal = status;
        calls = 0;
        const auto result = NavigationTrajectory::build(path, plane, settings, smoothing);
        ok &= require(!result && calls == 1 && plane.pointQueries == 1
                          && plane.afterPointQueries == 0,
                      "late nongeometric refusal revokes every remaining fine certificate query");
    }
    CurvePlane changing;
    changing.ceiling = 1.140625F;
    changing.changeOnPoint = true;
    const auto stale = NavigationTrajectory::build(path, changing, settings, smoothing);
    ok &= require(!stale && stale.status == NavigationTrajectoryBuildStatus::invalidPath,
                  "changed support cannot restore or publish the other candidate");
    auto limited = settings;
    limited.maximumSamples = 6;
    CurvePlane plane;
    plane.ceiling = 1.140625F;
    const auto exhausted = NavigationTrajectory::build(path, plane, limited, smoothing);
    ok &= require(!exhausted
                      && exhausted.status == NavigationTrajectoryBuildStatus::sampleBudgetExceeded,
                  "another candidate cannot bypass sample admission");
    std::cout << "late_certificate_refusals=8\n";
    return ok;
}
} // namespace rgn_test::trajectory_certificate
