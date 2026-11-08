// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/world/ground.h>
#include "session_parity_support.h"
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
using namespace rgn;
using rgn_parity::require;
using rgn_parity::units;
constexpr SourceRevision worldRevision{1, 1}, requestRevision{2, 1}, modelRevision{3, 1},
    executionRevision{5, 1}, profileRevision{110, 1}, catalogueRevision{111, 1};
constexpr MovementBody body{42};
constexpr SourceRevision facingFrame{112, 1}, followingPermissions{66, 1}, followingPolicy{67, 1};
constexpr Vec3 up{0, 1, 0};
constexpr double step = .125;

struct Scenario {
    std::string name, selected;
    double bodyTop{}, goal{}, generationDistance{}, maximumDuration{};
    std::uint64_t setupWork{}, attemptWork{};
    std::string expected;

    bool following() const noexcept {
        return name == "follow";
    }

    bool oriented() const noexcept {
        return name == "look-proof-loss";
    }
};

MovementState onFloor(double x, double z = 0) {
    return {{x, .5, z}, {}, MovementSupport{1}, 0};
}

std::uint64_t poseAt(const MovementRequest& request, double time) {
    const auto from = static_cast<double>(request.initial.hostState);
    const auto to = static_cast<double>(request.terminal.hostState);
    return static_cast<std::uint64_t>(std::llround(from + (to - from) * time / request.duration));
}

struct Host final : SteeringFollowingWorld, GroundStateSampler {
    explicit Host(double bodyTop, SourceRevision source = worldRevision)
        : bodyTop_(bodyTop), source_(source) {}

    SourceRevision revision() const noexcept override {
        return source_;
    }
    void publish(SourceRevision source) noexcept {
        source_ = source;
    }
    Vec3 gravity() const noexcept override {
        return {0, -10, 0};
    }
    SourceRevision steeringFrame() const noexcept override {
        return facingFrame;
    }
    PathSteeringObservationResult observeSteering(const MovementObservation& observed,
                                                  WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto target = observed.state.position + Vec3{3, 0, 0};
        const auto yaw = static_cast<double>(observed.state.hostState) / 1'000'000;
        return {MovementStatus::ready,
                PathSteeringObservation{
                    observed.body,
                    observed.source,
                    observed.version,
                    {{std::sin(yaw), 0, std::cos(yaw)}, {}, {facingFrame, observed.time}, up},
                    target,
                    {},
                    {},
                    PathSteeringTargetObservation{target}}};
    }
    MovementEndpointResult resolveSteering(const SteeringLocomotionInput& input,
                                           WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}, {}};
        require(input.guideEndpoint && input.velocity && input.angularVelocity,
                "joint translation and angular request");
        auto endpoint = *input.guideEndpoint;
        endpoint.velocity = *input.velocity;
        endpoint.hostState =
            input.observation.state.hostState
            + static_cast<std::uint64_t>(units(input.angularVelocity->y * input.duration / 2));
        return {MovementStatus::ready, {}, endpoint};
    }
    MovementBodyCheck validateSteering(const SteeringLocomotionInput&,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       WorkContext& context) override {
        return validate(candidate, trajectory, context);
    }
    MovementPoseSample samplePose(SourceRevision,
                                  const MovementRequest& request,
                                  double time,
                                  WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, 0};
        return poseRevoked ? MovementPoseSample{MovementStatus::stale, 0}
                           : MovementPoseSample{MovementStatus::ready, poseAt(request, time)};
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        const auto world = mesh.frame().toWorld(local);
        require(bool(world), "sample frame");
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        ++samples;
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        return sink.offer(onFloor(world->x, world->z)) ? SearchSourceStatus::ready
                                                       : SearchSourceStatus::invalid;
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        const auto result = [&](MovementStatus status, MovementRefusal refusal = {}) {
            return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, source_};
        };
        if (!context.work.consume(1))
            return result(MovementStatus::workLimit);
        const auto enclosure = trajectory.bounds(0, trajectory.duration());
        require(enclosure.status == MovementStatus::ready && enclosure.bounds, "enclosure");
        const auto& bounds = *enclosure.bounds;
        require(candidate.request().body.value == body.value
                    && candidate.modelRevision() == modelRevision && bounds.minimum().y >= .49
                    && bounds.maximum().y <= .51,
                "whole-body callback");
        ++validations;
        if (!context.work.consume(1))
            return result(MovementStatus::workLimit);
        const bool blocked = bounds.minimum().x - .125 <= 4 && bounds.maximum().x + .125 >= 4
                             && bounds.maximum().y + bodyTop_ >= 1.25;
        return blocked ? result(MovementStatus::refused, MovementRefusal::collision)
                       : result(MovementStatus::ready);
    }

    std::size_t samples{}, validations{};
    bool poseRevoked{};

