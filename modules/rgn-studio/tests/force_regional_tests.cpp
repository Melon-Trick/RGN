// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "simulation/scene_world.h"
#include "simulation/movement_descriptions.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/regional_route.h>
#include <array>
#include <cstdio>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
constexpr MovementBody body{1};
constexpr SourceRevision owner{201, 1}, firstWindow{202, 1}, secondWindow{202, 2};
constexpr SourceRevision firstPermit{203, 1}, renewedPermit{203, 2};
constexpr double step = .125, phaseDuration = 2;
constexpr std::size_t bytes = 1 << 16;

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

struct Coverage final : ForceRegionalCoverage {
    bool secondCurrent{true};
    bool current(SourceRevision revision) const noexcept override {
        return revision.identity == firstWindow.identity
               && revision.revision >= firstWindow.revision && revision.revision <= 4
               && (secondCurrent || revision != secondWindow);
    }
};

class AnchorSource final : public MovementSource {
public:
    AnchorSource(SourceRevision revision, MovementState anchor)
        : revision_(revision), anchor_(anchor) {}
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    MovementNodeResult state(SearchState state, WorkContext&) override {
        return state.value == 0 ? MovementNodeResult{SearchSourceStatus::ready, anchor_}
                                : MovementNodeResult{SearchSourceStatus::invalid, {}};
    }
    SearchSourceStatus expand(SearchState, MovementTransitionSink&, WorkContext&) override {
        return SearchSourceStatus::ready;
    }
    MovementLookup describe(SearchAction, WorkContext&) override {
        return {SearchSourceStatus::invalid, {}};
    }

private:
    SourceRevision revision_;
    MovementState anchor_;
};

struct Provider final : RegionalMovementProvider {
    explicit Provider(bool supported) {
        for (std::size_t index = 0; index < anchors.size(); ++index)
            anchors[index] = {{2. * index, supported ? 0. : 5., 0},
                              index >= 2 ? Vec3{} : Vec3{1, 0, 0},
                              supported ? std::optional{MovementSupport{1}} : std::nullopt,
                              0};
        anchors[3].position.x = anchors[2].position.x;
        anchors[3].position.z = 2;
    }
    static SourceRevision revision(std::size_t index) noexcept {
        return {204 + index, 1};
    }
    RegionalMovementLoad
    load(SourceRevision requested, WorkBudget& work, std::pmr::memory_resource& memory) override {
        if (!work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        for (std::size_t index = 0; index < anchors.size(); ++index) {
            if (requested != revision(index))
                continue;
            const auto center = anchors[index].position;
            const Vec3 margin{1, 1, 1};
            return {SearchSourceStatus::ready,
                    LoadedMovementRegion{std::allocate_shared<AnchorSource>(
                                             std::pmr::polymorphic_allocator<AnchorSource>(&memory),
                                             requested,
                                             anchors[index]),
                                         *Aabb::fromCorners(center - margin, center + margin)}};
        }
        return {SearchSourceStatus::missingData, {}};
    }
    std::array<MovementState, 4> anchors;
};

NavigationConfiguration configuration() {
    const NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                      {16, 32, bytes},
                                      {bytes, 1e-7, 1e-7},
                                      {8, bytes, bytes},
                                      {1e-7, 1e-7, 0, step, bytes},
                                      bytes};
    auto config = NavigationConfigurationBuilder()
                      .common(settings, {212, 1})
                      .requestPolicy({})
                      .resolve({213, 1}, 32);
    require(bool(config.configuration), "bounded regional fixture configuration");
    return std::move(*config.configuration);
}

