#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/motion/trajectory/smoothing_strategy.h>
#include <rgn/navigation/navigation.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <string_view>
#include <utility>

#include <rgn_test/trajectory/certificate_cases.h>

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

class OpenFittingConstraint final : public rgn::TrajectoryConstraint {
public:
    mutable std::size_t queries{};
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {rgn::navigation_domains::volume, 31, 0};
    }
    bool contains(rgn::Vec3 point) const override {
        ++queries;
        return point.finite();
    }
    bool permitsSegment(rgn::Vec3 from, rgn::Vec3 to, float radius) const override {
        return contains(from) && contains(to) && std::isfinite(radius) && radius >= 0;
    }
};
bool coincidentFittingKnots() {
    using namespace rgn;
    const auto samePositionBits = [](Vec3 a, Vec3 b) {
        return std::bit_cast<std::array<std::uint32_t, 3>>(a)
               == std::bit_cast<std::array<std::uint32_t, 3>>(b);
    };
    bool ok = true;
    std::size_t variants{};
    float maximumJoinDelta{};
    float maximumCurvatureJump{};
    for (std::uint32_t id = 0;
         id <= static_cast<std::uint32_t>(SmoothingMode::gradientDescentNaturalSpline);
         ++id)
        for (unsigned repeated = 0; repeated < 3; ++repeated)
            for (float scale : {.5F, 1.F, 2.F})
                for (unsigned turn = 0; turn < 4; ++turn)
                    for (bool translated : {false, true}) {
                        const auto pose = [&](Vec3 value) {
                            for (unsigned i = 0; i < turn; ++i)
                                value = {-value.y, value.x, value.z};
                            return value * scale + (translated ? Vec3{5000, 5000, 5000} : Vec3{});
                        };
                        Path path;
                        for (unsigned i = 0; i < 3; ++i) {
                            PathPoint point;
                            point.position = pose(i == 0   ? Vec3{}
                                                  : i == 1 ? Vec3{1, 0, 0}
                                                           : Vec3{2, 1, 0});
                            point.recommendedSpeed = static_cast<float>(i + 1);
                            path.points.push_back(point);
                            if (i == repeated)
                                path.points.push_back(point);
                        }
                        path.length = pathLength(path);
                        NavigationTrajectorySettings fit;
                        fit.agentRadius = 0;
                        fit.maximumChordLength = .25F * scale;
                        fit.maximumCurveDeviation = .005F * scale;
                        SmoothingSettings smoothing;
                        smoothing.mode = static_cast<SmoothingMode>(id);
                        smoothing.maximumKnotOffset *= scale;
                        smoothing.preferredClearance *= scale;
                        OpenFittingConstraint support;
                        auto built = NavigationTrajectory::build(path, support, fit, smoothing);
                        if (!require(built && built.trajectory->valid(),
                                     "coincident knots must prepare an executable curve"))
                            return false;
                        const auto& curve = *built.trajectory;
                        if (!require(curve.sourcePath().points.size() == path.points.size(),
                                     "private compaction must preserve authored knots"))
                            return false;
                        for (std::size_t i = 0; i < path.points.size(); ++i)
                            ok &= require(samePositionBits(curve.sourcePath().points[i].position,
                                                           path.points[i].position)
                                              && curve.sourcePath().points[i].recommendedSpeed
                                                     == path.points[i].recommendedSpeed,
                                          "source positions and metadata must remain exact");
                        for (std::size_t i = 0; i < curve.segmentCount(); ++i)
                            for (float parameter : {0.F, .5F, 1.F})
                                ok &= require(curve.sampleSpan(i, parameter).has_value(),
                                              "every published fitting span must be sampleable");
                        for (std::size_t i = 0; i + 1 < curve.segmentCount(); ++i) {
                            const auto left = curve.sampleSpan(i, 1);
                            const auto right = curve.sampleSpan(i + 1, 0);
                            if (!left || !right)
                                continue;
                            const float delta = (left->tangent - right->tangent).length();
                            maximumJoinDelta = std::max(maximumJoinDelta, delta);
                            maximumCurvatureJump =
                                std::max(maximumCurvatureJump,
                                         std::abs(left->curvature - right->curvature) * scale);
                            if (smoothingCurve(smoothing.mode) != SmoothingCurve::polyline)
                                ok &= require(delta <= 8 * std::numeric_limits<float>::epsilon(),
                                              "nondegenerate smooth joins retain tangent direction "
                                              "within float roundoff");
                        }
                        ++variants;
                    }
    OpenFittingConstraint support;
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}, {{1, 0, 0}}, {{2, 1, -0.F}}};
    NavigationTrajectorySettings fit;
    fit.agentRadius = 0;
    fit.maximumChordLength = 10;
    SmoothingSettings smoothing;
    smoothing.mode = SmoothingMode::linear;
    std::size_t calls{};
    smoothing.strategy = std::make_shared<SmoothingStrategy>([&](const SmoothingContext& context,
                                                                 std::span<Vec3> points) {
        ++calls;
        return context.source.size() == path.points.size() && points.size() == path.points.size()
               && samePositionBits(points.front(), path.points.front().position)
               && samePositionBits(points.back(), path.points.back().position);
    });
    auto custom = NavigationTrajectory::build(path, support, fit, smoothing);
    ok &= require(custom && calls == 1 && custom.trajectory->segmentCount() == 2,
                  "custom proposal keeps its raw input count before private compaction");
    fit.maximumSamples = 3;
    support.queries = 0;
    const auto quota = NavigationTrajectory::build(path, support, fit, smoothing);
    ok &= require(!quota && quota.status == NavigationTrajectoryBuildStatus::sampleBudgetExceeded
                      && calls == 1 && support.queries == 0,
                  "raw source quota must refuse before callbacks without deduplication credit");
    fit.maximumSamples = NavigationTrajectorySettings{}.maximumSamples;
    smoothing.strategy.reset();
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}, {{0, 0, 0}}, {{-1, 0, 0}}};
    auto returning = NavigationTrajectory::build(path, support, fit, smoothing);
    ok &= require(returning && returning.trajectory->segmentCount() == 3,
                  "nonadjacent revisits must remain ordered spans");
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}, {{0, 0, 0}}};
    smoothing.maximumKnotOffset = 2;
    smoothing.strategy =
        std::make_shared<SmoothingStrategy>([](const SmoothingContext&, std::span<Vec3> points) {
            points[1] = points.front();
            return true;
        });
    const auto collapsed = NavigationTrajectory::build(path, support, fit, smoothing);
    ok &= require(!collapsed && collapsed.status == NavigationTrajectoryBuildStatus::invalidPath,
                  "a legal callback cannot publish a wholly collapsed private proposal");
    smoothing.strategy.reset();
    path.points = {{{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}}};
    auto stationary = NavigationTrajectory::build(path, support, fit, smoothing);
    ok &= require(!stationary && stationary.status == NavigationTrajectoryBuildStatus::invalidPath,
                  "a wholly stationary source cannot publish a zero-length trajectory");
    std::cout << "coincident_fitting_variants=" << variants
              << " max_join_delta=" << maximumJoinDelta
              << " max_curvature_jump_times_scale=" << maximumCurvatureJump << '\n';
    return ok;
}
} // namespace

int main() {
    using namespace rgn;
    bool ok = true;
    ok &= retargetCache();
    ok &= shortenedTrajectory();
    ok &= linearSamplingProperties();
    ok &= coincidentFittingKnots();
    ok &= rgn_test::trajectory_certificate::adaptiveCurveCertificate();
    ok &= rgn_test::trajectory_certificate::repairedCertificateVariants();
    ok &= rgn_test::trajectory_certificate::candidateStateContracts();
    ok &= rgn_test::trajectory_certificate::lateCertificateRefusals();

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