private:
    double bodyTop_;
    SourceRevision source_;
};

NavigationConfigurationResult profile(const Scenario& scenario, std::pmr::memory_resource& memory) {
    WorkBudget work(scenario.setupWork);
    const MovementDescription motion{{12, 32, 8, scenario.maximumDuration},
                                     MovementMetric::spatial,
                                     {1, 0, 0},
                                     MovementContact::continuousSupport,
                                     EndpointSupport::required,
                                     {},
                                     {},
                                     scenario.oriented()};
    const double duration = 2;
    const std::array entries{MovementCatalogueInput{
        "surface", modelRevision, motion, {scenario.generationDistance, {&duration, 1}}}};
    const MovementCatalogueLimits limits{4, 32, 4, 4096};
    auto catalogue =
        MovementCatalogueBuilder().entries(entries).build(catalogueRevision, limits, work, memory);
    require(bool(catalogue.catalogue), "catalogue");
    const std::array<std::string_view, 1> selected{scenario.selected};
    NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                {1024, 2048, 1 << 22},
                                {1 << 18, 1e-6, 1e-6},
                                {64, 1 << 20, 1 << 20},
                                {1e-6, 1e-6, 1e-6, step, 1 << 18},
                                1 << 20};
    NavigationResolutionLimits resolution{settings.strategy.size(), limits};
    if (const auto strategy = rgn_parity::sessionStrategy(scenario.name); !strategy.empty()) {
        settings.strategy = strategy;
        settings.incremental = NavigationIncrementalResources{rgn_parity::sessionScratch, 128};
        resolution.maximumStrategyKeyLength = strategy.size();
    }
    const std::array weights{1., .5, 0.};
    if (scenario.following()) {
        settings.smoothing = SmoothingSettings{
            {}, 32, 64, 4, 4, 65536, 65536, {std::string(smoothingAlgorithms::greedyShortcut)}, 1};
        settings.steering = SteeringSettings{3, 8, 0, 1, 1, 0, {}, {}, {}};
        settings.following = NavigationFollowingSettings{
            {std::string(steeringAlgorithms::seek), 1, 64, 2, 4, 8, 3, 32, 65536, {}, 2},
            weights,
            65536};
        resolution.maximumStrategyKeyLength = 32;
        resolution.maximumFollowingCandidates = 3;
        resolution.maximumFollowingBytes = 65536;
    }
    if (scenario.oriented()) {
        static constexpr std::array orientedWeights{.5};
        settings.steering = SteeringSettings{
            3, 8, 0, 1, 2, 65536, {}, {}, {}, {}, SteeringFacingSettings{2, 3, 12}};
        settings.following = NavigationFollowingSettings{
            {std::string(steeringAlgorithms::seek), 1, 64, 2, 4, 8, 1, 32, 65536, {}},
            orientedWeights,
            65536,
            PathSteeringAxes{
                {}, {}, steeringAlgorithms::faceTarget, {}, up, {}, PathFacingTarget::independent}};
        resolution.maximumStrategyKeyLength = 32;
        resolution.maximumFollowingCandidates = 1;
        resolution.maximumFollowingBytes = 65536;
    }
    return NavigationConfigurationBuilder()
        .common(settings, profileRevision)
        .requestPolicy({})
        .movements(*catalogue.catalogue, selected, profileRevision)
        .movementRequestPolicy({})
        .resolve(profileRevision, resolution, work, memory);
}

