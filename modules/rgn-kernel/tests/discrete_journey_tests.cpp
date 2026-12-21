// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/journey_delivery.h"
#include "support/tracking_resource.h"
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/motion/planar_drive.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

namespace {
using namespace rgn;
using rgn_tests::Delivery;
using Clock = std::chrono::steady_clock;
constexpr MovementBody body{41};
constexpr SourceRevision graph{22, 1}, world{53, 1}, walk{51, 1}, jump{51, 2};
constexpr double step = .125, speed = 2, acceleration = 4, quarter = std::numbers::pi / 2;
constexpr Vec3 east{1, 0, 0}, south{0, 0, 1}, up{0, 1, 0};
constexpr std::size_t bytes = 1 << 20, credits = 1000000;
constexpr RobotJourneyLimits limits{
    {{2, bytes, bytes, 0, 0}, 16 * bytes, 2, bytes, credits, credits, 64}, bytes, bytes, bytes};
void require(bool ok, const char* why) {
    if (!ok)
        throw std::runtime_error(why);
}

struct Course {
    unsigned id;
    bool ceiling() const {
        return id == 5;
    }
    bool missing() const {
        return id == 6;
    }
    int heading() const {
        return static_cast<int>((id - 1) % 4) * 2;
    }
    // The origin is at the feet. The box is 1 high and .25 wide.
    std::optional<MovementSupport> contact(Vec3 p) const {
        if (p.y != 0)
            return {};
        if (p.z <= .625)
            return MovementSupport{1};
        if (!missing() && p.z >= 2.375)
            return MovementSupport{2};
        return {};
    }
};

constexpr MovementState stance(double x, double z, double vx, double vz, unsigned support = 1) {
    return {{x, 0, z}, {vx, 0, vz}, MovementSupport{support}, 0};
}
constexpr std::array poses{stance(0, 0, 0, 0),
                           stance(.5, 0, 2, 0),
                           stance(1.5, 0, 2, 0),
                           stance(2, 0, 0, 0),
                           stance(2, .5, 0, 2),
                           stance(2, 2.5, 0, 2, 2),
                           stance(2, 3, 0, 0, 2)};

struct Route final : MovementSource {
    std::shared_ptr<const MovementModel> surface =
        MovementBuilder()
            .kinematics({3, 6, 3, 1}, MovementMetric::gravityPlane)
            .contacts(MovementContact::continuousSupport, EndpointSupport::required)
            .objective({1, 0, 0})
            .controlAcceleration(10)
            .velocityTransfer({})
            .build(walk)
            .model;
    std::shared_ptr<const MovementModel> transfer =
        MovementBuilder()
            .kinematics({3, 6, 3, 1}, MovementMetric::gravityPlane)
            .contacts(MovementContact::takeoffAndLanding, EndpointSupport::required)
            .objective({1, 0, 0})
            // The cubic derivative enclosure includes rounding from thirds.
            // The actuator applies only gravity between launch and contact.
            .controlAcceleration(1e-12)
            .velocityTransfer(GravityTransfer{{4, 4}, {-4, -4}, {4, 4}, {4, 4}})
            .build(jump)
            .model;
    SourceRevision revision() const noexcept override {
        return graph;
    }
    MovementNodeResult state(SearchState id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= poses.size())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, poses[id.value]};
    }
    MovementLookup describe(SearchAction id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        auto i = id.value;
        if (i >= poses.size() - 1)
            return {SearchSourceStatus::invalid, {}};
        const bool gap = poses[i].support != poses[i + 1].support;
        return {SearchSourceStatus::ready,
                MovementTransition{{i},
                                   {i + 1},
                                   id,
                                   gap ? transfer : surface,
                                   {poses[i], poses[i + 1], body, gap ? 1. : .5}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& out, WorkContext& c) override {
        if (id.value == poses.size() - 1)
            return SearchSourceStatus::ready;
        auto edge = describe({id.value}, c);
        if (edge.transition)
            static_cast<void>(out.offer(*edge.transition));
        return edge.status;
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& out, WorkContext& c) override {
        return id.value ? expand({id.value - 1}, out, c) : SearchSourceStatus::ready;
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value < poses.size()};
    }
};

