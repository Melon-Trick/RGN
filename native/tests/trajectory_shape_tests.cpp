#include <rgn/navigation/navigation.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class NarrowBandConstraint final : public rgn::TrajectoryConstraint {
public:
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {rgn::navigation_domains::ground, 1, revision};
    }
    bool contains(rgn::Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(rgn::Vec3 start, rgn::Vec3 end, float radius) const override {
        if (changeDuringValidation)
            ++revision;
        start.y -= translationY;
        end.y -= translationY;
        // Analytic strip intersection: inside 1 <= x <= 2, the whole chord must remain
        // in |y-1| + radius <= 0.02. Outside the strip this test scene is unconstrained.
        if (start.x > end.x)
            std::swap(start, end);
        if (end.x < 1.0F || start.x > 2.0F)
            return true;
        const float span = end.x - start.x;
        const float first = span > 0.0F ? std::clamp((1.0F - start.x) / span, 0.0F, 1.0F) : 0.0F;
        const float last = span > 0.0F ? std::clamp((2.0F - start.x) / span, 0.0F, 1.0F) : 1.0F;
        const float firstY = start.y + (end.y - start.y) * first;
        const float lastY = start.y + (end.y - start.y) * last;
        return std::max(std::abs(firstY - 1.0F), std::abs(lastY - 1.0F)) + radius <= 0.02F;
    }
    mutable std::uint64_t revision{1};
    bool changeDuringValidation{};
    float translationY{};
};