void observeStop(MovementExecution& execution,
                 Host& host,
                 std::ostringstream& out,
                 std::pmr::memory_resource& memory,
                 bool oriented) {
    MovementObservation observed{body, worldRevision, 1, 0, onFloor(1), {}};
    const auto command = [&](MovementCommandKind kind) {
        auto proposal = execution.propose(observed, step);
        require(proposal.command && proposal.command->kind() == kind
                    && proposal.command->execution() == executionRevision,
                "command and grant");
        out << ' ' << proposal.command->sequence() << ' ' << proposal.command->before().version;
        return *proposal.command;
    };
    const auto acknowledge = [&](const MovementCommand& issued) {
        ++observed.version;
        return execution.acknowledge(
            {issued.execution(), issued.sequence(), ExecutionReceiptStatus::applied, {}, observed});
    };
    const auto begin = command(MovementCommandKind::begin);
    if (oriented) {
        const auto& endpoint = begin.candidate().request().terminal;
        require(endpoint.velocity.x > 0 && endpoint.hostState > 0, "proposal translates and turns");
        out << " LOOK " << endpoint.hostState;
        rgn_parity::traceVector(out, endpoint.velocity);
    }
    const auto stale = execution.acknowledge(
        {begin.execution(), begin.sequence() + 1, ExecutionReceiptStatus::applied, {}, observed});
    require(stale.event == ExecutionEvent::ignored && execution.pending()
                && execution.pending()->sequence() == begin.sequence(),
            "mismatched receipt preserves command");
    out << " IGNORED " << execution.pending()->sequence();
    observed.owner = executionRevision;
    require(acknowledge(begin).report.authority == ExecutionAuthority::owned,
            "confirmed ownership");
    const auto advance = command(MovementCommandKind::advance);
    rgn_parity::advance(observed, advance, host, 1 << 18, memory);
    if (oriented)
        observed.state.hostState = poseAt(advance.candidate().request(), advance.end());
    require(acknowledge(advance).report.authority == ExecutionAuthority::owned,
            "confirmed advance");
    require(observed.state.velocity.length() > 0, "interrupt during motion");
    if (oriented) {
        require(observed.state.hostState > 0, "receipt confirms a partial turn");
        out << " APPLIED " << observed.state.hostState;
        rgn_parity::traceVector(out, observed.state.velocity);
        host.poseRevoked = true;
        const auto refused = execution.propose(observed, step);
        require(!refused.command && refused.update.report.problem.movement == MovementStatus::stale
                    && refused.update.report.authority == ExecutionAuthority::owned
                    && refused.update.report.interruptionRequested,
                "lost pose proof retains authority until stopped");
        out << " STALE";
    } else {
        execution.requestInterruption();
    }
    const auto stop = command(MovementCommandKind::interrupt);
    const auto duration =
        std::hypot(std::hypot(observed.state.velocity.x, observed.state.velocity.y),
                   observed.state.velocity.z)
        / 6;
    observed.state.position = observed.state.position + observed.state.velocity * (duration / 2);
    observed.state.velocity = {};
    observed.time += duration;
    observed.owner.reset();
    const auto settled = acknowledge(stop).report;
    const auto confirmed = execution.stopped();
    require(settled.phase == ExecutionPhase::interrupted
                && settled.authority == ExecutionAuthority::notOwned && confirmed
                && confirmed->version == observed.version && confirmed->state == observed.state
                && confirmed->time == observed.time && !confirmed->owner,
            "observed release");
    out << " INTERRUPTED " << observed.version << ' ' << units(observed.state.position.x) << ' '
        << units(observed.state.position.y) << ' ' << units(observed.state.position.z) << ' '
        << units(observed.time);
    if (oriented) {
        require(observed.state.velocity == Vec3{} && observed.state.hostState > 0
                    && !execution.propose(observed, step).command,
                "stop is final and preserves observed pose");
        out << " REST_POSE " << observed.state.hostState;
    }
}