struct Terrain final : MovementWorld {
    Course course;
    unsigned checks{}, refusals{};
    explicit Terrain(Course value) : course(value) {}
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
        require(c.work.consume(1), "terrain credits");
        auto refuse = [&](MovementRefusal why) {
            ++refusals;
            return MovementBodyCheck{
                MovementStatus::refused, why, MovementCoverage::wholeMovement, world};
        };
        auto& r = candidate.request();
        if (course.contact(r.initial.position) != r.initial.support
            || course.contact(r.terminal.position) != r.terminal.support)
            return refuse(MovementRefusal::support);
        auto swept = path.bounds(0, path.duration());
        require(swept.status == MovementStatus::ready && swept.bounds, "whole interval");
        auto lo = swept.bounds->minimum(), hi = swept.bounds->maximum();
        if (lo.y < -1e-7 || (course.ceiling() && hi.y + 1 > 1.75))
            return refuse(MovementRefusal::collision);
        // Complete horizontal slab for a supported interval, including box radius.
        // On the gap the equal-height ballistic has y=4t(1-t)>0 in the interior.
        if (candidate.modelRevision() == walk) {
            if (r.initial.support != r.terminal.support || hi.y > 1e-7
                || (r.initial.support->value == 1 ? hi.z > .625 + 1e-7 : lo.z < 2.375 - 1e-7))
                return refuse(MovementRefusal::support);
        } else if (candidate.modelRevision() != jump || r.duration != 1
                   || candidate.program().initialVelocityChange != up * 4
                   || candidate.program().terminalVelocityChange != up * 4)
            return refuse(MovementRefusal::capability);
        return {
            MovementStatus::ready, MovementRefusal::none, MovementCoverage::wholeMovement, world};
    }
};
struct Input {
    int forward{}, right{}, turn{};
    bool launch{}, land{};
    friend bool operator==(const Input&, const Input&) = default;
};
struct Effect {
    MovementCommandKind kind;
    std::uint64_t sequence;
    Input input;
    int heading;
    MovementState state;
    double time;
    bool released;
    friend bool operator==(const Effect&, const Effect&) = default;
};
// Eight horizontal headings, zero points along +X. Keep the view and key
// integration independent of PlanarDrive's prediction and reference samples.
Vec3 direction(int octant) {
    constexpr std::array<Vec3, 8> axes{
        east, {1, 0, 1}, south, {-1, 0, 1}, {-1, 0, 0}, {-1, 0, -1}, {0, 0, -1}, {1, 0, -1}};
    return *axes[octant % 8].unit();
}
struct Pilot final : RobotHost, MovementCommandTarget {
    std::shared_ptr<Terrain> live, planning;
    MovementObservation observed{body, world, 1, 0, poses.front(), {}};
    std::vector<Effect> effects;
    int heading;
    double turnRate{};
    constexpr static PlanarDriveSettings controls{
        {up, 1e-8, 1e-12, true},
        PlanarActuation::discrete,
        {speed, acceleration, 4 * quarter, 8 * quarter / step, 0},
        {1, 4, 0, 0, .01, .05, .25}};
    explicit Pilot(Course course)
        : live(std::make_shared<Terrain>(course)), planning(std::make_shared<Terrain>(course)),
          heading(course.heading()) {}
    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        throw std::runtime_error("unexpected condition");
    }
    RobotNavigationInput
    resolveNavigation(const MissionActionOrder& order, MovementBody b, WorkContext& c) override {
        require(order.input == MissionValue{std::int64_t(2)} && b.value == body.value
                    && c.work.consume(1),
                "discrete intent");
        return {DecisionStatus::ready,
                RobotNavigationRequest{live,
                                       planning,
                                       observed,
                                       {observed.state, {}},
                                       {poses.back(), {}},
                                       {graph, {40, 1}, {41, 1}},
                                       800,
                                       {}}};
    }
    MovementObservation observe(MovementBody b, WorkContext&) override {
        require(b.value == body.value, "body");
        return observed;
    }
    Input advance(const MovementCommand& command, WorkContext& work) {
        auto& state = observed.state;
        require(command.end() - command.begin() == step && observed.owner == command.execution(),
                "advance cadence and owner");
        auto result = command.model()->sample(command.candidate(), command.end(), work);
        require(result.status == MovementStatus::ready, "reference");
        auto& r = command.candidate().request();
        bool airborne = command.candidate().modelRevision() == jump;
        auto facing = r.terminal.position.x < 2 ? east : south;
        const auto drive = selectPlanarDrive(
            controls,
            {observed,
             direction(heading),
             turnRate,
             step,
             {result.sample.position,
              result.sample.velocity,
              facing,
              r.terminal.velocity,
              .032,
              airborne ? speed : 0,
              airborne ? std::optional<double>{1e-8} : std::nullopt},
             airborne ? PlanarControlGate::protectedPhase : PlanarControlGate::active,
             {}});
        require(drive.command.has_value(), "reachable keys");
        auto& target = *drive.command;
        Input keys{int(target.axes.longitudinal),
                   int(target.axes.lateral),
                   int(std::llround(target.turnRate * step * 2 / quarter))};
        require(std::abs(keys.forward) <= 1 && std::abs(keys.right) <= 1 && std::abs(keys.turn) <= 1
                    && keys.forward == target.axes.longitudinal && keys.right == target.axes.lateral
                    && std::abs(target.turnRate - turnRate)
                           <= controls.response.turnAcceleration * step
                    && std::abs(keys.turn * quarter / 2 - target.turnRate * step) < 1e-8,
                "saturation and quantization");
        const auto vector = direction(heading) * keys.forward + direction(heading + 2) * keys.right;
        Vec3 desired{};
        if (auto unit = vector.unit())
            desired = *unit * speed;
        heading = (heading + keys.turn + 8) % 8;
        turnRate = target.turnRate;
        auto v = state.velocity;
        v.y = 0;
        auto delta = desired - v;
        if (delta.length() > acceleration * step)
            delta = *delta.unit() * (acceleration * step);
        auto next = v + delta;
        // Exact constant acceleration over the host tick, including gravity.
        if (airborne)
            next.y = state.velocity.y - 8 * step;
        state.position = state.position + (state.velocity + next) * (step / 2);
        state.velocity = next;
        state.support = live->course.contact(state.position);
        if (airborne && command.phaseFinal()) {
            require(state.support == MovementSupport{2} && next.y == -4, "observed landing");
            keys.land = true;
            state.velocity.y = 0;
        } else
            require(airborne ? !state.support : bool(state.support), "phase support");
        require((state.position - result.sample.position).length() < 1e-7
                    && (next - result.sample.velocity).length() < 1e-7,
                "independent motion tracks reference");
        observed.time += step;
        if (command.final())
            observed.owner.reset();
        return keys;
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& work) override {
        require(work.work.consume(1) && command.sequence() == effects.size() + 1
                    && command.before().version == observed.version
                    && command.before().state == observed.state
                    && command.before().owner == observed.owner,
                "fresh effect");
        Input input;
        if (command.kind() == MovementCommandKind::advance)
            input = advance(command, work);
        else {
            require((command.kind() == MovementCommandKind::begin && !observed.owner)
                        || (command.kind() == MovementCommandKind::transition
                            && observed.owner == command.execution()),
                    "handoff");
            observed.owner = command.execution();
            if (command.candidate().modelRevision() == jump) {
                require(observed.state.support == MovementSupport{1} && heading == 2
                            && observed.state.velocity == south * speed,
                        "aligned launch");
                observed.state.velocity.y = 4;
                input.launch = true;
            }
        }
        ++observed.version;
        effects.push_back({command.kind(),
                           command.sequence(),
                           input,
                           heading,
                           observed.state,
                           observed.time,
                           !observed.owner});
        return {
            command.execution(), command.sequence(), ExecutionReceiptStatus::applied, {}, observed};
    }
    ExecutionReceipt reconcile(SourceRevision, std::uint64_t, WorkContext&) override {
        throw std::runtime_error("unexpected reconciliation");
    }
};
struct Result {
    std::vector<Effect> effects;
    std::uint64_t work;
    unsigned checks;
    NavigationIssue issue;
};
Result drive(Course route,
             const NavigationContext& navigation,
             const NavigationProfile& profile,
             Delivery delivery,
             std::span<std::byte> storage,
             std::size_t& length,
             bool measure) {
    rgn_tests::TrackingResource memory;
    WorkBudget budget(credits), physical(credits);
    WorkContext logic{budget, memory}, actuation{physical, memory};
    auto pilot = std::make_shared<Pilot>(route);
    constexpr std::string_view config =
        "LPA* dt .125 speed 2 accel 4 turn 45deg/tick jump 4 g -8 foot .125 height 1";
    auto geometry = "x0..2 z0..3 floor z<=.75 or z>=2.25 ceiling1.75@5 noLanding@6 variant "
                    + std::to_string(route.id);
    const RobotTraceScenario scene{{7, 1},
                                   {61, 1},
                                   world,
                                   body,
                                   1,
                                   1,
                                   std::as_bytes(std::span(config)),
                                   std::as_bytes(std::span(geometry))};
    auto start = Clock::now(), first = start, motion = start;
    auto opened = RobotBuilder(51, body)
                      .usingProfile(profile)
                      .in(navigation)
                      .host(pilot)
                      .navigateTo(std::int64_t(2), limits, logic);
    require(opened.journey.has_value(), "open discrete");
    auto& journey = *opened.journey;
    auto receipts = rgn_tests::deliverJourney(journey,
                                              pilot,
                                              delivery,
                                              logic,
                                              actuation,
                                              scene,
                                              step,
                                              storage,
                                              length,
                                              start,
                                              first,
                                              motion);
    auto end = Clock::now();
    auto status = journey.navigation();
    require(journey.finished() && !journey.pendingMovement() && status && status->planning,
            "settled discrete");
    auto& plan = *status->planning;
    auto checks = pilot->live->checks + pilot->planning->checks;
    if (route.ceiling() || route.missing()) {
        require(!journey.arrival() && plan.phase == NavigationSessionPhase::noPath && !receipts
                    && pilot->planning->refusals && !pilot->observed.owner
                    && pilot->observed.version == 1,
                "blocked before dispatch");
    } else {
        require(receipts == 34 && journey.arrival() && journey.arrival()->state == poses.back()
                    && !journey.arrival()->owner && journey.arrival()->time == 3.5,
                "observed stopped arrival");
        if (delivery != Delivery::offline) {
            unsigned launches{}, landings{}, turns{};
            for (auto& e : pilot->effects) {
                launches += e.input.launch;
                landings += e.input.land;
                turns += e.input.turn != 0;
            }
            require(launches == 1 && landings == 1 && turns >= 2 && pilot->heading == 2
                        && pilot->effects.back().input == Input{} && pilot->effects.back().released,
                    "single jump and released stop");
        }
    }
    if (measure && delivery != Delivery::offline)
        rgn_tests::reportJourney(route.id,
                                 delivery,
                                 start,
                                 first,
                                 motion,
                                 end,
                                 memory,
                                 plan,
                                 checks,
                                 pilot->effects.size(),
                                 length);
    return {std::move(pilot->effects), plan.planningWork, checks, journey.problem().issue};
}