struct Fixture {
    Fixture(bool supported, double brakeDuration = 1)
        : provider(supported),
          world(BoxBodyWorld(body, {210, 1}, {0, -8, 0}, {.125, .125, .125}, false, 0, 16),
                supported ? std::vector<Platform>{{-2, 8, -3, 3}} : std::vector<Platform>{}),
          regional(
              ForceRegionalSettings{coverage, firstPermit.identity, brakeDuration, 1e-7, 1e-7}),
          host(world,
               world,
               body,
               provider.anchors.front(),
               {2,
                100,
                20,
                4,
                1e-7,
                1e-7,
                1e-7,
                bytes,
                supported ? ForceConstraint::support : ForceConstraint::freeSpace,
                1e-7},
               nullptr,
               nullptr,
               nullptr,
               {},
               nullptr,
               &regional),
          model(MovementBuilder(supported ? demonstration::walking({32, 64, 16, 4}, {1, 0, 0})
                                          : demonstration::flying({32, 64, 16, 4}, {1, 0, 0}, 64))
                    .build({211, 1})
                    .model) {
        const auto config = configuration();
        require(bool(model), "regional fixture model");
        SearchRegistry registry;
        const auto builder =
            NavigationBuilder().body(body, world).configuration(config).search(registry);
        auto first = prepare(builder, 0, firstWindow);
        auto second = prepare(builder, 1, secondWindow);
        require(first->execution(execution, owner)
                    && second->stageRegional(*execution, firstPermit, 2 * bytes)
                           == MovementStatus::ready,
                "stage both real kernel windows under one execution");
        require(
            host.offerRegionalContinuation(passage(firstPermit, provider.anchors[1]), context).issue
                == ExecutionIssue::none,
            "register a bounded host permit for the upcoming frontier");
    }
    std::unique_ptr<NavigationPlan>
    prepare(const NavigationBuilder& builder, std::size_t index, SourceRevision revision) {
        const RegionalMovementRequest request{{Provider::revision(index), {0}},
                                              {Provider::revision(index + 1), {0}},
                                              RegionalMovementPort{{0}, {0}, model, phaseDuration},
                                              body,
                                              revision};
        auto window = RegionalMovementWindow::build(provider, request, bytes, navigation, memory);
        require(bool(window.window), "regional anchor leases acquired");
        auto result = builder.buildRegional(std::move(*window.window), navigation, memory);
        require(result.plan && result.plan->advance(16).phase == NavigationPhase::ready,
                "regional movement physically prepared");
        return std::move(result.plan);
    }
    static ForceRegionalPassage passage(SourceRevision permit, MovementState state) noexcept {
        return {permit, owner, firstWindow, secondWindow, state};
    }
    MovementCommand next() {
        auto proposal = execution->propose(host.snapshot(), step);
        require(bool(proposal.command), "regional command available");
        return *proposal.command;
    }
    ExecutionReceipt submit(const MovementCommand& command) {
        const auto receipt = host.submit(command, context);
        if (receipt.problem.issue != ExecutionIssue::none)
            std::fprintf(stderr,
                         "kind=%d sequence=%llu issue=%d movement=%d refusal=%d\n",
                         static_cast<int>(command.kind()),
                         static_cast<unsigned long long>(command.sequence()),
                         static_cast<int>(receipt.problem.issue),
                         static_cast<int>(receipt.problem.movement),
                         static_cast<int>(receipt.problem.refusal));
        execution->acknowledge(receipt);
        return receipt;
    }
    MovementCommand closingAdvance() {
        for (unsigned tick = 0; tick < 64; ++tick) {
            const auto command = next();
            if (command.regionalContinuation())
                return command;
            const auto receipt = submit(command);
            require(receipt.status == ExecutionReceiptStatus::applied
                        && receipt.regionalRevision == firstWindow,
                    "physical movement echoes its current window revision");
        }
        throw std::runtime_error("Missing regional closing advance");
    }
    void arrive() {
        for (unsigned tick = 0; tick < 64 && !execution->arrival(); ++tick) {
            const auto receipt = submit(next());
            require(receipt.status == ExecutionReceiptStatus::applied
                        && receipt.regionalRevision == secondWindow,
                    "second window drives the actual body");
        }
        const auto actual = host.snapshot();
        const auto& destination = provider.anchors[2];
        require(execution->arrival() && !host.snapshot().owner
                    && execution->arrival()->state == actual.state
                    && (actual.state.position - destination.position).length() <= 1e-7
                    && (actual.state.velocity - destination.velocity).length() <= 1e-7
                    && actual.state.support == destination.support
                    && execution->regionalResidentBytes() == 0,
                "final receipt records actual arrival and retires both regional leases");
    }
    void stop() {
        const auto command = next();
        require(command.kind() == MovementCommandKind::interrupt, "same owner requests a brake");
        const auto before = host.snapshot();
        const auto receipt = submit(command);
        require(receipt.status == ExecutionReceiptStatus::unknown && host.snapshot().owner == owner
                    && host.snapshot().state == before.state
                    && execution->regionalResidentBytes() > 0,
                "unknown stop retains the actual moving body and its windows");
        for (unsigned tick = 0; tick < 32 && !execution->stopped(); ++tick) {
            host.safetyTick(step, context);
            execution->acknowledge(host.reconcile(owner, command.sequence(), context));
        }
        const auto after = host.snapshot();
        require(execution->stopped() && !execution->arrival() && !after.owner
                    && after.state.velocity == Vec3{} && after.time > before.time
                    && execution->regionalResidentBytes() == 0,
                "a finite physical brake confirms the stop and retires windows");
    }

