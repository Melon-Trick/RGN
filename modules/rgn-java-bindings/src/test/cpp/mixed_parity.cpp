// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "parity_support.h"
#include <rgn/navigation/navigation.h>
#include <rgn/planning/ground_movement.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/world/ground.h>
#include <rgn/world/volume.h>
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {
using namespace rgn;
using namespace rgn_parity;
constexpr SourceRevision worldRevision{1, 1}, requestRevision{2, 1}, grant{10, 1};
constexpr MovementBody body{42};
constexpr double tolerance = 1e-6, step = .125;
constexpr std::size_t samplingBytes = 1 << 18;

MovementState observeContact(MovementState state) {
    state.support.reset();
    if (std::abs(state.position.y - .5) < tolerance)
        state.support = MovementSupport{state.position.x < 8 ? 1U : 2U};
    return state;
}

MovementState ground(double x, double z = 0) {
    return observeContact({{x, .5, z}, {}, {}, 0});
}

struct Frame {
    Vec3 origin, minimum, maximum;
    MovementState departure, arrival;
    RigidRotation rotation;
    double positionError, velocityError;
};

Frame frame(std::string_view scenario) {
    if (scenario == "TRANSLATED")
        return {{3, 2, -2},
                {},
                {10, 4, 4},
                {{1, 1, 2}, {}, {}, 0},
                {{9, 1, 2}, {}, {}, 0},
                {},
                tolerance,
                tolerance};
    if (scenario == "CARDINAL")
        return {{3, 2, -2},
                {-4, 0, 0},
                {6, 4, 10},
                {{-2, 1, 1}, {0, 1, 1}, {}, 0},
                {{-2, 1, 9}, {0, -1, 1}, {}, 0},
                RigidRotation::fromQuaternion(1, {0, 1, 0}).value(),
                0,
                0};
    require(scenario == "NONCARDINAL", "unknown mixed fixture");
    return {{4, 2, 0},
            {-4, 0, -4},
            {10, 4, 10},
            {{0, 1, 0}, {1, 1, 0}, {}, 0},
            {{24.0 / 5, 1, 32.0 / 5}, {1, -1, 0}, {}, 0},
            RigidRotation::fromQuaternion(2, {0, 1, 0}).value(),
            1e-10,
            1e-12};
}

struct Host final : MovementWorld, GroundStateSampler, VolumeGeometry {
    SourceRevision revision() const noexcept override {
        return worldRevision;
    }
    Vec3 gravity() const noexcept override {
        return {0, -10, 0};
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t,
                              Vec3 local,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        const auto world = mesh.frame().toWorld(local);
        require(bool(world), "ground sample frame");
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        ++samples;
        return sink.offer(ground(world->x, world->z)) ? SearchSourceStatus::ready
                                                      : SearchSourceStatus::invalid;
    }
    VolumeCheck classify(const Aabb&, WorkContext& context) override {
        if (!context.work.consume(1))
            return {VolumeStatus::workLimit, VolumeRegion::unknown};
        ++classifications;
        return {VolumeStatus::ready, VolumeRegion::free};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}, MovementCoverage::wholeMovement, worldRevision};
        const auto enclosure = trajectory.bounds(0, trajectory.duration());
        const auto& request = candidate.request();
        require(request.body.value == body.value && enclosure.status == MovementStatus::ready
                    && enclosure.bounds,
                "shared body and swept bounds");
        if (!request.initial.support && !request.terminal.support)
            require(enclosure.bounds->minimum().x >= 3 && enclosure.bounds->minimum().y >= 2,
                    "Volume validation in world coordinates");
        const bool blocked = candidate.modelRevision().identity == 3
                             && request.initial.support != request.terminal.support;
        return {blocked ? MovementStatus::refused : MovementStatus::ready,
                blocked ? MovementRefusal::collision : MovementRefusal{},
                MovementCoverage::wholeMovement,
                worldRevision};
    }
    std::size_t samples{}, classifications{};
};