void admitFollowed(NavigationPlan& plan,
                   std::optional<MovementExecution>& execution,
                   std::ostringstream& out) {
    const auto original = plan.prepared()->revision();
    const SourceRevision revised{original.identity, original.revision + 1};
    const auto junction = plan.prepared()->phases().front().candidate.request().terminal;
    const auto originalCount = plan.prepared()->phases().size();
    const std::array models{plan.prepared()->phases().front().model};
    const std::array<std::size_t, 1> fences{1};
    const SmoothingRegistry smoothing;
    WorkBudget smoothingWork(65536);
    const auto published =
        plan.smooth(smoothing, {{68, 1}, models, fences, original, true}, revised, smoothingWork);
    require(published.committed && published.report.status == MovementStatus::ready
                && published.report.changed && plan.prepared()->phases().size() < originalCount
                && plan.prepared()->revision() == revised && plan.prepared()->phases().size() >= 2
                && plan.prepared()->phases().front().candidate.request().terminal == junction,
            "published smoothing revision and protected junction");
    out << " SMOOTH " << revised.identity << ' ' << revised.revision << ' '
        << plan.prepared()->phases().size() << ' ' << published.report.changed << ' '
        << published.report.statistics.completedPasses;

    auto registry = std::make_shared<const SteeringRegistry>();
    constexpr SourceRevision permissions{66, 1}, policy{67, 1};
    WorkBudget oldWork(65536);
    const auto stale = plan.follow(execution,
                                   executionRevision,
                                   {registry, {permissions, original, models, {}}, policy},
                                   oldWork);
    require(!stale.committed && !execution && stale.problem.issue == NavigationIssue::stale
                && plan.prepared()->revision() == revised,
            "reject permission for previous guide");
    WorkBudget noWork(0);
    const NavigationFollowingInput current{registry, {permissions, revised, models, {}}, policy};
    const auto exhausted = plan.follow(execution, executionRevision, current, noWork);
    require(!exhausted.committed && !execution
                && exhausted.problem.issue == NavigationIssue::workLimit
                && plan.prepared()->revision() == revised,
            "refused policy preparation preserves guide");
    WorkBudget admissionWork(65536);
    const auto admitted = plan.follow(execution, executionRevision, current, admissionWork);
    require(admitted.committed && admitted.status == NavigationAdmissionStatus::ready && execution
                && admitted.following && admitted.following->status == MovementStatus::ready
                && admitted.following->input == revised
                && admitted.following->permissions == permissions
                && admitted.following->policy == policy
                && admitted.following->configuration == profileRevision,
            "admit the revised guide under explicit permission");
    out << " STALE WORK_LIMIT FOLLOW " << admitted.following->input.identity << ' '
        << admitted.following->input.revision << ' ' << admitted.following->permissions.identity
        << ' ' << admitted.following->policy.identity << ' '
        << admitted.following->configuration.identity;
}

void admitOriented(NavigationPlan& plan,
                   std::optional<MovementExecution>& execution,
                   WorkBudget& work) {
    const auto* guide = plan.prepared();
    const std::array models{guide->phases().front().model};
    const auto admitted = plan.follow(execution,
                                      executionRevision,
                                      {std::make_shared<const SteeringRegistry>(),
                                       {followingPermissions, guide->revision(), models, {}},
                                       followingPolicy},
                                      work);
    require(admitted.committed && admitted.status == NavigationAdmissionStatus::ready && execution,
            "oriented admission");
}