bool retargetCache() {
    using namespace rgn;
    const auto volume = Volume::empty({{0, 0, 0}, {8, 8, 4}}, {0.5F, 0, 32'768});
    if (!volume)
        return false;
    Path path;
    path.points = {{{1, 1, 1}}, {{6, 1, 1}}};
    bool ok = true;
    for (const bool primed : {false, true}) {
        auto built = NavigationTrajectory::build(path, *volume.volume);
        if (!built)
            return false;
        auto& trajectory = *built.trajectory;
        NavigationTrajectoryTracker tracker;
        const auto update = [&](Vec3 target) {
            return tracker.update(trajectory, *volume.volume, path.points.front().position, target);
        };
        if (primed)
            ok &= require(update({6, 1, 1}) == NavigationTrajectoryTrackingStatus::retargeted,
                          "the first accepted target must establish the tracking cache");
        for (int attempt = 0; attempt < 3; ++attempt)
            ok &= require(update({10, 1, 1}) == NavigationTrajectoryTrackingStatus::replanRequired
                              && trajectory.sourcePath().points.back().position == Vec3{6, 1, 1},
                          "a refused target must never become current on a later observation");
        ok &= require(update({10.1F, 1, 1}) == NavigationTrajectoryTrackingStatus::replanRequired,
                      "a target near a refused target must still require replanning");
        ok &= require(update({6, 2, 1}) == NavigationTrajectoryTrackingStatus::retargeted
                          && update({6, 2, 1}) == NavigationTrajectoryTrackingStatus::current,
                      "a later valid target must recover and then reuse its accepted curve");
        ok &= require(
            update({6, 2.1F, 1}) == NavigationTrajectoryTrackingStatus::current
                && update({6, 2.2F, 1}) == NavigationTrajectoryTrackingStatus::current
                && update({6, 2.3F, 1}) == NavigationTrajectoryTrackingStatus::retargeted
                && trajectory.sourcePath().points.back().position == Vec3{6, 2.3F, 1},
            "small target movements must accumulate relative to the last accepted endpoint");
        ok &= require(trajectory.retarget(*volume.volume, {6, 4, 1})
                              == NavigationTrajectoryBuildStatus::success
                          && update({6, 2.3F, 1}) == NavigationTrajectoryTrackingStatus::retargeted
                          && trajectory.sourcePath().points.back().position == Vec3{6, 2.3F, 1},
                      "external retargeting must invalidate the remembered endpoint");
    }
    return ok;
}

bool shortenedTrajectory() {
    using namespace rgn;
    const auto volume = Volume::empty({{-8, -8, -8}, {10, 10, 10}}, {0.5F, 0, 262'144});
    if (!require(static_cast<bool>(volume), "shortening fixture volume must be available"))
        return false;
    bool ok = true;
    for (const Vec3 axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.0F, 1.0F})
            for (const Vec3 origin : {Vec3{1, 1, 1}, Vec3{-1, 2, 2}})
                for (const float newLength : {1.0F, 4.5F})
                    for (const bool maintained : {false, true}) {
                        const Vec3 direction = axis * sign;
                        Path path;
                        path.points = {{origin}, {origin + direction * 6.0F}};
                        auto built = NavigationTrajectory::build(path, *volume.volume);
                        MovementController controller;
                        if (!require(built
                                         && controller.setTrajectory(std::move(*built.trajectory)),
                                     "shortening fixture curve must be available"))
                            return false;
                        MovementState state;
                        // Consume the old curve through ordered host observations.
                        for (int step = 0; step <= 40; ++step) {
                            state.position = origin + direction * (static_cast<float>(step) / 8);
                            ok &= require(controller.update(state, 0.05F).valid,
                                          "the original trajectory must remain followable");
                        }
                        const Vec3 destination = origin + direction * newLength;
                        if (maintained)
                            ok &= require(controller.maintainTrajectory(
                                              *volume.volume, state.position, destination)
                                              == NavigationTrajectoryTrackingStatus::retargeted,
                                          "maintenance must accept the shorter curve");
                        else
                            ok &= require(controller.retargetTrajectory(*volume.volume, destination)
                                              == NavigationTrajectoryBuildStatus::success,
                                          "direct retargeting must accept the shorter curve");
                        // Repeated stationary observations must keep requesting a return,
                        // even when the new arc is exhausted but its endpoint is still distant.
                        for (int repeat = 0; repeat < 3; ++repeat) {
                            const auto command = controller.update(state, 0.05F);
                            ok &= require(
                                command.valid && !command.reachedPathEnd
                                    && command.remainingDistance >= 5.0F - newLength - 0.001F
                                    && dot(command.desiredVelocity, direction) < 0,
                                "a shortened trajectory must keep steering to its endpoint");
                        }
                        for (int step = 1; step <= 100; ++step) {
                            state.position =
                                origin
                                + direction
                                      * (5.0F
                                         + (newLength - 5.0F) * static_cast<float>(step) / 100);
                            const auto command = controller.update(state, 0.05F);
                            const float remaining = distance(state.position, destination);
                            ok &= require(command.valid && command.desiredVelocity.finite(),
                                          "return observations must produce finite commands");
                            if (remaining > MovementControllerSettings{}.waypointTolerance)
                                ok &= require(!command.reachedPathEnd && command.desiredSpeed > 0,
                                              "arrival must wait for endpoint proximity");
                            if (step == 100)
                                ok &= require(
                                    command.reachedPathEnd && command.remainingDistance == 0,
                                    "the new endpoint must eventually complete the curve");
                        }
                    }
    return ok;
}

bool linearSamplingProperties() {
    using namespace rgn;
    const auto built = Volume::empty({{-128, -128, -128}, {128, 128, 128}}, {8.F, 0, 32768});
    if (!require(static_cast<bool>(built), "sampling property volume must build"))
        return false;
    bool ok = true;
    std::uint64_t checked{};
    constexpr float tolerance = 2.0e-5F;
    for (const Vec3 axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.0001F, .015625F, 1.F, 8.F})
                for (const Vec3 origin : {Vec3{}, Vec3{13, -7, 17}}) {
                    const Vec3 direction = axis * sign;
                    Path path;
                    path.points = {{origin}, {origin + direction * (5.F * scale)}};
                    NavigationTrajectorySettings settings;
                    settings.agentRadius = 0.F;
                    auto curve = NavigationTrajectory::build(path, *built.volume, settings);
                    if (!require(static_cast<bool>(curve), "scaled linear trajectory must build"))
                        return false;
                    for (int index = 0; index <= 64; ++index) {
                        const float parameter = static_cast<float>(index) / 64.F;
                        const auto sample = curve.trajectory->sampleSpan(0, parameter);
                        ok &= require(
                            sample && sample->curvature == 0.F
                                && dot(sample->tangent, direction) >= 1.F - tolerance
                                && sample->facing == sample->tangent,
                            "linear spans keep zero curvature and orientation at every scale");
                        if (sample) {
                            const Vec3 displacement = sample->position - origin;
                            ok &= require(cross(displacement, direction).lengthSquared() == 0.F,
                                          "sampling must never create a transverse displacement");
                        }
                        ++checked;
                    }
                    const auto start = curve.trajectory->sampleSpan(0, 0.F);
                    const auto end =
                        curve.trajectory->sampleSpan(curve.trajectory->segmentCount() - 1, 1.F);
                    ok &= require(start && end && start->position == path.points.front().position
                                      && end->position == path.points.back().position,
                                  "sampling retains exact endpoints for transformed linear spans");
                }
    std::cout << "linear_sampling_properties=" << checked << '\n';
    return ok;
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
    bool throws{};
    mutable unsigned rejected{}, pointQueries{}, segmentQueries{};
    bool concurrentTrajectoryQueries() const noexcept override {
        return false;
    }
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {rgn::navigation_domains::volume, 81, 1};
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
        if (from == to)
            ++pointQueries;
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
bool adaptiveCurveCertificate() {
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

} // namespace

int main() {
    using namespace rgn;
    bool ok = true;
    ok &= retargetCache();
    ok &= shortenedTrajectory();
    ok &= linearSamplingProperties();
    ok &= adaptiveCurveCertificate();

    NarrowBandConstraint band;
    Path straight;
    straight.points = {{{0, 1, 0}}, {{3, 1, 0}}};
    NavigationTrajectorySettings straightSettings;
    straightSettings.maximumChordLength = 10.0F;
    straightSettings.maximumCurveDeviation = 0.25F;
    straightSettings.agentRadius = 0.01F;
    const auto straightFit = NavigationTrajectory::build(straight, band, straightSettings);
    ok &= require(straightFit && straightFit.trajectory->sampleCount() == 2,
                  "a straight curve must not pay the configured maximum deviation as clearance");
    straightSettings.agentRadius = 0.03F;
    ok &= require(!NavigationTrajectory::build(straight, band, straightSettings),
                  "using a tight curve bound must still enforce physical body clearance");
    straightSettings.agentRadius = 0.01F;
    band.translationY = 1'000'000;
    for (auto& point : straight.points)
        point.position.y += band.translationY;
    const auto translatedFit = NavigationTrajectory::build(straight, band, straightSettings);
    ok &= require(static_cast<bool>(translatedFit),
                  "constant world coordinates must not create a fictitious curve excursion");
    if (translatedFit)
        for (int sample = 0; sample <= 1'000; ++sample) {
            const auto point =
                translatedFit.trajectory->sampleNormalized(static_cast<float>(sample) / 1'000);
            ok &= require(
                point && point->position.y == 1'000'001 && point->tangent.y == 0,
                "translation must not introduce lateral jitter or rotate a straight tangent");
        }
    band.translationY = 0;
    Path inflection;
    inflection.points = {{{0, 0, 0}}, {{1, 1, 0}}, {{2, 1, 0}}, {{3, 2, 0}}};
    NavigationTrajectorySettings constrainedSettings;
    constrainedSettings.maximumChordLength = 10.0F;
    for (const float deviation : {0.001F, 0.25F}) {
        constrainedSettings.maximumCurveDeviation = deviation;
        auto constrained = NavigationTrajectory::build(inflection, band, constrainedSettings);
        ok &= require(constrained && constrained.trajectory->validFor(band),
                      "the common fitter must accept a non-Volume constraint");
        if (constrained) {
            for (int index = 0; index <= 1'000; ++index) {
                const auto sample =
                    constrained.trajectory->sampleNormalized(static_cast<float>(index) / 1'000.0F);
                if (sample && sample->position.x >= 1.0F && sample->position.x <= 2.0F)
                    ok &=
                        require(std::abs(sample->position.y - 1.0F) <= 0.02F,
                                "opposite S-curve excursions must not escape a narrow constraint");
            }
            ++band.revision;
            ok &= require(!constrained.trajectory->validFor(band),
                          "generic constraint revisions must invalidate trajectories");
        }
    }
    band.changeDuringValidation = true;
    ok &= require(!NavigationTrajectory::build(inflection, band, constrainedSettings),
                  "a changing constraint must never publish a validated trajectory");

    const NavigationShape sphere = NavigationShape::sphere(2.0F);
    const NavigationShape capsule = NavigationShape::capsule(1.0F, 2.0F);
    const NavigationShape box = NavigationShape::orientedBox({2.0F, 1.0F, 0.5F});
    ok &= require(sphere.valid() && capsule.valid() && box.valid(),
                  "standard navigation shapes must be valid");
    ok &= require(std::abs(sphere.supportRadius({1.0F, 0.0F, 0.0F}) - 2.0F) < 1.0e-5F
                      && std::abs(capsule.supportRadius({0.0F, 0.0F, 1.0F}) - 3.0F) < 1.0e-5F
                      && std::abs(capsule.supportRadius({1.0F, 0.0F, 0.0F}) - 1.0F) < 1.0e-5F
                      && std::abs(box.supportRadius({1.0F, 0.0F, 0.0F}) - 2.0F) < 1.0e-5F,
                  "shape support radii must respect direction and orientation");

    const auto built =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 4.0F}}, {0.5F, 0.0F, 32'768});
    ok &= require(static_cast<bool>(built), "trajectory fixture volume must build");
    if (!built)
        return EXIT_FAILURE;

    Path path;
    path.points = {{{0.75F, 0.75F, 1.0F}}, {{3.5F, 5.5F, 1.0F}}, {{7.25F, 0.75F, 1.0F}}};
    NavigationTrajectorySettings settings;
    settings.agentRadius = 0.1F;
    settings.maximumChordLength = 0.2F;
    settings.maximumCurveDeviation = 0.01F;
    auto trajectory = NavigationTrajectory::build(path, *built.volume, settings);
    ok &= require(trajectory && trajectory.trajectory->segmentCount() == 2
                      && trajectory.trajectory->sampleCount() > 20
                      && trajectory.trajectory->validFor(*built.volume),
                  "a collision-safe continuous trajectory must build from a path");
    if (!trajectory)
        return EXIT_FAILURE;

    Vec3 previous = path.points.front().position;
    constexpr float samplingStep = 0.05F;
    const auto samplingStepCount =
        static_cast<std::size_t>(std::ceil(trajectory.trajectory->length() / samplingStep));
    for (std::size_t index = 0; index <= samplingStepCount; ++index) {
        const float selected =
            std::min(trajectory.trajectory->length(), static_cast<float>(index) * samplingStep);
        const auto sample = trajectory.trajectory->sample(selected);
        ok &= require(sample
                          && NavigationRaycaster::lineOfSight(
                              *built.volume, previous, sample->position, settings.agentRadius),
                      "every sampled trajectory chord must remain collision free");
        if (sample)
            previous = sample->position;
    }
    const auto midpoint = trajectory.trajectory->sampleNormalized(0.5F);
    ok &= require(midpoint && midpoint->valid() && midpoint->curvature >= 0.0F,
                  "trajectory sampling must expose tangent and curvature");

    const Vec3 retargetedGoal{7.25F, 2.0F, 1.0F};
    ok &= require(trajectory.trajectory->retarget(*built.volume, retargetedGoal)
                      == NavigationTrajectoryBuildStatus::success,
                  "retargeting must update the continuous curve without graph search");
    const auto endpoint = trajectory.trajectory->sampleNormalized(1.0F);
    ok &= require(endpoint && distance(endpoint->position, retargetedGoal) < 1.0e-4F,
                  "retargeting must commit the new endpoint atomically");

    MovementController controller;
    ok &= require(controller.setTrajectory(std::move(*trajectory.trajectory)),
                  "movement controllers must accept continuous trajectories directly");
    ok &= require(
        controller.maintainTrajectory(*built.volume, path.points.front().position, retargetedGoal)
            == NavigationTrajectoryTrackingStatus::retargeted,
        "movement controllers must maintain moving trajectory targets automatically");
    ok &= require(controller.retargetTrajectory(*built.volume, {7.25F, 3.0F, 1.0F})
                          == NavigationTrajectoryBuildStatus::success
                      && controller.maintainTrajectory(
                             *built.volume, path.points.front().position, retargetedGoal)
                             == NavigationTrajectoryTrackingStatus::retargeted
                      && controller.trajectory()->sourcePath().points.back().position
                             == retargetedGoal,
                  "controller maintenance must detect a successful direct retarget after caching");
    MovementState movement;
    movement.position = path.points.front().position;
    const MovementCommand command = controller.update(movement, 0.05F);
    ok &= require(command.valid && command.desiredForward.lengthSquared() > 0.5F
                      && controller.hasTrajectory(),
                  "trajectory following must produce curvature-aware movement commands");

    ok &= require(built.volume->setOccupied(Int3{1, 1, 1}, true) && controller.trajectory()
                      && !controller.trajectory()->validFor(*built.volume),
                  "volume mutations must invalidate trajectory revision checks");

    NavigationTrajectorySettings exhausted = settings;
    exhausted.maximumSamples = 2;
    const auto overBudget = NavigationTrajectory::build(path, *built.volume, exhausted);
    ok &= require(!overBudget
                      && overBudget.status == NavigationTrajectoryBuildStatus::sampleBudgetExceeded,
                  "trajectory construction must enforce its sample budget");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
