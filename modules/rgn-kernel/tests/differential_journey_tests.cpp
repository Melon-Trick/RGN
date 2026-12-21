// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/source_journey.h"
#include <rgn/navigation/navigation.h>
#include <rgn/movement/sampled_movement.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

namespace {
using namespace rgn;
using rgn_tests::Delivery;
using rgn_tests::journey::require;
constexpr MovementBody body{41};
constexpr SourceRevision graph{22, 1}, world{53, 1};
constexpr int ticks = 32;
constexpr double track = .5, arcRadius = 2, angle = std::numbers::pi / 3,
                 distance = 4 * arcRadius * std::numbers::sqrt3 / 2;
constexpr Vec3 pad{1e-10, 1e-10, 1e-10};
constexpr std::array<int, 3> routes{0, 1, -1};
struct Course {
    unsigned id;
    double crossing(double t) const {
        if (id == 1)
            return 4 + .3 * t;
        if (id == 4)
            return 6 * (t - 15.5);
        return (id == 3 ? -1 : 1) * (.45 + .3 * (t - 16));
    }
    double radius() const {
        return id == 5 ? 2.1 : 2.;
    }
    double speed() const {
        return id == 6 ? .52 : .6;
    }
};
Vec3 along(double yaw) {
    return {std::cos(yaw), 0, std::sin(yaw)};
}
MovementState pose(Vec3 p, double v, double yaw) {
    return {p,
            along(yaw) * v,
            MovementSupport{1},
            static_cast<std::uint64_t>(2000000 + std::llround(yaw * 1e6))};
}
double curve(int side, int segment) {
    constexpr std::array signs{1, -1, -1, 1};
    return signs[segment] * side / arcRadius;
}
// Constant wheel acceleration in each half-segment. Reference knots use
// closed-form arc geometry. The target integrates wheel distances separately.
MovementState knot(int side, int tick) {
    if (tick == 0 || tick == ticks)
        return pose({tick ? distance : 0, 0, 0}, 0, 0);
    const auto fraction = [](double u) { return u <= .5 ? 2 * u * u : 1 - 2 * (1 - u) * (1 - u); };
    if (!side) {
        double u = double(tick) / ticks;
        return pose({distance * fraction(u), 0, 0}, 4 * distance * std::min(u, 1 - u) / ticks, 0);
    }
    double yaw = 0;
    Vec3 p{};
    for (int segment = 0; segment <= tick / 8; ++segment) {
        double u = std::min(1., (tick - segment * 8) / 8.);
        auto k = curve(side, segment);
        auto end = yaw + k * arcRadius * angle * fraction(u);
        p = p + Vec3{std::sin(end) - std::sin(yaw), 0, std::cos(yaw) - std::cos(end)} / k;
        yaw = end;
    }
    auto u = (tick % 8) / 8.;
    return pose(p, 4 * arcRadius * angle * std::min(u, 1 - u) / 8, yaw);
}
Aabb sweep(Vec3 a, Vec3 b) {
    // Within each control tick both axes are monotone (|yaw| <= pi/3,
    // with changes of turn sign only at knots). Enlarge for roundoff.
    return *Aabb::fromCorners({std::min(a.x, b.x) - pad.x, -pad.y, std::min(a.z, b.z) - pad.z},
                              {std::max(a.x, b.x) + pad.x, pad.y, std::max(a.z, b.z) + pad.z});
}
bool clear(const Aabb& box, Course course, int i) {
    const auto a = course.crossing(i), b = course.crossing(i + 1);
    auto lo = box.minimum(), hi = box.maximum();
    auto dx = std::max({0., lo.x - distance / 2, distance / 2 - hi.x});
    auto dz = std::max({0., lo.z - std::max(a, b), std::min(a, b) - hi.z});
    // Two disks of radius .35. Separation of the swept boxes is a
    // conservative lower bound throughout the interval, including contact.
    return std::hypot(dx, dz) > .7;
}
struct Wheels {
    double left{}, right{};
    friend bool operator==(const Wheels&, const Wheels&) = default;
};
Wheels commandAt(int side, int tick, double speed) {
    auto gain = curve(side, tick / 8) * track / 2;
    return {speed * (1 + gain), speed * (1 - gain)};
}
MovementRefusal capability(Course course, Wheels from, Wheels to) {
    if (std::max(std::abs(to.left), std::abs(to.right)) > course.speed())
        return MovementRefusal::velocity;
    if (std::max(std::abs(to.left - from.left), std::abs(to.right - from.right)) > .15)
        return MovementRefusal::acceleration;
    auto arc = (to.left + from.left + to.right + from.right) / 4;
    auto yaw = ((to.left + from.left) - (to.right + from.right)) / (2 * track);
    if (arc + 1e-12 < course.radius() * std::abs(yaw))
        return MovementRefusal::capability;
    return MovementRefusal::none;
}
struct Terrain final : MovementWorld {
    Course course;
    unsigned checks{}, collisions{}, tight{}, fast{};
    explicit Terrain(Course c) : course(c) {}
    SourceRevision revision() const noexcept override {
        return world;
    }
    Vec3 gravity() const noexcept override {
        return {0, -8, 0};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& c) override {
        ++checks;
        auto model = candidate.modelRevision();
        require(model.identity == 90 && model.revision >= 1 && model.revision <= 3
                    && candidate.request().body.value == body.value && path.duration() == ticks,
                "trace identity");
        int side = routes[model.revision - 1];
        Wheels wheels;
        for (int i = 0; i < ticks; ++i) {
            require(c.work.consume(1), "check budget");
            auto box = path.bounds(i, i + 1);
            auto end = path.sample(i + 1);
            require(box.bounds && end.status == MovementStatus::ready, "tick sweep and velocity");
            auto next = commandAt(side, i, end.sample.velocity.length());
            auto why = capability(course, wheels, next);
            if (why == MovementRefusal::none && !clear(*box.bounds, course, i))
                why = MovementRefusal::collision;
            if (why != MovementRefusal::none) {
                collisions += why == MovementRefusal::collision;
                tight += why == MovementRefusal::capability;
                fast += why == MovementRefusal::velocity;
                return {MovementStatus::refused, why, MovementCoverage::wholeMovement, world};
            }
            wheels = next;
        }
        require(wheels == Wheels{}, "braking to rest");
        return {
            MovementStatus::ready, MovementRefusal::none, MovementCoverage::wholeMovement, world};
    }
};
struct Route final : MovementSource {
    std::array<std::shared_ptr<const MovementModel>, routes.size()> models;
    Route(WorkBudget& work, std::pmr::memory_resource& memory) {
        for (std::size_t j = 0; j < routes.size(); ++j) {
            int side = routes[j];
            std::vector<SampledMovementStep> samples;
            auto last = knot(side, 0);
            for (int i = 1; i <= ticks; ++i) {
                auto next = knot(side, i);
                samples.push_back({next, sweep(last.position, next.position)});
                last = next;
            }
            models[j] = makeSampledMovement({world,
                                             {90, j + 1},
                                             body,
                                             knot(side, 0),
                                             samples,
                                             MovementContact::continuousSupport,
                                             side ? 4 * angle * arcRadius : distance,
                                             0},
                                            1 << 16,
                                            work,
                                            memory)
                            .model;
            require(bool(models[j]), "sampled trajectory");
        }
    }
    SourceRevision revision() const noexcept override {
        return graph;
    }
    MovementNodeResult state(SearchState id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value > 1)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, knot(0, id.value ? ticks : 0)};
    }
    MovementLookup describe(SearchAction id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= routes.size())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                MovementTransition{
                    {0}, {1}, id, models[id.value], {knot(0, 0), knot(0, ticks), body, ticks}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& out, WorkContext& c) override {
        if (id.value)
            return SearchSourceStatus::ready;
        for (std::size_t i = 0; i < routes.size(); ++i) {
            auto edge = describe({i}, c);
            if (!edge.transition)
                return edge.status;
            if (!out.offer(*edge.transition))
                break;
        }
        return SearchSourceStatus::ready;
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& out, WorkContext& c) override {
        return id.value == 1 ? expand({0}, out, c) : SearchSourceStatus::ready;
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value <= 1};
    }
};