    Provider provider;
    SceneWorld world;
    Coverage coverage;
    ForceRegionalControl regional;
    ForceHost host;
    std::shared_ptr<const MovementModel> model;
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkBudget navigation{100'000}, physics{100'000};
    WorkContext context{physics, memory};
    std::optional<MovementExecution> execution;
};

void handoff() {
    for (const bool supported : {true, false}) {
        Fixture fixture(supported);
        const auto frontier = fixture.submit(fixture.closingAdvance());
        require(frontier.regionalContinuation == firstPermit
                    && frontier.observation->owner == owner,
                "the protected frontier is applied without releasing the owner");
        fixture.host.impulse({0, 0, .125});
        const auto actual = fixture.host.snapshot();
        require(fixture.host
                        .offerRegionalContinuation(Fixture::passage(renewedPermit, actual.state),
                                                   fixture.context)
                        .issue
                    == ExecutionIssue::none,
                "fresh permit proves a brake from the real disturbed frontier");
        const auto transfer = fixture.execution->proposeRegionalContinuation(actual, renewedPermit);
        require(bool(transfer.command), "kernel prepares a continuation from the actual pose");
        const auto applied = fixture.host.submit(*transfer.command, fixture.context);
        const auto effects = fixture.host.appliedCommands;
        require(applied.status == ExecutionReceiptStatus::applied
                    && applied.regionalRevision == secondWindow
                    && applied.regionalContinuation == renewedPermit
                    && applied.observation->owner == owner,
                "the physical transfer applies and echoes its renewed permit");
        const auto resident = fixture.execution->regionalResidentBytes();
        fixture.execution->acknowledge(
            {owner, transfer.command->sequence(), ExecutionReceiptStatus::unknown});
        require(resident > 0 && fixture.execution->regionalResidentBytes() == resident,
                "unknown transfer keeps both windows even after the host applies it");
        const auto replay = fixture.host.submit(*transfer.command, fixture.context);
        require(replay.regionalContinuation == renewedPermit
                    && fixture.host.appliedCommands == effects,
                "a duplicate command replays the applied receipt only");
        fixture.execution->acknowledge(replay);
        require(fixture.execution->regionalResidentBytes() < resident,
                "confirmed transfer retires the outgoing lease");
        fixture.arrive();
    }
}

void revoked() {
    for (const bool coverageLost : {false, true}) {
        Fixture fixture(false);
        require(fixture.submit(fixture.closingAdvance()).status == ExecutionReceiptStatus::applied,
                "certify a physical frontier before testing revocation");
        const auto before = fixture.host.snapshot();
        const bool canonical = before.state == fixture.provider.anchors[1];
        const auto permit = canonical ? firstPermit : renewedPermit;
        if (!canonical)
            require(fixture.host
                            .offerRegionalContinuation(Fixture::passage(permit, before.state),
                                                       fixture.context)
                            .issue
                        == ExecutionIssue::none,
                    "protect the exact integrated frontier even with rounding drift");
        const auto transition =
            canonical ? std::optional{fixture.next()}
                      : fixture.execution->proposeRegionalContinuation(before, permit).command;
        require(bool(transition), "prepare a transfer from the protected frontier");
        if (coverageLost)
            fixture.coverage.secondCurrent = false;
        else
            require(fixture.host.revokeRegionalContinuation(permit),
                    "revoke only the current permit");
        const auto refused = fixture.submit(*transition);
        require(refused.status == ExecutionReceiptStatus::declined
                    && refused.problem.movement == MovementStatus::stale
                    && fixture.host.snapshot().version == before.version
                    && fixture.host.snapshot().owner == owner,
                "a withdrawn permit or coverage blocks transfer before effects");
        fixture.stop();
        require((fixture.host.snapshot().state.position - before.state.position - Vec3{.125, 0, 0})
                        .length()
                    <= 1e-12,
                "retained frontier brake produces its finite stopping displacement");
    }
}