NavigationConfiguration profile(std::pmr::memory_resource& memory) {
    constexpr double duration = 2;
    const auto motion = [](double range,
                           MovementContact contact,
                           EndpointSupport endpoints,
                           std::optional<double> control = {}) {
        return MovementDescription{{20, 40, range, 2},
                                   MovementMetric::spatial,
                                   {1, 0, 0},
                                   contact,
                                   endpoints,
                                   {},
                                   control};
    };
    const std::array entries{
        MovementCatalogueInput{
            "ground",
            {3, 1},
            motion(4, MovementContact::continuousSupport, EndpointSupport::required),
            {4, {&duration, 1}}},
        MovementCatalogueInput{"out",
                               {4, 1},
                               motion(5, MovementContact::endpointSupport, EndpointSupport::any),
                               {5, {&duration, 1}}},
        MovementCatalogueInput{
            "volume",
            {5, 1},
            motion(10, MovementContact::endpointSupport, EndpointSupport::forbidden, 40),
            {10, {&duration, 1}}},
        MovementCatalogueInput{"in",
                               {6, 1},
                               motion(5, MovementContact::endpointSupport, EndpointSupport::any),
                               {5, {&duration, 1}}}};
    constexpr MovementCatalogueLimits limits{5, 64, 5, 8192};
    WorkBudget work(2048);
    const auto catalogue =
        MovementCatalogueBuilder().entries(entries).build({11, 1}, limits, work, memory);
    require(bool(catalogue.catalogue), "mixed catalogue");
    const std::array<std::string_view, 4> keys{"ground", "volume", "out", "in"};
    const NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                      {1024, 2048, 1 << 22},
                                      {1 << 18, tolerance, tolerance},
                                      {16, 1 << 20, 1 << 20},
                                      {tolerance, tolerance, tolerance, step, samplingBytes},
                                      1 << 20};
    const auto resolved = NavigationConfigurationBuilder()
                              .common(settings, {12, 1})
                              .requestPolicy({})
                              .movements(*catalogue.catalogue, keys, {12, 1})
                              .movementRequestPolicy({})
                              .resolve({12, 1}, {settings.strategy.size(), limits}, work, memory);
    require(bool(resolved.configuration), "mixed profile");
    return *resolved.configuration;
}

void execute(NavigationPlan& plan,
             Host& host,
             double duration,
             std::ostream& out,
             std::pmr::memory_resource& memory) {
    auto owner = plan.execution(grant);
    require(bool(owner), "admit mixed plan");
    MovementObservation observed{body, worldRevision, 1, 0, ground(1), {}};
    std::uint64_t transitions{}, sequence{};
    for (int tick = 0; tick < 128 && !owner->arrival(); ++tick) {
        auto proposal = owner->propose(observed, step);
        require(proposal.command && proposal.update.report.authority == ExecutionAuthority::unknown,
                "command before receipt");
        const auto& command = *proposal.command;
        require(command.sequence() == ++sequence && command.execution() == grant,
                "mixed grant order");
        switch (command.kind()) {
            case MovementCommandKind::begin:
                observed.owner = grant;
                break;
            case MovementCommandKind::transition: {
                const auto& junction = command.candidate().request().initial;
                require(observed.state.support == junction.support
                            && (observed.state.position - junction.position).length() < tolerance
                            && (observed.state.velocity - junction.velocity).length() < tolerance,
                        "observed junction");
                ++transitions;
                break;
            }
            case MovementCommandKind::advance:
                advance(observed, command, host, samplingBytes, memory);
                observed.state = observeContact(observed.state);
                if (command.final())
                    observed.owner.reset();
                break;
            default:
                require(false, "unexpected mixed interruption");
        }
        ++observed.version;
        owner->acknowledge({grant, sequence, ExecutionReceiptStatus::applied, {}, observed});
    }
    const auto arrival = owner->arrival();
    require(arrival && owner->report().authority == ExecutionAuthority::notOwned && !arrival->owner
                && arrival->state == observed.state && arrival->time == duration
                && transitions == 4,
            "observed arrival and release");
    out << " ARRIVED " << transitions << ' ' << sequence << ' ' << units(arrival->time);
    traceVector(out, arrival->state.position);
    traceVector(out, arrival->state.velocity);
    out << ' ' << arrival->state.support.value().value;
}