struct Effect {
    unsigned sequence;
    int side;
    Wheels wheels;
    double yaw;
    MovementState state;
    bool released;
    friend bool operator==(const Effect&, const Effect&) = default;
};
struct Pilot final : RobotHost, MovementCommandTarget {
    std::shared_ptr<Terrain> live, planning;
    MovementObservation observed{body, world, 1, 0, knot(0, 0), {}};
    std::vector<Effect> effects;
    Wheels wheels{};
    double yaw{};
    explicit Pilot(Course course)
        : live(std::make_shared<Terrain>(course)), planning(std::make_shared<Terrain>(course)) {}
    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        throw std::runtime_error("unexpected condition");
    }
    RobotNavigationInput
    resolveNavigation(const MissionActionOrder& order, MovementBody b, WorkContext& c) override {
        require(order.input == MissionValue{std::int64_t(2)} && b.value == body.value
                    && c.work.consume(1),
                "drive intent");
        return {DecisionStatus::ready,
                RobotNavigationRequest{live,
                                       planning,
                                       observed,
                                       {observed.state, {}},
                                       {knot(0, ticks), {}},
                                       {graph, {40, 1}, {41, 1}},
                                       800,
                                       {}}};
    }
    MovementObservation observe(MovementBody b, WorkContext&) override {
        require(b.value == body.value, "body");
        return observed;
    }
    void advance(int side, const MovementCommand& command, WorkContext& work) {
        const int i = static_cast<int>(observed.time);
        require(command.begin() == i && command.end() == i + 1 && i < ticks
                    && observed.owner == command.execution(),
                "timing");
        const auto end = command.model()->sample(command.candidate(), i + 1, work);
        require(end.status == MovementStatus::ready, "tick sample");
        auto next = commandAt(side, i, end.sample.velocity.length());
        require(capability(live->course, wheels, next) == MovementRefusal::none, "wheel envelope");
        // Integrate encoder travel. The ratio is constant within one tick,
        // so the midpoint heading and chord give the exact arc displacement.
        double l = (wheels.left + next.left) / 2, r = (wheels.right + next.right) / 2;
        double ds = (l + r) / 2, turn = (l - r) / track;
        double chord = turn == 0 ? ds : 2 * ds * std::sin(turn / 2) / turn;
        auto p = observed.state.position + along(yaw + turn / 2) * chord;
        require(clear(sweep(observed.state.position, p), live->course, i), "live crossing");
        yaw += turn;
        wheels = next;
        observed.state = pose(p, (wheels.left + wheels.right) / 2, yaw);
        require((p - end.sample.position).length() < 1e-8
                    && (observed.state.velocity - end.sample.velocity).length() < 1e-8
                    && observed.state.hostState == end.sample.hostState,
                "encoder feedback");
        ++observed.time;
        if (command.final())
            observed.owner.reset();
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& work) override {
        require(work.work.consume(1) && command.sequence() == effects.size() + 1
                    && command.before().state == observed.state
                    && command.before().version == observed.version
                    && command.before().owner == observed.owner,
                "fresh dispatch");
        auto side = routes.at(command.candidate().modelRevision().revision - 1);
        if (command.kind() == MovementCommandKind::begin) {
            require(effects.empty() && !observed.owner, "single start");
            observed.owner = command.execution();
        } else {
            require(command.kind() == MovementCommandKind::advance && effects.front().side == side,
                    "one route");
            advance(side, command, work);
        }
        ++observed.version;
        effects.push_back(
            {unsigned(command.sequence()), side, wheels, yaw, observed.state, !observed.owner});
        return {
            command.execution(), command.sequence(), ExecutionReceiptStatus::applied, {}, observed};
    }
    ExecutionReceipt reconcile(SourceRevision, std::uint64_t, WorkContext&) override {
        throw std::runtime_error("unexpected replay");
    }
    rgn_tests::journey::Checks checks() const {
        return {live->checks, planning->checks};
    }
    void verify(RobotJourney& journey,
                const NavigationSessionReport& plan,
                Delivery delivery,
                std::size_t receipts) const {
        auto id = live->course.id;
        if (id >= 4) {
            require(!journey.arrival() && plan.phase == NavigationSessionPhase::noPath && !receipts
                        && planning->collisions && !observed.owner && observed.version == 1,
                    "refuse before dispatch");
            require((id != 5 || planning->tight) && (id != 6 || planning->fast), "refusal cause");
            return;
        }
        auto arrived = journey.arrival();
        require(receipts == ticks + 1 && arrived && !arrived->owner && arrived->time == ticks
                    && (arrived->state.position - knot(0, ticks).position).length() < 1e-8
                    && arrived->state.velocity == Vec3{}
                    && arrived->state.hostState == pose({}, 0, 0).hostState,
                "observed stop");
        if (delivery != Delivery::offline) {
            require(wheels == Wheels{} && effects.back().released && std::abs(yaw) < 1e-8
                        && effects.front().side
                               == (id == 1   ? 0
                                   : id == 2 ? -1
                                             : 1),
                    "wheel stop and branch");
        }
    }
};
void emit(unsigned id, const Effect& e) {
    auto scale = [](double x) { return std::llround(x * 1e6); };
    auto p = e.state.position, v = e.state.velocity;
    std::printf("rgn-differential %u %u %d %lld %lld %lld %lld %lld %lld %lld %d\n",
                id,
                e.sequence,
                e.side,
                scale(e.wheels.left),
                scale(e.wheels.right),
                scale(e.yaw),
                scale(p.x),
                scale(p.z),
                scale(v.x),
                scale(v.z),
                e.released);
}
void run(unsigned id, unsigned rounds, std::string_view benchmark) {
    constexpr std::string_view config =
        "LPA* 32 ticks track .5 radius 2 speed .6 accel .15 radius2.1@5 speed.52@6";
    auto geometry =
        "radii .35 x 2sqrt3 arcs 60deg z 4+.3t@1 +-(.45+.3(t-16)) reverse@3 6(t-15.5)@4 case "
        + std::to_string(id);
    const RobotTraceScenario scene{{8, 1},
                                   {61, 1},
                                   world,
                                   body,
                                   1,
                                   .25,
                                   std::as_bytes(std::span(config)),
                                   std::as_bytes(std::span(geometry))};
    rgn_tests::journey::run<Pilot>(
        Course{id},
        scene,
        1,
        {1},
        [](auto& work, auto& memory) { return std::make_shared<Route>(work, memory); },
        emit,
        rounds,
        benchmark);
}
}
int main(int argc, char** argv) {
    return rgn_tests::journey::exercise(argc, argv, "robot-differential", 6, run);
}