void brakeRefusal() {
    Fixture fixture(true, .125);
    const auto closing = fixture.closingAdvance();
    const auto before = fixture.host.snapshot();
    const auto refused = fixture.submit(closing);
    require(refused.status == ExecutionReceiptStatus::declined
                && refused.problem.refusal == MovementRefusal::duration
                && fixture.host.snapshot().version == before.version
                && fixture.host.snapshot().state == before.state,
            "a frontier without a brake inside its grant is rejected before the last advance");
    fixture.stop();
}

void drift() {
    Fixture fixture(false);
    require(fixture.submit(fixture.next()).status == ExecutionReceiptStatus::applied,
            "original owner begins a regional phase");
    require(fixture.submit(fixture.next()).status == ExecutionReceiptStatus::applied,
            "the phase moves before the disturbance");
    fixture.host.impulse({0, 0, 1e-8}); // Smaller than the kernel tracking tolerance.
    const auto before = fixture.host.snapshot();
    const auto refused = fixture.submit(fixture.next());
    require(refused.status == ExecutionReceiptStatus::declined
                && refused.problem.issue == ExecutionIssue::deviation
                && fixture.host.snapshot().version == before.version
                && fixture.host.snapshot().state == before.state,
            "a nominal force cannot silently erase even an in-tolerance disturbance");
    fixture.stop();
}

class BranchTopology final : public RegionalRouteTopology {
public:
    explicit BranchTopology(std::shared_ptr<const MovementModel> model)
        : model_(std::move(model)) {}
    void closeDirect() noexcept {
        ++revision_.revision;
    }
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        return {state.value < 4 ? SearchSourceStatus::ready : SearchSourceStatus::invalid,
                state == SearchState{2},
                0};
    }
    SearchSourceStatus expand(SearchState from, SearchTransitionSink& sink, WorkContext&) override {
        for (const auto& arc : arcs)
            if (arc.from == from && available(arc) && !sink.offer({arc.to, arc.action, 1, 0}))
                break;
        return SearchSourceStatus::ready;
    }
    RegionalRouteAnchor anchor(SearchState state, WorkContext&) override {
        return state.value < 4 ? RegionalRouteAnchor{SearchSourceStatus::ready,
                                                     RegionalMovementAnchor{
                                                         Provider::revision(state.value), {0}}}
                               : RegionalRouteAnchor{SearchSourceStatus::invalid, {}};
    }
    RegionalRouteLink
    link(SearchState from, SearchState to, SearchAction action, WorkContext&) override {
        for (const auto& arc : arcs)
            if (arc.from == from && arc.to == to && arc.action == action && available(arc))
                return {SearchSourceStatus::ready,
                        RegionalMovementPort{{0}, {0}, model_, phaseDuration}};
        return {SearchSourceStatus::invalid, {}};
    }

private:
    struct Arc {
        SearchState from, to;
        SearchAction action;
    };
    static constexpr std::array arcs{Arc{{1}, {2}, {1}}, Arc{{1}, {3}, {2}}, Arc{{3}, {2}, {3}}};
    bool available(const Arc& arc) const noexcept {
        return arc.action.value != 1 || revision_.revision == 1;
    }
    SourceRevision revision_{214, 1};
    std::shared_ptr<const MovementModel> model_;
};

