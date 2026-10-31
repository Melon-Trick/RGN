#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/steering_landmark_contract.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string_view>

using namespace rgn;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
// Convex half-space: endpoint inclusion certifies the complete swept segment.
class HalfSpace final : public TrajectoryConstraint {
public:
    Vec3 normal;
    float limit{};
    mutable std::size_t checks{};
    TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && dot(p, normal) <= limit;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        ++checks;
        return contains(a + normal * radius) && contains(b + normal * radius);
    }
};
struct Sample {
    Vec3 position;
    float arc;
};

enum class ProgressObservation {
    forward,
    behind,
    beyondWindow,
    otherFrame,
    otherVolume,
    incomingFrame,
    incomingVolume
};
struct ProgressCase {
    float scale;
    std::size_t axis;
    float sign;
    unsigned hop;
    ProgressObservation observation;
    bool constrained;
};
void checkOutgoingProgressCase(const ProgressCase& value) {
    const std::array axes{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    const auto incoming = axes[value.axis] * value.sign;
    const auto departing = axes[(value.axis + 1) % axes.size()] * value.sign;
    const auto center = Vec3{32, -16, 8} * value.scale;
    auto seam = center;
    if (value.hop == 1) {
        auto& component = value.axis == 0 ? seam.x : (value.axis == 1 ? seam.y : seam.z);
        component = std::nextafter(component, value.sign * std::numeric_limits<float>::infinity());
    } else if (value.hop > 1) {
        seam += incoming * ((value.hop == 2 ? .125F : .5F) * value.scale);
    }
    Path path;
    path.points = {{{center - incoming * (4 * value.scale)}},
                   {{center}},
                   {{seam}},
                   {{center + departing * (10 * value.scale)}}};
    if (value.observation == ProgressObservation::otherFrame)
        path.points.back().referenceFrame = 1;
    if (value.observation == ProgressObservation::otherVolume)
        path.points.back().volume = 1;
    if (value.observation == ProgressObservation::incomingFrame) {
        path.points[2].referenceFrame = 1;
        path.points[3].referenceFrame = 1;
    }
    if (value.observation == ProgressObservation::incomingVolume) {
        path.points[2].volume = 1;
        path.points[3].volume = 1;
    }
    HalfSpace support;
    support.normal = axes[(value.axis + 2) % axes.size()];
    support.limit = dot(center, support.normal) + value.scale;
    const auto* oracle = value.constrained ? &support : nullptr;
    const float clearance = .25F * value.scale;
    NavigationPathFollower follower({.25F * value.scale,
                                     2 * value.scale,
                                     2 * value.scale,
                                     8 * value.scale,
                                     2 * value.scale,
                                     .25F * value.scale});
    require(follower.setPath(path), "outgoing progress fixture admission");
    require(follower.follow(path.points.front().position, {}, .03125F, oracle, clearance).valid
                && follower.cursor() == 1,
            "prime the ordered cursor before the seam");
    float advance = .5F * value.scale;
    if (value.observation == ProgressObservation::behind)
        advance = -advance;
    if (value.observation == ProgressObservation::beyondWindow)
        advance = 4 * value.scale;
    const auto position = center + departing * advance;
    static_cast<void>(follower.follow(position, {}, .03125F, oracle, clearance));
    const bool progressed = value.observation == ProgressObservation::forward && value.hop < 3;
    require(follower.cursor() == (progressed ? 3U : 2U),
            "only nearby forward observations consume an ordered outgoing leg");
    // Two start checks, at most three consumed knots and two successful previews.
    // The progress calculation itself must not add an oracle call or another work grant.
    require(support.checks <= 7, "outgoing progress adds no geometric queries");
}
void checkOutgoingProgress() {
    std::size_t variants{};
    for (const float scale : {.125F, 1.F, 16.F})
        for (const std::size_t axis : {0U, 1U, 2U})
            for (const float sign : {-1.F, 1.F})
                for (const unsigned hop : {0U, 1U, 2U, 3U})
                    for (const auto observation : {ProgressObservation::forward,
                                                   ProgressObservation::behind,
                                                   ProgressObservation::beyondWindow,
                                                   ProgressObservation::otherFrame,
                                                   ProgressObservation::otherVolume,
                                                   ProgressObservation::incomingFrame,
                                                   ProgressObservation::incomingVolume})
                        for (const bool constrained : {false, true}) {
                            checkOutgoingProgressCase(
                                {scale, axis, sign, hop, observation, constrained});
                            ++variants;
                        }
    std::cout << "outgoing_progress_variants=" << variants << '\n';
}

void checkOriginFallback() {
    for (const auto axis : std::array{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.01F, 1.F, 100.F})
                for (const std::size_t budget : {0U, 1U, 8U, 32U}) {
                    HalfSpace constraint;
                    constraint.normal = axis * sign;
                    const auto origin = constraint.normal * (4 * scale);
                    const float radius = scale / 2;
                    constraint.limit = dot(origin + constraint.normal * radius, constraint.normal);
                    const auto position = origin - constraint.normal * scale;
                    const auto sample = [&](float arc) -> std::optional<Sample> {
                        // Every forward sample lies beyond the support; the exact origin is safe.
                        return Sample{origin + constraint.normal * (arc - 7 * scale), arc};
                    };
                    const auto found = motion_detail::visibleSteeringTarget(
                        &constraint, position, radius, 7 * scale, 9 * scale, budget, sample);
                    require(constraint.checks <= budget + 1, "visibility work stays bounded");
                    if (budget == 0) {
                        require(!found, "zero refinement budget does not authorize another query");
                    } else {
                        require(found
                                    && constraint.permitsSegment(position, found->position, radius),
                                "return an accessible route connector instead of false refusal");
                    }
                    constraint.limit = dot(position, constraint.normal) - radius;
                    constraint.checks = 0;
                    require(
                        !motion_detail::visibleSteeringTarget(
                            &constraint, position, radius, 7 * scale, 9 * scale, budget, sample),
                        "a blocked origin must never become an uncertified fallback");
                    require(constraint.checks <= budget + 1, "refusal stays bounded too");
                }
}
void checkBudgetedRejoin() {
    for (const auto axis : std::array{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.01F, 1.F, 100.F})
                for (const std::size_t budget : {0U, 1U, 2U, 8U, 32U}) {
                    HalfSpace constraint;
                    constraint.normal = axis * sign;
                    const auto blocked = [&](float arc) -> std::optional<Sample> {
                        return Sample{constraint.normal * ((1 + arc) * scale), arc};
                    };
                    const std::optional<Sample> rejoin = Sample{-constraint.normal * scale, -1};
                    const auto found = motion_detail::visibleSteeringTarget(
                        &constraint, {}, 0, 0, 2, budget, blocked, rejoin);
                    require(bool(found) == (budget > 0),
                            "an explicit route origin replaces only the already permitted origin "
                            "probe");
                    require(!found || found->position == rejoin->position,
                            "only the certified consumed connector is returned");
                    require(constraint.checks <= budget + 1, "rejoin adds no visibility queries");
                    constraint.checks = 0;
                    const auto accessible = [&](float arc) -> std::optional<Sample> {
                        return Sample{-constraint.normal * ((1 + arc) * scale), arc};
                    };
                    const auto original = motion_detail::visibleSteeringTarget(
                        &constraint, {}, 0, 0, 2, budget, accessible, rejoin);
                    require(original && original->arc == 2,
                            "an accessible forward sample precedes the route origin");
                    require(constraint.checks <= budget + 1, "origin preference stays bounded");
                    constraint.checks = 0;
                    const std::optional<Sample> refused = Sample{constraint.normal * scale, -1};
                    require(!motion_detail::visibleSteeringTarget(
                                &constraint, {}, 0, 0, 2, budget, blocked, refused),
                            "an inaccessible rejoin is never published");
                    require(constraint.checks <= budget + 1, "refused rejoin stays bounded");
                }
}

class CornerOracleFailure final : public std::runtime_error {
public:
    CornerOracleFailure() : std::runtime_error("retained corner oracle failed") {}
};
// Free region u+abs(v)>=0, extruded along the third axis. The only kink along
// a segment is v=0, so endpoints plus that crossing certify the entire chord.
// sqrt(2)*r is a conservative Lipschitz inset for positive tubes, no epsilon.
class NotchedSupport final : public TrajectoryConstraint {
public:
    Vec3 right, forward;
    bool blockExtension{};
    float obstacleScale{};
    mutable std::size_t checks{};
    std::size_t throwAt{};
    TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    double coordinate(Vec3 point, Vec3 axis) const {
        return double(point.x) * double(axis.x) + double(point.y) * double(axis.y)
               + double(point.z) * double(axis.z);
    }
    // Optional disk on the incoming extension, extruded along the third axis.
    // The original incoming/outgoing route chords avoid it. Exact closest-point
    // segment distance certifies this additional obstacle without sampling.
    bool diskClear(double au, double av, double bu, double bv, float radius) const {
        if (obstacleScale == 0)
            return true;
        const auto unit = double(obstacleScale) / std::sqrt(5.);
        const auto u = .125 * unit, v = .25 * unit;
        const auto du = bu - au, dv = bv - av;
        const auto squared = du * du + dv * dv;
        const auto t =
            squared > 0 ? std::clamp(((u - au) * du + (v - av) * dv) / squared, 0., 1.) : 0.;
        const auto x = au + t * du - u, y = av + t * dv - v;
        const auto margin = .025 * double(obstacleScale) + double(radius);
        return x * x + y * y > margin * margin;
    }
    bool contains(Vec3 point) const override {
        const auto u = coordinate(point, right), v = coordinate(point, forward);
        return point.finite() && u + std::abs(v) >= 0 && (!blockExtension || u <= 0)
               && diskClear(u, v, u, v, 0);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        ++checks;
        if (throwAt != 0 && checks == throwAt)
            throw CornerOracleFailure{};
        if (!a.finite() || !b.finite() || !std::isfinite(radius) || radius < 0)
            return false;
        const auto au = coordinate(a, right), av = coordinate(a, forward),
                   bu = coordinate(b, right), bv = coordinate(b, forward);
        const auto margin = std::sqrt(2.) * double(radius);
        const auto allowed = [&](double u, double v) {
            return u + std::abs(v) >= margin && (!blockExtension || u <= 0);
        };
        if (!allowed(au, av) || !allowed(bu, bv) || !diskClear(au, av, bu, bv, radius))
            return false;
        if ((av < 0 && bv > 0) || (av > 0 && bv < 0)) {
            const auto fraction = av / (av - bv);
            return allowed(au + (bu - au) * fraction, 0);
        }
        return true;
    }
};
enum class CornerMode {
    continuation,
    zeroBudget,
    blocked,
    boundary,
    exception
};
struct CornerCase {
    float scale, gap, height;
    std::size_t axis, duplicates;
    float sign;
    CornerMode mode;
    unsigned boundary{};
    bool obstructIncoming{};
};
void checkRetainedCorner(const CornerCase& value) {
    const std::array axes{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    NotchedSupport support;
    support.right = axes[value.axis] * value.sign;
    support.forward = axes[(value.axis + 1) % axes.size()];
    support.blockExtension = value.mode == CornerMode::blocked;
    support.obstacleScale = value.obstructIncoming ? value.scale : 0;
    const auto normal = axes[(value.axis + 2) % axes.size()];
    const auto previous = (support.right * -.5F - support.forward) * value.scale;
    const auto next = (support.right * -.5F + support.forward) * value.scale;
    Path path;
    path.points.push_back({previous});
    for (std::size_t i = 0; i <= value.duplicates; ++i)
        path.points.push_back({Vec3{}});
    path.points.push_back({next});
    path.points.push_back({next + support.forward * (3 * value.scale)});
    if (value.mode == CornerMode::boundary) {
        if (value.boundary == 0)
            path.points.front().referenceFrame = 1;
        if (value.boundary == 1) {
            path.points[path.points.size() - 2].referenceFrame = 1;
            path.points.back().referenceFrame = 1;
        }
        if (value.boundary == 2)
            path.points.front().volume = 1;
        if (value.boundary == 3) {
            path.points[path.points.size() - 2].volume = 1;
            path.points.back().volume = 1;
        }
    }
    NavigationPathFollower follower({.25F * value.scale,
                                     value.scale,
                                     2 * value.scale,
                                     8 * value.scale,
                                     2 * value.scale,
                                     .25F * value.scale});
    require(follower.setPath(path), "retained corner fixture admitted");
    for (std::size_t i = 1; i < path.points.size(); ++i)
        require(support.permitsSegment(path.points[i - 1].position, path.points[i].position, 0),
                "both original route legs remain supported around the extra obstacle");
    constexpr float interval = 1.F / 64;
    const auto refinements = value.mode == CornerMode::zeroBudget ? 0U
                             : value.obstructIncoming             ? 1U
                                                                  : 3U;
    require(follower.follow(previous, {}, interval, &support, 0, refinements).valid
                && follower.cursor() == 1,
            "prime the original incoming leg without a replacement path");
    const auto position =
        -support.forward * (value.gap * value.scale) + normal * (value.height * value.scale);
    require(support.permitsSegment(position, {}, 0) && !support.permitsSegment(position, next, 0),
            "source and corner are supported but the outgoing shortcut crosses the notch");
    support.checks = 0;
    // Each coincident source knot keeps its existing visibility query before
    // the outgoing probe and target selection; those are not refinement work.
    const auto selectionQuery = value.duplicates + 3;
    support.throwAt = value.mode == CornerMode::exception ? selectionQuery : 0U;
    NavigationDesiredMotion motion;
    bool threw{};
    try {
        motion = follower.follow(position, {}, interval, &support, 0, refinements);
    } catch (const CornerOracleFailure&) {
        threw = true;
    }
    const auto checks = support.checks;
    support.throwAt = 0;
    require(threw == (value.mode == CornerMode::exception), "original oracle exception preserved");
    require(follower.cursor() == 1 + value.duplicates,
            "proposal never consumes the retained outgoing corner");
    require(checks <= value.duplicates + std::size_t(refinements) + 3,
            "source, outgoing and bounded target queries share their original scopes");
    if (threw) {
        require(checks == selectionQuery, "no callback after the failing geometric query");
        return;
    }
    require(motion.valid && !motion.reachedPathEnd
                && support.permitsSegment(position, motion.target, 0),
            "only the supported candidate is returned, without arrival");
    if (value.mode != CornerMode::continuation) {
        require(motion.target == Vec3{},
                "no extension without its budget, geometry or route-space contract");
        return;
    }
    require(
        dot(motion.target, support.right) > 0 && distance(motion.target, position) <= value.scale,
        "retained corner admits a bounded forward continuation instead of its stationary point");
    require(distance(motion.target, {}) <= follower.settings().waypointTolerance,
            "continuation stays in the user's waypoint neighbourhood");
    const auto continued = follower.follow(motion.target, {}, interval, &support, 0, refinements);
    require(continued.valid && !continued.reachedPathEnd
                && follower.cursor() >= 2 + value.duplicates,
            "only a subsequent observation with a visible outgoing leg consumes the corner");
}
void retainedCornerFamily(CornerCase value, std::array<std::size_t, 5>& counts) {
    for (std::size_t mode = 0; mode < counts.size(); ++mode) {
        value.mode = static_cast<CornerMode>(mode);
        const unsigned boundaries = value.mode == CornerMode::boundary ? 4U : 1U;
        for (unsigned boundary = 0; boundary < boundaries; ++boundary) {
            value.boundary = boundary;
            checkRetainedCorner(value);
            ++counts[mode];
        }
    }
}
void retainedCornerVariants(bool obstructIncoming, std::array<std::size_t, 5>& counts) {
    for (float scale : {.125F, 1.F, 16.F})
        for (std::size_t axis : {0U, 1U, 2U})
            for (float sign : {-1.F, 1.F})
                for (float gap : {.03125F, .00001F, .0000000001F})
                    for (float height : {0.F, -.05F})
                        for (std::size_t duplicates : {0U, 2U})
                            retainedCornerFamily({scale,
                                                  gap,
                                                  height,
                                                  axis,
                                                  duplicates,
                                                  sign,
                                                  CornerMode::continuation,
                                                  0,
                                                  obstructIncoming},
                                                 counts);
}
void checkRetainedCorners() {
    std::array<std::size_t, 5> counts{};
    for (bool obstructIncoming : {false, true})
        retainedCornerVariants(obstructIncoming, counts);
    require(counts == std::array<std::size_t, 5>{432, 432, 432, 1728, 432},
            "five complete retained-corner categories");
    std::cout << "retained_corner_contract continuation=" << counts[0] << " budget=" << counts[1]
              << " blocked=" << counts[2] << " boundary=" << counts[3]
              << " exceptions=" << counts[4] << '\n';
}

} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--legacy-contracts-only"),
                "explicit steering fixture entry");
        if (argc == 1) {
            checkRetainedCorners();
            test::steering_landmark_contract::run();
        }
        checkOutgoingProgress();
        checkOriginFallback();
        checkBudgetedRejoin();
        std::cout << "Steering visibility contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