void emit(unsigned id, const Effect& e) {
    auto scale = [](double x) { return std::llround(x * 1e6); };
    auto p = e.state.position, v = e.state.velocity;
    auto keys = e.input;
    std::printf(
        "rgn-discrete %u %llu %d %d %d %d %d %d %d %lld %lld %lld %lld %lld %lld %lld %llu %d\n",
        id,
        static_cast<unsigned long long>(e.sequence),
        int(e.kind),
        keys.forward,
        keys.right,
        keys.turn,
        keys.launch,
        keys.land,
        e.heading,
        scale(e.time),
        scale(p.x),
        scale(p.y),
        scale(p.z),
        scale(v.x),
        scale(v.y),
        scale(v.z),
        static_cast<unsigned long long>(e.state.support.value_or(MovementSupport{}).value),
        e.released);
}

void run(Course route, unsigned rounds, std::string_view benchmark) {
    WorkBudget work(credits);
    rgn_tests::TrackingResource memory;
    NavigationSettings settings{std::string(searchAlgorithms::lpaStar),
                                {512, 4096, bytes},
                                {4096, 1e-7, 1e-7},
                                {16, 1 << 18, 1 << 18},
                                {1e-7, 1e-7, 1e-7, step, 4096},
                                1 << 16,
                                NavigationIncrementalResources{1 << 18, 32}};
    auto config = NavigationConfigurationBuilder()
                      .common(settings, {60, 1})
                      .requestPolicy({})
                      .resolve({61, 1}, 256);
    require(config.configuration.has_value(), "resolved settings");
    auto source = std::make_shared<Route>();
    require(source->surface && source->transfer, "built models");
    auto capture = NavigationBuilder()
                       .configuration(*config.configuration)
                       .source(source, {0}, {poses.size() - 1})
                       .search(std::make_shared<IncrementalSearchRegistry>())
                       .capture({16, 16, 16, bytes}, work, memory);
    require(capture.context.has_value(), "route capture");
    NavigationProfile profile{*config.configuration, *config.configuration};
    std::vector<std::byte> storage(1 << 17);
    for (unsigned i = 0; i < rounds; ++i) {
        std::size_t length{};
        auto trial = [&](Delivery d) {
            return drive(route, *capture.context, profile, d, storage, length, rounds > 1);
        };
        if (!benchmark.empty()) {
            trial(benchmark == "target" ? Delivery::target : Delivery::recorded);
            continue;
        }
        auto direct = trial(Delivery::target), recorded = trial(Delivery::recorded),
             replay = trial(Delivery::offline);
        require(direct.effects == recorded.effects, "same keys and observations");
        for (auto* r : {&direct, &replay})
            require(r->work == recorded.work && r->checks == recorded.checks
                        && r->issue == recorded.issue,
                    "same work and validation");
        if (rounds == 1)
            for (auto& effect : recorded.effects)
                emit(route.id, effect);
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc < 2 || std::string_view(argv[1]) != "robot-discrete")
            return 2;
        const unsigned rounds = argc >= 3 ? std::stoul(argv[2]) : 1;
        const std::string_view benchmark = argc == 4 ? argv[3] : "";
        if (!rounds || argc > 4
            || (argc == 4 && (rounds < 2 || (benchmark != "target" && benchmark != "recorded"))))
            return 2;
        for (unsigned id = 1; id <= 6; ++id)
            run({id}, rounds, benchmark);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