void restart() {
    Fixture fixture(false);
    const auto config = configuration();
    SearchRegistry registry;
    const auto builder =
        NavigationBuilder().body(body, fixture.world).configuration(config).search(registry);
    BranchTopology topology(fixture.model);
    std::array<SearchPathStep, 4> path;
    const auto select = [&](RegionalRouteTopology& space) {
        auto search = registry.create(searchAlgorithms::aStar,
                                      space,
                                      {1},
                                      fixture.navigation,
                                      {16, 32, bytes},
                                      fixture.memory);
        require(bool(search.query), "select a regional suffix");
        const auto result = search.query->advance(16);
        require(result.status == SearchStatus::found && result.pathSize <= path.size()
                    && search.query->copyPath(std::span(path).first(result.pathSize))
                           == SearchCopyStatus::copied,
                "bounded search returns a complete abstract path");
        return result;
    };
    require(select(topology).pathSize == 2 && path[1].state == SearchState{2},
            "original itinerary selects the direct passage");
    require(fixture.submit(fixture.closingAdvance()).status == ExecutionReceiptStatus::applied,
            "the original owner reaches the real frontier");
    fixture.host.impulse({.25, 0, 0});
    require(fixture.host.revokeRegionalContinuation(firstPermit), "withdraw the direct permit");
    const auto refused = fixture.execution->propose(fixture.host.snapshot(), step);
    require(!refused.command && refused.update.report.interruptionRequested,
            "the old token cannot authorize a transition from the changed observation");
    fixture.stop();

    topology.closeDirect();
    fixture.coverage.secondCurrent = false;
    std::array<RegionalRouteEdge, 1> exclusions;
    RegionalRouteRepair repair(
        topology, fixture.world, body, config, {215, 1}, exclusions, fixture.navigation);
    const auto route = select(repair);
    const auto suffix = std::span(path).first(route.pathSize);
    require(route.pathSize == 3 && path[1].state == SearchState{3}
                && path[2].state == SearchState{2},
            "recompute through a physically distinct port to the original destination");
    const SourceRevision alternateWindow{firstWindow.identity, 3},
        finalWindow{firstWindow.identity, 4};
    const SourceRevision replacement{216, 1};
    const RegionalStoppedDeparture departure{*fixture.execution,
                                             fixture.host.snapshot(),
                                             {1},
                                             {2},
                                             RegionalStopConnector{fixture.model, phaseDuration}};
    auto first = builder.refineRegional(repair,
                                        route,
                                        suffix,
                                        0,
                                        fixture.provider,
                                        alternateWindow,
                                        {bytes, bytes},
                                        fixture.memory,
                                        &departure);
    auto second = builder.refineRegional(
        repair, route, suffix, 1, fixture.provider, finalWindow, {bytes, bytes}, fixture.memory);
    require(first.advance(16).phase == NavigationPhase::ready
                && second.advance(16).phase == NavigationPhase::ready,
            "physically refine the alternate suffix and the observed stop connector");
    auto firstPlan = first.takePlan(), secondPlan = second.takePlan();
    std::optional<MovementExecution> execution;
    require(firstPlan->execution(execution, replacement)
                && secondPlan->stageRegional(*execution, renewedPermit, 2 * bytes)
                       == MovementStatus::ready,
            "the new route stages both windows under a distinct authority");
    auto permit = ForceRegionalPassage{
        renewedPermit, replacement, alternateWindow, finalWindow, fixture.provider.anchors[3]};
    require(fixture.host.offerRegionalContinuation(permit, fixture.context).issue
                == ExecutionIssue::none,
            "the host registers the alternate moving passage");
    const auto joint = execution->regionalResidentBytes();
    bool visited = false;
    for (unsigned tick = 0; tick < 96 && !execution->arrival(); ++tick) {
        const auto observed = fixture.host.snapshot();
        auto next = [&] {
            if (visited && observed.state != permit.frontier
                && execution->regionalResidentBytes() == joint) {
                ++permit.permit.revision;
                permit.frontier = observed.state;
                require(fixture.host.offerRegionalContinuation(permit, fixture.context).issue
                            == ExecutionIssue::none,
                        "renew the alternate frontier from its actual state");
                return execution->proposeRegionalContinuation(observed, permit.permit);
            }
            return execution->propose(observed, step);
        }();
        require(bool(next.command), "the replacement execution supplies a physical command");
        const auto receipt = fixture.host.submit(*next.command, fixture.context);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "the replacement command applies");
        execution->acknowledge(receipt);
        if (next.command->kind() == MovementCommandKind::advance
            && next.command->regionalContinuation()) {
            visited = true;
            require((receipt.observation->state.position - fixture.provider.anchors[3].position)
                                .length()
                            <= 1e-7
                        && receipt.observation->owner == replacement,
                    "observe the detour portal at its own position under the new authority");
        }
    }
    require(visited && execution->arrival() && !fixture.host.snapshot().owner
                && (execution->arrival()->state.position - fixture.provider.anchors[2].position)
                           .length()
                       <= 1e-7
                && execution->regionalResidentBytes() == 0,
            "the real body arrives after braking and selecting the distinct portal");
    std::printf("regional-force-restart navigation=%llu physical=%llu windows=%zu control=%zu\n",
                static_cast<unsigned long long>(fixture.navigation.used()),
                static_cast<unsigned long long>(fixture.physics.used()),
                joint,
                sizeof(ForceRegionalControl));
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view name = argv[1];
        if (name == "handoff")
            handoff();
        else if (name == "revoked")
            revoked();
        else if (name == "brake-refusal")
            brakeRefusal();
        else if (name == "drift")
            drift();
        else if (name == "restart")
            restart();
        else
            return 2;
        std::printf("Studio regional force %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Studio regional force: %s\n", error.what());
        return 1;
    }
}