void replay(std::string_view scenario, std::pmr::memory_resource& memory) {
    Host host;
    WorkBudget work(4'000'000);
    const auto axes = frame(scenario);
    constexpr Vec3 a{0, 0, -3}, b{0, 0, 3}, c{4, 0, 3}, d{4, 0, -3};
    constexpr Vec3 e{12, 0, -3}, f{12, 0, 3}, g{16, 0, 3}, h{16, 0, -3};
    constexpr std::array<Triangle, 4> triangles{{{a, b, c}, {a, c, d}, {e, f, g}, {e, g, h}}};
    const auto mesh =
        RecastGroundBuilder().build({triangles,
                                     {{}, GroundUpAxis::positiveY},
                                     Aabb::fromCorners({-1, -1, -4}, {17, 4, 4}).value(),
                                     worldRevision},
                                    {.25, .125, 1, .125, .25, 45, 1.3F, 12, 0, 0, 6, 1e-5},
                                    {1 << 24, 1 << 22, 1 << 20},
                                    work,
                                    memory);
    const auto volume = SparseVolumeBuilder().build(
        host,
        {Aabb::fromCorners(axes.minimum, axes.maximum).value(), axes.origin, worldRevision},
        VolumeSettings(3),
        {1 << 20, 1 << 20, 1024},
        work,
        memory);
    require(mesh.mesh && volume.volume, "mixed providers");
    auto configuration = std::optional{profile(memory)};
    const auto selected = configuration->movements();
    const std::array groundChoices{selected[0].entry->choice()},
        volumeChoices{selected[1].entry->choice()};
    const std::array anchors{ground(1), ground(3), ground(13), ground(15)};
    auto floor = buildGroundMovementSource(*mesh.mesh,
                                           host,
                                           groundChoices,
                                           body,
                                           {1, 1},
                                           {1024, 1 << 22},
                                           requestRevision,
                                           work,
                                           memory,
                                           anchors);
    constexpr std::array<VolumeMovementVariant, 1> variants{{{{}, 0}}};
    auto air = buildVolumeMovementSource(*volume.volume,
                                         axes.departure,
                                         axes.arrival,
                                         variants,
                                         volumeChoices,
                                         body,
                                         {1 << 20, 1 << 20, 64},
                                         requestRevision,
                                         work,
                                         memory);
    require(floor.source && air.source, "mixed movement sources");
    const std::array links{
        MovementSourceLink{
            {1},
            JoinedMovementSource::stateId(MovementSourceSlot::second, air.initialState).value(),
            selected[2].entry->choice().model,
            2},
        MovementSourceLink{
            JoinedMovementSource::stateId(MovementSourceSlot::second, air.goalState).value(),
            {2},
            selected[3].entry->choice().model,
            2}};
    WorkContext context{work, memory};
    auto joined = JoinedMovementSource::build(
        {*floor.source, {}},
        {*air.source, axes.origin, axes.rotation, axes.positionError, axes.velocityError},
        links,
        body,
        requestRevision,
        context);
    require(bool(joined.source), "direct native joined source");
    const SearchRegistry search;
    auto plan =
        NavigationBuilder()
            .body(body, host)
            .search(search)
            .source(std::make_shared<JoinedMovementSource>(std::move(*joined.source)), {0}, {3})
            .configuration(configuration->withoutMovementSelection())
            .open(agent(body).from(anchors.front()).goal(anchors.back()),
                  requestRevision,
                  work,
                  memory);
    configuration.reset();
    require(bool(plan.plan), "open native mixed plan");
    auto report = plan.plan->report();
    for (int tick = 0; tick < 128 && report.phase == NavigationPhase::planning; ++tick)
        report = plan.plan->advance(32);
    const auto* sequence = plan.plan->prepared();
    require(report.phase == NavigationPhase::ready && sequence && sequence->phases().size() == 5
                && sequence->cost() == 10 && sequence->duration() == 10,
            "prepare five native mixed phases");
    std::ostringstream out;
    out << scenario << ' ' << host.classifications << ' ' << host.samples << ' '
        << units(sequence->cost()) << ' ' << units(sequence->duration());
    auto previous = anchors.front();
    for (const auto& phase : sequence->phases()) {
        const auto& request = phase.candidate.request();
        require(request.initial == previous, "exact native phase continuity");
        out << ' ' << phase.candidate.modelRevision().identity << ' ' << units(request.duration);
        traceVector(out, request.terminal.position);
        traceVector(out, request.terminal.velocity);
        out << ' ' << (request.terminal.support ? request.terminal.support->value : 0);
        previous = request.terminal;
    }
    require(previous == anchors.back(), "native goal");
    execute(*plan.plan, host, sequence->duration(), out, memory);
    std::cout << out.str() << '\n';
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "expected mixed fixture path");
        std::ifstream fixture(argv[1]);
        require(bool(fixture), "open mixed fixture");
        std::string scenario;
        std::size_t count{};
        while (std::getline(fixture, scenario)) {
            if (!scenario.empty() && scenario.back() == '\r')
                scenario.pop_back();
            if (scenario.empty() || scenario.front() == '#')
                continue;
            replay(scenario, *std::pmr::new_delete_resource());
            ++count;
        }
        require(fixture.eof() && count == 3, "read three mixed fixtures");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