std::string run(const Scenario& scenario) {
    std::ostringstream out;
    out << scenario.name;
    auto& memory = *std::pmr::new_delete_resource();
    auto resolved = profile(scenario, memory);
    if (!resolved.configuration) {
        require(resolved.movementIssue == MovementCatalogueStatus::unknownKey
                    && scenario.expected == "INVALID",
                "profile refusal");
        return out.str() + " INVALID 0 0";
    }
    Host host(scenario.bodyTop);
    WorkBudget work(scenario.attemptWork);
    const std::array<Triangle, 2> triangles{
        {{{0, 0, -3}, {0, 0, 3}, {8, 0, 3}}, {{0, 0, -3}, {8, 0, 3}, {8, 0, -3}}}};
    const auto bounds = Aabb::fromCorners({-1, -1, -4}, {9, 4, 4});
    require(bool(bounds), "mesh bounds");
    auto mesh = RecastGroundBuilder().build(
        {triangles, {{}, GroundUpAxis::positiveY}, *bounds, worldRevision},
        {.25, .125, 1, .125, .25, 45, 1.3F, 12, 0, 0, 6, 1e-5},
        {1 << 24, 1 << 22, 1 << 20},
        work,
        memory);
    if (!mesh.mesh) {
        require(mesh.status == GroundBuildStatus::workLimit && scenario.expected == "WORK_LIMIT",
                "mesh work refusal");
        return out.str() + " WORK_LIMIT 0 0";
    }
    if (!rgn_parity::sessionStrategy(scenario.name).empty()) {
        auto snapshot = std::make_shared<Host>(scenario.bodyTop);
        auto live = std::make_shared<Host>(scenario.bodyTop);
        const IncrementalSearchRegistry registry;
        auto opened =
            NavigationBuilder()
                .body(body, live)
                .planning(snapshot)
                .configuration(*resolved.configuration)
                .search(registry)
                .ground(std::shared_ptr<GroundMesh>(std::move(mesh.mesh)),
                        snapshot,
                        {1, 1},
                        {128, 1 << 22})
                .buildSession(
                    onFloor(1),
                    onFloor(scenario.goal),
                    {rgn_parity::sessionSource, rgn_parity::sessionGraph, requestRevision},
                    work,
                    memory);
        require(bool(opened.session), "open native Ground session");
        resolved.configuration.reset();
        const auto changed = opened.session->report().canonicalStateCount;
        require(changed && *changed <= 128, "Ground change range");
        rgn_parity::replaySession(
            std::move(opened.session),
            *live,
            std::make_shared<Host>(1, SourceRevision{1, 2}),
            std::make_shared<Host>(scenario.bodyTop, SourceRevision{1, 3}),
            {body, worldRevision, 1, 0, onFloor(1), {}},
            onFloor(scenario.goal),
            *changed,
            1 << 18,
            [&](SourceRevision source) { live->publish(source); },
            out,
            memory);
        return out.str();
    }
    const SearchRegistry registry;
    auto result = NavigationBuilder()
                      .body(body, host)
                      .configuration(*resolved.configuration)
                      .search(registry)
                      .ground(*mesh.mesh, host, {1, 1}, {1024, 1 << 22})
                      .open(agent(body).from(onFloor(1)).goal(onFloor(scenario.goal)),
                            requestRevision,
                            work,
                            memory);
    require(bool(result.plan), "open native plan");
    resolved.configuration.reset();
    auto& plan = *result.plan;
    if (scenario.expected == "CANCELLED")
        plan.cancel();
    auto report = plan.report();
    for (int slice = 0; report.phase == NavigationPhase::planning && slice < 1024; ++slice)
        report = plan.advance(8);
    require(work.used() <= scenario.attemptWork, "attempt work bound");
    const auto* prepared = plan.prepared();
    if (scenario.expected == "CANCELLED") {
        require(report.phase == NavigationPhase::cancelled && !prepared, "cancelled plan");
    } else if (scenario.expected == "NO_PATH") {
        require(report.phase == NavigationPhase::failed
                    && report.search.status == SearchStatus::noPath && !prepared
                    && host.validations > 0,
                "whole-body no-path");
    } else {
        require(report.phase == NavigationPhase::ready && prepared
                    && (scenario.following() || scenario.oriented()
                            ? prepared->phases().size() >= 3
                            : prepared->phases().size() == 1),
                "ready phase");
    }
    out << ' ' << scenario.expected << ' ' << host.samples << ' ' << host.validations;
    if (prepared) {
        const auto& candidate = prepared->phases().front().candidate;
        const auto terminal = prepared->phases().back().candidate.request().terminal;
        require(candidate.request().initial == onFloor(1) && terminal == onFloor(scenario.goal),
                "published phase endpoints");
        out << ' ' << prepared->phases().size() << ' ' << candidate.modelRevision().identity << ' '
            << candidate.modelRevision().revision << ' ' << units(terminal.position.x) << ' '
            << units(prepared->cost()) << ' ' << units(prepared->duration());
        std::optional<MovementExecution> execution;
        WorkBudget admissionWork(65536);
        if (scenario.following())
            admitFollowed(plan, execution, out);
        else if (scenario.oriented())
            admitOriented(plan, execution, admissionWork);
        else
            require(plan.execution(execution, executionRevision), "execution admission");
        observeStop(*execution, host, out, memory, scenario.oriented());
        if (!scenario.oriented())
            out << ' ' << host.validations;
    }
    return out.str();
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 2, "expected fixture path");
        std::ifstream fixture(argv[1]);
        require(bool(fixture), "open fixture");
        std::string line;
        unsigned count{};
        while (std::getline(fixture, line)) {
            if (line.empty() || line.front() == '#')
                continue;
            Scenario scenario;
            std::istringstream input(line);
            require(bool(input >> scenario.name >> scenario.selected >> scenario.bodyTop
                         >> scenario.goal >> scenario.generationDistance >> scenario.maximumDuration
                         >> scenario.setupWork >> scenario.attemptWork >> scenario.expected),
                    "scenario fields");
            std::cout << run(scenario) << '\n';
            ++count;
        }
        require(count > 0 && fixture.eof(), "read fixture");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
