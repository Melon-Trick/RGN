// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "simulation/scene_world.h"
#include "simulation/force_group.h"
#include "simulation/linear_neighbor.h"
#include "simulation/force_permit_coordination.h"
#include "simulation/movement_descriptions.h"
#include "navigation/regional_journey.h"
#include "navigation/regional_passage.h"
#include "navigation/detail/passage_regions.h"
#include "navigation/coordinated_control.h"
#include "scene/box_geometry.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <string_view>
#include <thread>
#include <vector>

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
        return revision == firstWindow || (secondCurrent && revision == secondWindow);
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
    explicit Provider(bool supported,
                      bool resting = false,
                      double lane = 0,
                      Vec3 exitOffset = {},
                      bool holdFirst = false) {
        for (std::size_t index = 0; index < anchors.size(); ++index)
            anchors[index] = {{2. * index, supported ? 0. : 5., lane},
                              resting || index >= 2 ? Vec3{} : Vec3{1, 0, 0},
                              supported ? std::optional{MovementSupport{1}} : std::nullopt,
                              0};
        anchors.back().position = anchors.back().position + exitOffset;
        if (holdFirst)
            anchors[1] = anchors.front();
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
    std::array<MovementState, 3> anchors;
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
    Fixture(bool supported,
            double brakeDuration = 1,
            ForcePermitCoordination* coordination = nullptr,
            const ForceGroup* group = nullptr,
            MovementBody member = body,
            SourceRevision executionId = owner,
            double lane = 0,
            Vec3 exitOffset = {},
            bool bindBeforeOffer = false,
            bool holdFirst = false)
        : provider(supported, coordination || group, lane, exitOffset, holdFirst), member(member),
          world(BoxBodyWorld(member, {210, 1}, {0, -8, 0}, {.125, .125, .125}, false, 0, 16),
                supported ? std::vector<Platform>{{-2, 8, -3, 3}} : std::vector<Platform>{}),
          host(world,
               world,
               member,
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
               coordination,
               group,
               nullptr,
               {},
               nullptr,
               ForceRegionalSettings{coverage,
                                     firstPermit.identity,
                                     brakeDuration,
                                     1e-7,
                                     1e-7,
                                     coordination ? ForceRegionalSettings::Mode::coordinatedRest
                                                  : ForceRegionalSettings::Mode::direct}),
          model(MovementBuilder(supported ? demonstration::walking({32, 64, 16, 4}, {1, 0, 0})
                                          : demonstration::flying({32, 64, 16, 4}, {1, 0, 0}, 64))
                    .build({211, 1})
                    .model) {
        const auto config = configuration();
        require(bool(model), "regional fixture model");
        SearchRegistry registry;
        const auto builder =
            NavigationBuilder().body(member, world).configuration(config).search(registry);
        auto first = prepare(builder, 0, firstWindow);
        auto second = prepare(builder, 1, secondWindow);
        require(first->execution(execution, executionId), "acquire original execution");
        const auto staged =
            coordination && !bindBeforeOffer
                ? second->stageCoordinatedRegional(*execution, firstPermit, 2 * bytes)
                : second->stageRegional(*execution, firstPermit, 2 * bytes);
        require(staged == MovementStatus::ready,
                "stage both real kernel windows under one execution");
        if (!bindBeforeOffer)
            offerWindow();
    }
    void offerWindow() {
        require(host.offerRegionalContinuation({firstPermit,
                                                execution->executionRevision(),
                                                firstWindow,
                                                secondWindow,
                                                provider.anchors[1]},
                                               context)
                        .issue
                    == ExecutionIssue::none,
                "register a bounded host permit for the upcoming frontier");
    }
    std::unique_ptr<NavigationPlan>
    prepare(const NavigationBuilder& builder, std::size_t index, SourceRevision revision) {
        const RegionalMovementRequest request{{Provider::revision(index), {0}},
                                              {Provider::revision(index + 1), {0}},
                                              RegionalMovementPort{{0}, {0}, model, phaseDuration},
                                              member,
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
        const bool settledAtRest = before.state.velocity == Vec3{} && after.state == before.state
                                   && after.time == before.time;
        require(execution->stopped() && !execution->arrival() && !after.owner
                    && after.state.velocity == Vec3{} && (settledAtRest || after.time > before.time)
                    && execution->regionalResidentBytes() == 0,
                "a finite physical brake confirms the stop and retires windows");
    }

    Provider provider;
    MovementBody member;
    SceneWorld world;
    Coverage coverage;
    ForceHost host;
    std::shared_ptr<const MovementModel> model;
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    WorkBudget navigation{100'000}, physics{100'000};
    WorkContext context{physics, memory};
    std::optional<MovementExecution> execution;
};

void jointRegional(bool supported, bool conflict = false, bool brake = false) {
    ForceGroup group({2, 1, bytes, 12});
    Fixture first(supported, 1, nullptr, &group, body, owner, 0, conflict ? Vec3{0, 0, 2} : Vec3{});
    Fixture second(
        supported, 1, nullptr, &group, {2}, {241, 1}, 2, conflict ? Vec3{0, 0, -2} : Vec3{});
    const std::array hosts{&first.host, &second.host};
    require(group.bind(hosts), "bind the two regional hosts to one physical transaction");
    alignas(ForceHost) std::array<std::byte, bytes> scratch;
    const auto buildPopulation = [&](const MovementObservation& a, const MovementObservation& b) {
        const auto neighbor = [](const MovementObservation& observed) {
            constexpr Vec3 half{.125, .125, .125};
            return NeighborObservation{
                observed,
                *Aabb::fromCorners(observed.state.position - half, observed.state.position + half),
                NeighborKnowledge::linearVelocity,
                {}};
        };
        const std::array observations{neighbor(a), neighbor(b)};
        const auto built = NeighborPopulationBuilder()
                               .observations(observations)
                               .build({{242, a.version},
                                       {243, 1},
                                       a.time,
                                       a.time,
                                       Aabb::fromCorners({-32, -32, -32}, {32, 32, 32})},
                                      {2, 2, bytes},
                                      first.physics,
                                      first.memory);
        require(bool(built.source), "capture both bodies before the regional transaction");
        return AvoidancePopulation::prepare(
            built.source,
            {phaseDuration, 8, .25, .125, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
            first.physics);
    };
    const auto settle = [&](Fixture& fixture, const MovementCommand& command) {
        const auto receipt =
            fixture.host.reconcile(command.execution(), command.sequence(), first.context);
        require(receipt.status == ExecutionReceiptStatus::applied
                    && receipt.regionalRevision == command.regionalRevision()
                    && fixture.execution->acknowledge(receipt).report.problem.issue
                           == ExecutionIssue::none,
                "settle one real receipt with its own regional window");
    };
    bool transferred = false;
    for (unsigned tick = 0; tick < 2 * phaseDuration / step + 2; ++tick) {
        const auto left = first.next(), right = second.next();
        const std::array commands{ForceGroupCommand{left, 0, 1e-7},
                                  ForceGroupCommand{right, 1, 1e-7}};
        require(left.kind() == right.kind(), "the two agents share the same phase clock");
        const bool transition = left.kind() == MovementCommandKind::transition;
        std::optional<AvoidancePopulation> population;
        if (left.kind() == MovementCommandKind::begin || transition) {
            auto snapshot = buildPopulation(left.before(), right.before());
            require(bool(snapshot.population), "prepare a joint population for physical admission");
            population = std::move(snapshot.population);
        }
        const auto priorLeft = first.execution->regionalResidentBytes();
        const auto priorRight = second.execution->regionalResidentBytes();
        if (transition) {
            const auto unchanged = [&] {
                return force_detail::sameObservation(first.host.snapshot(), left.before())
                       && force_detail::sameObservation(second.host.snapshot(), right.before())
                       && first.host.latestReceipt()->sequence + 1 == left.sequence()
                       && second.host.latestReceipt()->sequence + 1 == right.sequence()
                       && first.execution->regionalResidentBytes() == priorLeft
                       && second.execution->regionalResidentBytes() == priorRight;
            };
            const auto individual = first.host.submit(left, first.context);
            require(individual.status == ExecutionReceiptStatus::unknown
                        && individual.problem.movement == MovementStatus::unsupported
                        && unchanged(),
                    "an individual command cannot publish a group transfer");
            if (!conflict) {
                const auto limited = group.apply(commands, {}, first.physics, &*population);
                require(limited.movement == MovementStatus::memoryLimit && unchanged(),
                        "scratch refusal leaves both owners, windows and receipts unchanged");
                second.coverage.secondCurrent = false;
                const auto revoked = group.apply(commands, scratch, first.physics, &*population);
                require(revoked.movement == MovementStatus::stale && unchanged(),
                        "a stale lease on the second host prevents either transfer");
                second.coverage.secondCurrent = true;
                second.host.horizontalGain = .75;
                const auto deviated = group.apply(commands, scratch, first.physics, &*population);
                require(deviated.issue == ExecutionIssue::deviation && unchanged(),
                        "a noncanonical physical frontier is refused before either transfer");
                second.host.horizontalGain = 1;
            } else {
                const auto refused = group.apply(commands, scratch, first.physics, &*population);
                require(refused.issue == ExecutionIssue::movementFailure
                            && (refused.movement == MovementStatus::refused
                                || (refused.movement == MovementStatus::unsupported
                                    && refused.refusal == MovementRefusal::coverage))
                            && unchanged(),
                        "crossing force traces refuse the whole transaction before either effect");
                return;
            }
        }
        const auto applied =
            group.apply(commands, scratch, first.physics, population ? &*population : nullptr);
        if (applied.issue != ExecutionIssue::none)
            std::fprintf(stderr,
                         "joint kind=%u issue=%u movement=%u refusal=%u\n",
                         unsigned(left.kind()),
                         unsigned(applied.issue),
                         unsigned(applied.movement),
                         unsigned(applied.refusal));
        require(applied.issue == ExecutionIssue::none,
                "publish the verified physical effects of the two regional owners");
        if (transition) {
            transferred = true;
            require(first.execution
                                ->acknowledge({left.execution(),
                                               left.sequence(),
                                               ExecutionReceiptStatus::unknown})
                                .event
                            == ExecutionEvent::awaitingReceipt
                        && first.execution->regionalResidentBytes() == priorLeft,
                    "an unknown transfer receipt retains the outgoing window");
            const auto afterLeft = first.host.snapshot(), afterRight = second.host.snapshot();
            require(group.apply(commands, scratch, first.physics, &*population).issue
                            == ExecutionIssue::none
                        && force_detail::sameObservation(afterLeft, first.host.snapshot())
                        && force_detail::sameObservation(afterRight, second.host.snapshot()),
                    "replaying the receipt identity applies no new group effect");
            settle(second, right);
            require(second.execution->regionalResidentBytes() < priorRight
                        && first.execution->regionalResidentBytes() == priorLeft
                        && !first.execution->propose(first.host.snapshot(), step).command,
                    "each window retires at its own receipt and the pending owner cannot advance");
        } else
            settle(second, right);
        settle(first, left);
        if (brake && transferred && !transition) {
            const auto beforeLeft = first.host.snapshot(), beforeRight = second.host.snapshot();
            const auto leftEngagement = first.execution->engagement();
            const auto rightEngagement = second.execution->engagement();
            auto current = buildPopulation(beforeLeft, beforeRight);
            require(leftEngagement && rightEngagement && current.population
                        && beforeLeft.state.velocity != Vec3{}
                        && beforeRight.state.velocity != Vec3{},
                    "both regional bodies are engaged in the second window");
            const std::array engagements{*leftEngagement, *rightEngagement};
            first.execution->requestInterruption();
            second.execution->requestInterruption();
            const std::array stop{ForceGroupCommand{first.next(), 0, 1e-7},
                                  ForceGroupCommand{second.next(), 1, 1e-7}};
            const auto leftBytes = first.execution->regionalResidentBytes();
            const auto rightBytes = second.execution->regionalResidentBytes();
            const auto unchanged = [&] {
                return force_detail::sameObservation(first.host.snapshot(), beforeLeft)
                       && force_detail::sameObservation(second.host.snapshot(), beforeRight)
                       && first.host.latestReceipt()->sequence == left.sequence()
                       && second.host.latestReceipt()->sequence == right.sequence()
                       && first.execution->regionalResidentBytes() == leftBytes
                       && second.execution->regionalResidentBytes() == rightBytes;
            };
            second.coverage.secondCurrent = false;
            const auto refused =
                group.stopEarly(stop, engagements, *current.population, 1, scratch, first.physics);
            require(refused.movement == MovementStatus::stale && unchanged(),
                    "a stale active lease on one body rejects both stops before any effect");
            second.coverage.secondCurrent = true;
            require(
                group.stopEarly(stop, engagements, *current.population, 1, scratch, first.physics)
                        .issue
                    == ExecutionIssue::none,
                "retry with current coverage publishes the two verified stops");
            const auto afterLeft = first.host.snapshot(), afterRight = second.host.snapshot();
            require(
                group.stopEarly(stop, engagements, *current.population, 1, scratch, first.physics)
                            .issue
                        == ExecutionIssue::none
                    && force_detail::sameObservation(first.host.snapshot(), afterLeft)
                    && force_detail::sameObservation(second.host.snapshot(), afterRight),
                "replayed stop receipts never apply a second physical effect");
            settle(first, stop[0].command);
            settle(second, stop[1].command);
            require(!first.execution->regionalResidentBytes()
                        && !second.execution->regionalResidentBytes(),
                    "each confirmed stop returns its regional lease");
            return;
        }
        if (first.execution->arrival() && second.execution->arrival())
            break;
    }
    require(!brake && transferred && first.execution->arrival() && second.execution->arrival()
                && first.host.snapshot().time == 2 * phaseDuration
                && second.host.snapshot().time == first.host.snapshot().time
                && first.execution->regionalResidentBytes() == 0
                && second.execution->regionalResidentBytes() == 0,
            "both regional trajectories arrive under the same clock and return their leases");
}

void boundRegionalGroup(bool withHold) {
    std::array slots{ForcePermitSlot(245), ForcePermitSlot(246), ForcePermitSlot(247)};
    ForcePermitCoordination serial(slots, 2, 1e-7, 1e-7);
    const std::size_t members = withHold ? 3 : 2;
    ForceGroup group({members, members - 1, bytes, 12});
    Fixture first(false, 1, &serial, nullptr, {1}, owner, -2, {}, true);
    Fixture second(false, 1, &serial, nullptr, {2}, {241, 1}, 0, {}, true);
    std::optional<Fixture> holding;
    if (withHold)
        holding.emplace(false,
                        1,
                        &serial,
                        nullptr,
                        MovementBody{3},
                        SourceRevision{244, 1},
                        2,
                        Vec3{},
                        true,
                        true);
    const std::array fixtures{&first, &second, withHold ? &*holding : nullptr};
    const std::array hostStorage{&first.host, &second.host, withHold ? &holding->host : nullptr};
    const auto hosts = std::span(hostStorage).first(members);
    if (withHold) {
        ForceGroup pairOnly({2, 1, bytes, 12});
        require(pairOnly.bindRegionalSlot(hosts, serial, first.physics)
                    == MovementStatus::phaseLimit,
                "the group limit refuses before changing any host");
        const std::array repeated{hosts[0], hosts[1], hosts[0]};
        require(group.bindRegionalSlot(repeated, serial, first.physics)
                        == MovementStatus::invalidInput
                    && !group.regionalSlotBound(),
                "duplicate body identities cannot detach part of the group");
        const auto dependent = first.host.snapshot();
        const auto peer = holding->host.snapshot();
        const std::array proofs{MovementPhasePeer{
            peer.body, holding->execution->executionRevision(), peer.version, 1, 1e-7}};
        const std::array peers{ForcePermitPeer{holding->host, *holding->execution, peer.source}};
        const MovementPhasePermit offered{{245, 1},
                                          {242, 1},
                                          {243, 1},
                                          dependent.body,
                                          dependent.version,
                                          dependent.time,
                                          phaseDuration,
                                          proofs};
        require(serial.offer(offered, first.host, peers, first.physics) == MovementStatus::ready,
                "retain a serial offer before the group attempts to detach");
        require(group.bindRegionalSlot(hosts.subspan(1), serial, first.physics)
                        == MovementStatus::refused
                    && !group.regionalSlotBound()
                    && slots.front().state() == CoordinationPermitState::offered
                    && serial.revoke(offered.revision) == MovementStatus::ready,
                "a retained peer alone fences the detach without changing the offered permit");
    }
    WorkBudget shortBind(members);
    require(group.bindRegionalSlot(hosts, serial, shortBind) == MovementStatus::workLimit
                && !group.regionalSlotBound(),
            "a short bind grant leaves all hosts with the serial coordinator");
    const auto bindStart = first.physics.used();
    require(group.bindRegionalSlot(hosts, serial, first.physics) == MovementStatus::ready,
            "attach the complete settled group before offering regional windows");
    const auto bindWork = first.physics.used() - bindStart;
    for (auto* fixture : std::span(fixtures).first(members))
        fixture->offerWindow();
    const auto transactionStart = first.physics.used();

    alignas(ForceHost) std::array<std::byte, bytes> scratch;
    std::array<std::optional<MovementCommand>, 3> prepared;
    std::vector<ForceGroupCommand> commands;
    commands.reserve(members);
    std::vector<NeighborObservation> neighbors;
    neighbors.reserve(members);
    const auto population = [&](std::uint64_t revision) {
        neighbors.clear();
        for (const auto& entry : commands) {
            constexpr Vec3 half{.125, .125, .125};
            const auto before = entry.command.before();
            neighbors.push_back(
                {before,
                 *Aabb::fromCorners(before.state.position - half, before.state.position + half),
                 NeighborKnowledge::linearVelocity,
                 {}});
        }
        const auto time = neighbors.front().observation.time;
        const auto built = NeighborPopulationBuilder().observations(neighbors).build(
            {{242, revision},
             {243, 1},
             time,
             time,
             Aabb::fromCorners({-32, -32, -32}, {32, 32, 32})},
            {members, members, bytes},
            first.physics,
            first.memory);
        require(bool(built.source), "capture the entire regional group");
        return AvoidancePopulation::prepare(
            built.source,
            {phaseDuration, 8, .25, .125, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
            first.physics);
    };
    std::size_t peakWindows{}, pendingWindows{};
    bool sawHold{}, transferred{};
    for (unsigned tick = 0; tick < 2 * phaseDuration / step + 2; ++tick) {
        commands.clear();
        std::size_t resident{};
        std::array<std::size_t, 3> memberBytes{};
        for (std::size_t i = 0; i < members; ++i) {
            prepared[i] = fixtures[i]->next();
            commands.push_back({*prepared[i], i, 1e-7});
            memberBytes[i] = fixtures[i]->execution->regionalResidentBytes();
            resident += memberBytes[i];
            require(prepared[i]->kind() == prepared.front()->kind(),
                    "every regional member proposes on the common slot clock");
        }
        peakWindows = std::max(peakWindows, resident);
        const bool transfer = prepared.front()->kind() == MovementCommandKind::transition;
        std::optional<AvoidancePopulation> proof;
        if (prepared.front()->kind() == MovementCommandKind::begin || transfer) {
            auto captured = population(tick + 1);
            require(captured.population.has_value(), "prepare complete group coverage");
            proof = std::move(captured.population);
        }
        if (transfer) {
            const auto unchanged = [&] {
                for (std::size_t i = 0; i < members; ++i)
                    if (!force_detail::sameObservation(fixtures[i]->host.snapshot(),
                                                       prepared[i]->before())
                        || fixtures[i]->host.latestReceipt()->sequence + 1
                               != prepared[i]->sequence()
                        || fixtures[i]->execution->regionalResidentBytes() != memberBytes[i])
                        return false;
                return true;
            };
            require(group.apply(commands, {}, first.physics, &*proof).movement
                            == MovementStatus::memoryLimit
                        && unchanged(),
                    "scratch refusal commits none of the regional commands");
            auto& last = *fixtures[members - 1];
            last.coverage.secondCurrent = false;
            require(group.apply(commands, scratch, first.physics, &*proof).movement
                            == MovementStatus::stale
                        && unchanged(),
                    "the last member's stale lease refuses the whole transfer");
            last.coverage.secondCurrent = true;
        }
        const auto applied =
            group.apply(commands, scratch, first.physics, proof ? &*proof : nullptr);
        if (applied.issue != ExecutionIssue::none)
            std::fprintf(stderr,
                         "bound regional group=%zu kind=%u issue=%u movement=%u refusal=%u\n",
                         members,
                         unsigned(prepared.front()->kind()),
                         unsigned(applied.issue),
                         unsigned(applied.movement),
                         unsigned(applied.refusal));
        require(applied.issue == ExecutionIssue::none, "publish the regional group atomically");
        if (withHold && !transferred && !transfer) {
            const auto last = holding->host.snapshot();
            require(last.state == holding->provider.anchors.front()
                        && last.time == first.host.snapshot().time,
                    "the stationary member holds its real state on the common clock");
            sawHold = sawHold || first.host.snapshot().state.velocity != Vec3{};
        }
        if (transfer) {
            auto& last = *fixtures[members - 1];
            const auto& command = *prepared[members - 1];
            pendingWindows = last.execution->regionalResidentBytes();
            require(last.execution
                                ->acknowledge({command.execution(),
                                               command.sequence(),
                                               ExecutionReceiptStatus::unknown})
                                .event
                            == ExecutionEvent::awaitingReceipt
                        && last.execution->regionalResidentBytes() == pendingWindows
                        && !last.execution->propose(last.host.snapshot(), step).command
                        && !group.releaseRegionalSlot(),
                    "an unknown receipt retains the member's outgoing window and group authority");
            std::array<MovementObservation, 3> after{};
            for (std::size_t i = 0; i < members; ++i)
                after[i] = fixtures[i]->host.snapshot();
            require(group.apply(commands, scratch, first.physics, &*proof).issue
                        == ExecutionIssue::none,
                    "the exact regional group replay is acknowledged");
            for (std::size_t i = 0; i < members; ++i)
                require(force_detail::sameObservation(fixtures[i]->host.snapshot(), after[i]),
                        "replay does not move or republish any body");
            transferred = true;
        }
        for (std::size_t i = 0; i < members; ++i) {
            auto& fixture = *fixtures[i];
            const auto& command = *prepared[i];
            const auto receipt =
                fixture.host.reconcile(command.execution(), command.sequence(), first.context);
            require(receipt.status == ExecutionReceiptStatus::applied
                        && fixture.execution->acknowledge(receipt).report.problem.issue
                               == ExecutionIssue::none,
                    "settle each applied receipt independently");
        }
        if (transfer)
            require(fixtures[members - 1]->execution->regionalResidentBytes() < pendingWindows,
                    "the outgoing lease retires only on applied settlement");
        if (first.execution->arrival())
            break;
    }
    require(transferred && (!withHold || sawHold),
            "observe the transfer and optional physical hold");
    for (auto* fixture : std::span(fixtures).first(members))
        require(fixture->execution->arrival()
                    && fixture->host.snapshot().state == fixture->provider.anchors.back()
                    && fixture->host.snapshot().time == 2 * phaseDuration
                    && !fixture->execution->regionalResidentBytes(),
                "each member arrives physically and releases its two leases");
    const auto transactionWork = first.physics.used() - transactionStart;
    require(group.releaseRegionalSlot()
                && group.bindRegionalSlot(hosts, serial, first.physics) == MovementStatus::ready
                && group.releaseRegionalSlot(),
            "release restores the original serial coordinator for every member");
    std::uint64_t navigation{};
    for (const auto* fixture : std::span(fixtures).first(members))
        navigation += fixture->navigation.used();
    std::printf(
        "bound_regional_group members=%zu peak_windows=%zu pending_member=%zu navigation=%llu bind=%llu host=%llu\n",
        members,
        peakWindows,
        pendingWindows,
        static_cast<unsigned long long>(navigation),
        static_cast<unsigned long long>(bindWork),
        static_cast<unsigned long long>(transactionWork));
}

enum class CoordinatedPassage {
    applied,
    unknown,
    revoked,
    conflict,
    stale,
    pairedRefusals,
    pairedUnknown,
    pairedDecline,
    pairedStop
};

std::uint64_t pairedFrontier(std::optional<std::uint64_t> refusalBudget = {}) {
    constexpr MovementBody peerBody{2};
    constexpr SourceRevision peerOwner{231, 1};
    std::array slots{ForcePermitSlot(232)};
    ForcePermitCoordination coordination(slots, 1, 1e-7, 1e-7);
    Fixture fixture(false, 1, &coordination);
    const auto closing = fixture.closingAdvance();
    const MovementState rest{{3, 5, 2}, {}, {}, 0};
    SceneWorld peerWorld(
        BoxBodyWorld(
            peerBody, fixture.world.revision(), {0, -8, 0}, {.125, .125, .125}, false, 0, 16),
        {});
    ForceHost peer(
        peerWorld,
        peerWorld,
        peerBody,
        rest,
        {2, 100, 20, 4, 1e-7, 1e-7, 1e-7, bytes, ForceConstraint::freeSpace, 1e-7},
        &coordination,
        nullptr,
        nullptr,
        {},
        nullptr,
        ForceRegionalSettings{
            fixture.coverage, 233, 1, 1e-7, 1e-7, ForceRegionalSettings::Mode::coordinatedRest});
    for (unsigned tick = 0; tick < (phaseDuration - step) / step; ++tick)
        peer.idleTick(step, fixture.context);
    const auto candidate = prepareMovement(*fixture.model,
                                           {rest, rest, peerBody, step},
                                           peerWorld,
                                           {bytes, 1e-7, 1e-7},
                                           fixture.navigation,
                                           fixture.memory);
    require(bool(candidate.candidate), "prepare a hold ending at the regional frontier");
    MovementExecution holding(fixture.model,
                              *candidate.candidate,
                              peerWorld,
                              {1e-7, 1e-7, 0, step, bytes},
                              peerOwner,
                              fixture.navigation,
                              fixture.memory);
    const auto begin = holding.propose(peer.snapshot(), step);
    require(begin.command
                && holding.acknowledge(peer.submit(*begin.command, fixture.context)).event
                       == ExecutionEvent::began,
            "begin the frontier hold at the observed common clock");
    const auto hold = holding.propose(peer.snapshot(), step);
    require(bool(hold.command), "the holding authority proposes its final advance");
    alignas(ForceHost) std::array<std::byte, ForceGroup::regionalPairStagingBytes()> scratch;
    if (refusalBudget) {
        const auto commands = fixture.host.appliedCommands;
        const auto steps = fixture.host.physicsSteps;
        WorkBudget limited(*refusalBudget);
        const auto refused = ForceGroup::advanceRegionalPair(
            peer, *hold.command, fixture.host, closing, scratch, limited);
        require(refused.movement == MovementStatus::workLimit && limited.exhausted()
                    && limited.used() == *refusalBudget
                    && force_detail::sameObservation(peer.snapshot(), hold.command->before())
                    && force_detail::sameObservation(fixture.host.snapshot(), closing.before())
                    && fixture.host.appliedCommands == commands
                    && fixture.host.physicsSteps == steps
                    && fixture.host.latestReceipt()->sequence + 1 == closing.sequence(),
                "late rejection keeps the staged brake, frontier and receipts private");
    }
    const auto workBefore = fixture.physics.used();
    require(ForceGroup::advanceRegionalPair(
                peer, *hold.command, fixture.host, closing, scratch, fixture.physics)
                    .issue
                == ExecutionIssue::none,
            "publish the original frontier command after the rejected preparation");
    const auto used = fixture.physics.used() - workBefore;
    require(fixture.execution
                        ->acknowledge(
                            fixture.host.reconcile(owner, closing.sequence(), fixture.context))
                        .event
                    == ExecutionEvent::advanced
                && holding.acknowledge(
                              peer.reconcile(peerOwner, hold.command->sequence(), fixture.context))
                           .event
                       == ExecutionEvent::completed
                && fixture.host.snapshot().time == peer.snapshot().time
                && fixture.host.snapshot().state == fixture.provider.anchors[1],
            "publish the resting frontier and final hold at the same clock");
    require(fixture.host.revokeRegionalContinuation(firstPermit),
            "the original regional offer still belongs to the actual frontier");
    fixture.execution->requestInterruption();
    fixture.stop();
    require(!peer.snapshot().owner && fixture.execution->regionalResidentBytes() == 0,
            "the real frontier brake settles and releases both window leases");
    std::printf("force-regional-paired-frontier step=%llu staged_bytes=%zu\n",
                static_cast<unsigned long long>(used),
                scratch.size());
    return used;
}

void coordinatedPassage(CoordinatedPassage scenario) {
    constexpr MovementBody peerBody{2};
    constexpr SourceRevision peerOwner{221, 1}, proofRevision{222, 1}, populationRevision{223, 1},
        frame{224, 1};
    constexpr Vec3 half{.125, .125, .125};
    std::array slots{ForcePermitSlot(proofRevision.identity)};
    ForcePermitCoordination coordination(slots, 1, 1e-7, 1e-7);
    Fixture fixture(false, 1, &coordination);
    const bool paired = scenario == CoordinatedPassage::pairedRefusals
                        || scenario == CoordinatedPassage::pairedUnknown
                        || scenario == CoordinatedPassage::pairedDecline
                        || scenario == CoordinatedPassage::pairedStop;
    const MovementState peerSpawn{
        {3, 5, scenario == CoordinatedPassage::conflict ? 0. : 2.}, {}, {}, 0};
    SceneWorld peerWorld(
        BoxBodyWorld(peerBody, fixture.world.revision(), {0, -8, 0}, half, false, 0, 16), {});
    ForceHost peer(peerWorld,
                   peerWorld,
                   peerBody,
                   peerSpawn,
                   {2, 100, 20, 4, 1e-7, 1e-7, 1e-7, bytes, ForceConstraint::freeSpace, 1e-7},
                   &coordination,
                   nullptr,
                   nullptr,
                   {},
                   nullptr,
                   ForceRegionalSettings{fixture.coverage,
                                         firstPermit.identity,
                                         1,
                                         1e-7,
                                         1e-7,
                                         ForceRegionalSettings::Mode::coordinatedRest});
    const auto frontier = fixture.submit(fixture.closingAdvance());
    require(frontier.status == ExecutionReceiptStatus::applied
                && fixture.host.snapshot().state == fixture.provider.anchors[1],
            "the dependent reaches the exact resting frontier under forces");
    const bool braking = scenario == CoordinatedPassage::pairedStop;
    const auto idleDuration = braking ? phaseDuration - step : phaseDuration;
    for (unsigned tick = 0; tick < idleDuration / step; ++tick)
        peer.idleTick(step, fixture.context);
    const auto before = fixture.host.snapshot();
    const auto holdDuration = paired && !braking ? phaseDuration : 2 * phaseDuration;
    const auto prepared = prepareMovement(*fixture.model,
                                          {peerSpawn, peerSpawn, peerBody, holdDuration},
                                          peerWorld,
                                          {bytes, 1e-7, 1e-7},
                                          fixture.navigation,
                                          fixture.memory);
    require(prepared.candidate.has_value(), "prepare the actual force hold of the peer");
    MovementExecution holding(fixture.model,
                              *prepared.candidate,
                              peerWorld,
                              {1e-7, 1e-7, 0, step, bytes},
                              peerOwner,
                              fixture.navigation,
                              fixture.memory);
    const auto nextPeer = [&] {
        auto command = holding.propose(peer.snapshot(), step);
        require(bool(command.command), "the same peer authority proposes a hold command");
        const auto applied = peer.submit(*command.command, fixture.context);
        require(applied.status == ExecutionReceiptStatus::applied
                    && applied.problem.issue == ExecutionIssue::none
                    && peer.snapshot().state == peerSpawn,
                "the actual force integrator keeps the peer stationary");
        holding.acknowledge(applied);
    };
    const auto finishPeer = [&] {
        for (unsigned tick = 0; tick < 2 * phaseDuration / step && !holding.arrival(); ++tick)
            nextPeer();
        require(holding.arrival() && !peer.snapshot().owner,
                "hold ends with its own confirmed receipt");
    };
    nextPeer();
    if (braking)
        nextPeer();
    require(peer.snapshot().time == before.time && peer.snapshot().state == peerSpawn,
            "peer holds physically until the regional frontier");
    const auto held = holding.engagement();
    require(held.has_value(), "the peer hold has a confirmed engagement");
    const auto makeNeighbor = [&](const MovementObservation& observation) {
        const auto center = observation.state.position;
        return NeighborObservation{observation,
                                   *Aabb::fromCorners(center - half, center + half),
                                   NeighborKnowledge::linearVelocity,
                                   {}};
    };
    const auto populationAt = [&](SourceRevision revision,
                                  const MovementObservation& mover,
                                  const MovementObservation& waiting) {
        const std::array observations{makeNeighbor(mover), makeNeighbor(waiting)};
        const auto source = NeighborPopulationBuilder()
                                .observations(observations)
                                .build({revision,
                                        frame,
                                        mover.time,
                                        mover.time,
                                        Aabb::fromCorners({-32, -32, -32}, {32, 32, 32})},
                                       {2, 2, bytes},
                                       fixture.physics,
                                       fixture.memory);
        require(source.status == NeighborStatus::ready,
                "snapshot includes both complete body envelopes");
        return AvoidancePopulation::prepare(
            source.source,
            {phaseDuration, 8, .25, .125, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
            fixture.physics);
    };
    const auto population = populationAt(populationRevision, before, peer.snapshot());
    require(population.population.has_value(), "bounded volume snapshot");
    const auto peerObserved = peer.snapshot();
    const std::array proofs{MovementPhasePeer{
        peerBody, peerOwner, peerObserved.version, held->receiptSequence(), 1e-7}};
    const std::array peers{ForcePermitPeer{peer, holding, peerObserved.source}};
    const MovementPhasePermit permit{proofRevision,
                                     populationRevision,
                                     frame,
                                     body,
                                     before.version,
                                     before.time,
                                     phaseDuration,
                                     proofs};
    const ForceRegionalPeerProof proof{*population.population, {2, 1, bytes, 12}, 1e-7};
    require(coordination.offer(permit, fixture.host, peers, fixture.physics, &proof)
                == MovementStatus::ready,
            "offer one coordinated proof over the complete synchronized snapshot");
    auto proposed = fixture.execution->proposeCoordinatedRegionalContinuation(before, permit);
    require(proposed.command && proposed.command->regionalContinuation() == firstPermit
                && proposed.command->coordination() == proofRevision,
            "same kernel authority issues a transfer with both permits");
    const auto resident = fixture.execution->regionalResidentBytes();
    if (scenario == CoordinatedPassage::revoked)
        require(coordination.revoke(proofRevision) == MovementStatus::ready,
                "withdraw the coordination offer after preparation");
    if (scenario == CoordinatedPassage::stale)
        fixture.coverage.secondCurrent = false;
    const auto submissionStart = fixture.physics.used();
    const auto receipt = fixture.host.submit(*proposed.command, fixture.context);
    const auto submitWork = fixture.physics.used() - submissionStart;
    if (scenario == CoordinatedPassage::revoked || scenario == CoordinatedPassage::conflict
        || scenario == CoordinatedPassage::stale) {
        require(receipt.status == ExecutionReceiptStatus::declined
                    && fixture.execution->acknowledge(receipt).event == ExecutionEvent::declined
                    && fixture.host.snapshot().state == before.state
                    && fixture.host.snapshot().version == before.version
                    && fixture.execution->regionalResidentBytes() == resident
                    && !coordination.protectUntil(peer.snapshot()),
                "declined transfer neither moves the body nor commits peer protection");
        if (scenario == CoordinatedPassage::conflict)
            require(receipt.problem.movement == MovementStatus::refused
                        || (receipt.problem.movement == MovementStatus::unsupported
                            && receipt.problem.refusal == MovementRefusal::coverage),
                    "continuous force trace refuses the occupied passage");
        if (slots.front().state() == CoordinationPermitState::offered)
            require(coordination.revoke(proofRevision) == MovementStatus::ready,
                    "discard only the uncommitted offer");
        const auto stop = fixture.next();
        require(stop.kind() == MovementCommandKind::interrupt
                    && fixture.submit(stop).status == ExecutionReceiptStatus::unknown,
                "old authority settles the regional rest fallback");
        fixture.host.safetyTick(step, fixture.context);
        fixture.execution->acknowledge(
            fixture.host.reconcile(owner, stop.sequence(), fixture.context));
        require(fixture.execution->stopped() && fixture.host.snapshot().state == before.state
                    && !fixture.host.snapshot().owner
                    && fixture.execution->regionalResidentBytes() == 0,
                "confirmed physical rest releases both windows after refusal");
        finishPeer();
        return;
    }
    require(receipt.status == ExecutionReceiptStatus::applied
                && receipt.coordination == proofRevision && receipt.regionalRevision == secondWindow
                && receipt.regionalContinuation == firstPermit
                && coordination.protectUntil(peer.snapshot()) == before.time + phaseDuration,
            "one applied force receipt commits both proofs and protects the peer");
    if (scenario == CoordinatedPassage::unknown) {
        const ExecutionReceipt unknown{owner, receipt.sequence, ExecutionReceiptStatus::unknown};
        require(fixture.execution->acknowledge(unknown).event == ExecutionEvent::awaitingReceipt
                    && fixture.execution->regionalResidentBytes() == resident
                    && !fixture.execution->propose(fixture.host.snapshot(), step).command
                    && coordination.protectUntil(peer.snapshot()) && !peer.canPublishScene(),
                "unknown outcome retains windows and committed peer hold");
    }
    const auto settled = fixture.host.reconcile(owner, receipt.sequence, fixture.context);
    require(fixture.execution->acknowledge(settled).event == ExecutionEvent::began
                && fixture.execution->regionalResidentBytes() < resident,
            "reconcile actual cached outcome before retiring outgoing window");
    alignas(ForceHost) std::array<std::byte, ForceGroup::regionalPairStagingBytes()> scratch;
    std::uint64_t pairedWork{};
    for (unsigned tick = 0; tick < phaseDuration / step; ++tick) {
        if (paired) {
            const auto advance = fixture.next();
            const auto hold = holding.propose(peer.snapshot(), step);
            require(hold.command && advance.coordination() == proofRevision,
                    "prepare the two owned advance commands");
            const auto apply = [&](std::span<std::byte> storage, WorkBudget& work) {
                return ForceGroup::advanceRegionalPair(
                    peer, *hold.command, fixture.host, advance, storage, work);
            };
            const auto unchanged = [&] {
                require(
                    force_detail::sameObservation(peer.snapshot(), hold.command->before())
                        && force_detail::sameObservation(fixture.host.snapshot(), advance.before())
                        && peer.latestReceipt()->sequence + 1 == hold.command->sequence()
                        && fixture.host.latestReceipt()->sequence + 1 == advance.sequence()
                        && slots.front().state() == CoordinationPermitState::committed,
                    "refused pair keeps both observations, receipts and peer protection");
            };
            if ((scenario == CoordinatedPassage::pairedDecline
                 || scenario == CoordinatedPassage::pairedStop)
                && tick == 1) {
                require(advance.before().state.velocity != Vec3{},
                        "the refused step follows a confirmed moving step");
                WorkBudget exhausted(0);
                const auto problem = apply(scratch, exhausted);
                require(problem.movement == MovementStatus::workLimit && exhausted.exhausted(),
                        "exhaust the nominal grant without applying the next step");
                unchanged();
                const auto decline = [&](WorkBudget& work) {
                    return ForceGroup::declineRegionalPair(
                        peer, *hold.command, fixture.host, advance, problem, work);
                };
                WorkBudget insufficient(1);
                require(!decline(insufficient), "one credit cannot consume either command");
                unchanged();
                WorkBudget reserved(2);
                const auto refused = decline(reserved);
                require(
                    refused && reserved.used() == 2
                        && (*refused)[0].status == ExecutionReceiptStatus::declined
                        && (*refused)[1].status == ExecutionReceiptStatus::declined
                        && force_detail::sameObservation(peer.snapshot(), hold.command->before())
                        && force_detail::sameObservation(fixture.host.snapshot(), advance.before())
                        && coordination.protectUntil(peer.snapshot())
                        && fixture.execution->regionalResidentBytes() > 0,
                    "settle both sequences while retaining the observations and protections");
                WorkBudget repeated(2);
                const auto replay = decline(repeated);
                require(replay && (*replay)[1].sequence == advance.sequence()
                            && (*replay)[1].problem.movement == problem.movement,
                        "repeated settlement returns the original cached decline");
                require(
                    holding.acknowledge((*refused)[0]).event == ExecutionEvent::declined
                        && fixture.execution
                                   ->acknowledge(
                                       {owner, advance.sequence(), ExecutionReceiptStatus::unknown})
                                   .event
                               == ExecutionEvent::awaitingReceipt
                        && !fixture.execution->propose(fixture.host.snapshot(), step).command,
                    "a missing decline receipt blocks the interruption until reconciliation");
                const auto cached =
                    fixture.host.reconcile(owner, advance.sequence(), fixture.context);
                require(fixture.execution->acknowledge(cached).event == ExecutionEvent::declined,
                        "reconcile the actual decline under the same movement owner");
                const auto peerStop = holding.propose(peer.snapshot(), step);
                const auto movingStop = fixture.execution->propose(fixture.host.snapshot(), step);
                require(peerStop.command && movingStop.command
                            && peerStop.command->kind() == MovementCommandKind::interrupt
                            && movingStop.command->kind() == MovementCommandKind::interrupt
                            && peerStop.command->sequence() == hold.command->sequence() + 1
                            && movingStop.command->sequence() == advance.sequence() + 1
                            && movingStop.command->coordination() == proofRevision,
                        "both owners can issue the next ordered interruption");
                if (braking) {
                    require(peerStop.command->begin() != movingStop.command->begin(),
                            "the common stop starts at distinct local phase clocks");
                    const auto movingBefore = fixture.host.snapshot();
                    const auto heldBefore = peer.snapshot();
                    const auto current =
                        populationAt({populationRevision.identity, 2}, movingBefore, heldBefore);
                    require(bool(current.population),
                            "prepare a fresh population at the stop clock");
                    alignas(ForceHost) std::array<std::byte, 8192> stopScratch;
                    WorkBudget fallback(5000);
                    const auto stop = [&](const AvoidancePopulation& source) {
                        return ForceGroup::stopRegionalPair(peer,
                                                            *peerStop.command,
                                                            fixture.host,
                                                            *movingStop.command,
                                                            coordination,
                                                            source,
                                                            step,
                                                            stopScratch,
                                                            fallback);
                    };
                    const auto stillOwned = [&] {
                        require(force_detail::sameObservation(fixture.host.snapshot(), movingBefore)
                                    && force_detail::sameObservation(peer.snapshot(), heldBefore)
                                    && coordination.protectUntil(peer.snapshot())
                                    && fixture.host.latestReceipt()->sequence == advance.sequence()
                                    && peer.latestReceipt()->sequence == hold.command->sequence(),
                                "refused braking retains both poses, receipts and protection");
                    };
                    require(stop(*population.population).movement == MovementStatus::stale,
                            "the snapshot from admission is stale at the stop clock");
                    stillOwned();
                    fixture.world.physics.obstacles.push_back(makeNeighbor(movingBefore).envelope);
                    const auto blocked = stop(*current.population);
                    require(blocked.movement == MovementStatus::refused
                                && blocked.refusal == MovementRefusal::collision,
                            "refuse a braking sweep covered by a new obstacle");
                    stillOwned();
                    fixture.world.physics.obstacles.clear();
                    const auto workBefore = fallback.used();
                    require(stop(*current.population).issue == ExecutionIssue::none,
                            "apply the proved braking and hold as one physical step");
                    const auto stopWork = fallback.used() - workBefore;
                    const auto movingAfter = fixture.host.snapshot();
                    const auto heldAfter = peer.snapshot();
                    require(movingAfter.time == heldAfter.time
                                && movingAfter.time == movingBefore.time + step
                                && !movingAfter.owner && !heldAfter.owner
                                && movingAfter.state.velocity == Vec3{}
                                && movingAfter.state.position.x > movingBefore.state.position.x
                                && movingAfter.state.position
                                       != fixture.provider.anchors.back().position
                                && heldAfter.state == heldBefore.state,
                            "confirm finite braking displacement and a stationary peer");
                    require(fixture.execution
                                        ->acknowledge({owner,
                                                       movingStop.command->sequence(),
                                                       ExecutionReceiptStatus::unknown})
                                        .event
                                    == ExecutionEvent::awaitingReceipt
                                && fixture.execution->regionalResidentBytes() > 0
                                && coordination.protectUntil(heldAfter)
                                && !fixture.host.canPublishScene() && !peer.canPublishScene()
                                && !coordination.settleRegionalStop(
                                    *movingStop.command, *fixture.execution, fixture.physics),
                            "an unknown stop keeps the regional lease and the protection");
                    const auto stoppedPeer =
                        peer.reconcile(peerOwner, peerStop.command->sequence(), fixture.context);
                    const auto stoppedMover = fixture.host.reconcile(
                        owner, movingStop.command->sequence(), fixture.context);
                    require(holding.acknowledge(stoppedPeer).event == ExecutionEvent::interrupted
                                && fixture.execution->acknowledge(stoppedMover).event
                                       == ExecutionEvent::interrupted
                                && fixture.execution->regionalResidentBytes() == 0
                                && coordination.settleRegionalStop(
                                    *movingStop.command, *fixture.execution, fixture.physics)
                                && fixture.host.canPublishScene() && peer.canPublishScene()
                                && slots.front().state() == CoordinationPermitState::idle,
                            "confirm both stopped authorities using their actual cached receipts");
                    require(
                        stop(*current.population).issue == ExecutionIssue::staleObservation
                            && force_detail::sameObservation(fixture.host.snapshot(), movingAfter)
                            && force_detail::sameObservation(peer.snapshot(), heldAfter),
                        "a stop replay cannot apply another effect");
                    std::printf("force-regional-paired-stop work=%llu scratch_cap=%zu\n",
                                static_cast<unsigned long long>(stopWork),
                                stopScratch.size());
                }
                return;
            }
            if (scenario == CoordinatedPassage::pairedRefusals && advance.final()) {
                require(hold.command->final(), "the staged peer will release at this boundary");
                require(
                    apply(std::span(scratch).first(scratch.size() - 1), fixture.physics).movement
                        == MovementStatus::memoryLimit,
                    "refuse the pair when staging exceeds the scratch cap");
                unchanged();
                WorkBudget shortWork(pairedWork - 1);
                require(apply(scratch, shortWork).movement == MovementStatus::workLimit
                            && shortWork.exhausted() && shortWork.used() == pairedWork - 1,
                        "late exhaustion leaves a fully prepared peer unpublished");
                unchanged();
                fixture.coverage.secondCurrent = false;
                require(apply(scratch, fixture.physics).movement == MovementStatus::stale,
                        "withdraw only the mover's active regional coverage");
                unchanged();
                fixture.coverage.secondCurrent = true;
                const auto target = fixture.provider.anchors.back().position;
                constexpr Vec3 size{.2, .2, .2};
                fixture.world.physics.obstacles.push_back(
                    *Aabb::fromCorners(target - size, target + size));
                const auto blocked = apply(scratch, fixture.physics);
                require(blocked.movement == MovementStatus::refused
                            && blocked.refusal == MovementRefusal::collision,
                        "late geometry refusal occurs after the peer has prepared its release");
                unchanged();
                fixture.world.physics.obstacles.clear();
            }
            const auto workBefore = fixture.physics.used();
            require(apply(scratch, fixture.physics).issue == ExecutionIssue::none,
                    "publish both advances from the unchanged host observations");
            pairedWork = fixture.physics.used() - workBefore;
            const auto at = fixture.host.snapshot().time;
            require(at == peer.snapshot().time && at > advance.before().time,
                    "the two applied receipts publish the same forward clock");
            if (scenario == CoordinatedPassage::pairedDecline) {
                WorkBudget reserved(2);
                require(!ForceGroup::declineRegionalPair(peer,
                                                         *hold.command,
                                                         fixture.host,
                                                         advance,
                                                         {ExecutionIssue::declined},
                                                         reserved)
                            && peer.latestReceipt()->status == ExecutionReceiptStatus::applied
                            && fixture.host.latestReceipt()->status
                                   == ExecutionReceiptStatus::applied,
                        "a decline cannot overwrite either applied receipt");
            }
            const auto peerReceipt =
                peer.reconcile(peerOwner, hold.command->sequence(), fixture.context);
            holding.acknowledge(peerReceipt);
            if (scenario == CoordinatedPassage::pairedUnknown && tick == 0) {
                const auto commands = fixture.host.appliedCommands;
                const auto steps = fixture.host.physicsSteps;
                require(
                    fixture.execution
                                ->acknowledge(
                                    {owner, advance.sequence(), ExecutionReceiptStatus::unknown})
                                .event
                            == ExecutionEvent::awaitingReceipt
                        && !fixture.execution->propose(fixture.host.snapshot(), step).command
                        && slots.front().state() == CoordinationPermitState::committed
                        && fixture.execution->regionalResidentBytes() > 0,
                    "an unknown paired receipt prevents another advance from this authority");
                require(apply(scratch, fixture.physics).issue == ExecutionIssue::staleObservation
                            && fixture.host.appliedCommands == commands
                            && fixture.host.physicsSteps == steps && peer.snapshot().time == at
                            && fixture.host.snapshot().time == at,
                        "a replay cannot replace the cached receipts or publish another effect");
            }
            const auto actual = fixture.host.reconcile(owner, advance.sequence(), fixture.context);
            require(fixture.execution->acknowledge(actual).event
                        == (advance.final() ? ExecutionEvent::completed : ExecutionEvent::advanced),
                    "settle the original receipt under the existing owner");
            continue;
        }
        nextPeer();
        const auto advance = fixture.next();
        if (scenario == CoordinatedPassage::unknown && tick == 0) {
            constexpr Vec3 disturbance{0, .25, 0};
            peer.impulse(disturbance);
            const auto unsafe = coordination.advance(
                advance, fixture.host.snapshot(), peer.snapshot().time, fixture.context);
            require(unsafe.issue == ExecutionIssue::deviation,
                    "a synchronized clock cannot hide a changed hold state");
            peer.impulse(disturbance * -1);
        }
        require(advance.coordination() == proofRevision
                    && fixture.submit(advance).status == ExecutionReceiptStatus::applied,
                "apply dependent and hold ticks with the same coordinated permit");
    }
    require(fixture.execution->arrival()
                && fixture.host.snapshot().state == fixture.provider.anchors.back()
                && fixture.host.snapshot().time == peer.snapshot().time
                && fixture.execution->regionalResidentBytes() == 0
                && slots.front().state() == CoordinationPermitState::idle
                && !coordination.protectUntil(peer.snapshot()),
            "observed arrival settles both authorities' shared passage protection");
    finishPeer();
    if (paired)
        std::printf("force-regional-pair last_step=%llu staged_bytes=%zu\n",
                    static_cast<unsigned long long>(pairedWork),
                    scratch.size());
    std::printf("force-regional-coordinated navigation=%llu host=%llu submit=%llu windows=%zu\n",
                static_cast<unsigned long long>(fixture.navigation.used()),
                static_cast<unsigned long long>(fixture.physics.used()),
                static_cast<unsigned long long>(submitWork),
                resident);
}

void serializedPassage(rgn::studio::RegionalPassageDelivery delivery,
                       bool reverse = false,
                       bool quota = false) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    const PreviewScene scene(regionalPassagePreview(), {ground, volume}, {1, 1}, memory);
    auto demo = regionalPassageSettings();
    auto coordination = defaultCoordinationSettings();
    coordination.population.horizon = demo.phaseDuration;
    if (reverse)
        std::swap(demo.lanes[0], demo.lanes[1]);
    if (quota)
        demo.maximumJointBytes = 600; // Enough for one full route, short of the pair.
    RegionalPassage passage(scene, demo, coordination, delivery, memory);
    bool sawUnknown = false;
    for (std::size_t frame = 0; frame < 256; ++frame) {
        passage.frame(demo.physicalStep);
        const auto report = passage.passageReport();
        if (report.phase == JourneyPhase::failed && !quota)
            std::fprintf(stderr,
                         "passage issue=%u movement=%u refusal=%u clocks=%g,%g transfers=%zu\n",
                         static_cast<unsigned>(report.problem.issue),
                         static_cast<unsigned>(report.problem.movement),
                         static_cast<unsigned>(report.problem.refusal),
                         report.observations[0].time,
                         report.observations[1].time,
                         report.transfers);
        require(report.residentBytes <= demo.maximumJointBytes
                    && report.observations[0].time == report.observations[1].time,
                "the pair shares the regional cap and physical clock");
        if (report.lastTransfer == ExecutionReceiptStatus::unknown) {
            require(report.unknownReceipts == 1 && report.transfers == 0
                        && report.residentBytes == report.peakResidentBytes
                        && report.observations[0].owner && report.observations[1].owner
                        && report.observations[0].time == demo.phaseDuration,
                    "unresolved transfer retains all windows and both owners");
            sawUnknown = true;
        }
        if (report.phase == JourneyPhase::arrived || report.phase == JourneyPhase::stopped
            || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = passage.passageReport();
    if (report.phase == JourneyPhase::failed && !quota)
        std::fprintf(stderr,
                     "passage phase=%u issue=%u movement=%u time=%g transfers=%zu\n",
                     static_cast<unsigned>(report.phase),
                     static_cast<unsigned>(report.problem.issue),
                     static_cast<unsigned>(report.problem.movement),
                     report.observations[0].time,
                     report.transfers);
    require(!report.observations[0].owner && !report.observations[1].owner
                && report.residentBytes == 0,
            "settled passage leaves no live owner or regional lease");
    if (quota) {
        require(report.phase == JourneyPhase::failed
                    && report.problem.movement == MovementStatus::memoryLimit
                    && report.peakResidentBytes > 0 && report.observations[0].time == 0,
                "joint memory limit releases the staged prefix before physical effects");
        return;
    }
    const std::size_t first = reverse ? 0 : 1, second = 1 - first;
    require(report.order[0] == first && report.order[1] == second,
            "the calendar selects the viable geometric order independent of body identity");
    if (delivery == RegionalPassageDelivery::revokeBeforeTransfer) {
        require(report.phase == JourneyPhase::stopped && report.transfers == 0
                    && report.lastTransfer == ExecutionReceiptStatus::declined
                    && report.observations[first].state.position == demo.lanes[first].frontier
                    && report.observations[second].state.position == demo.lanes[second].spawn
                    && !report.arrivals[first] && !report.arrivals[second],
                "revocation settles the mover at its frontier and releases the unmoved peer");
    } else {
        require(report.phase == JourneyPhase::arrived && report.transfers == 2
                    && report.arrivals[first] == 2 * demo.phaseDuration
                    && report.arrivals[second] == 4 * demo.phaseDuration
                    && report.observations[first].state.position == demo.lanes[first].goal
                    && report.observations[second].state.position == demo.lanes[second].goal
                    && sawUnknown == (delivery == RegionalPassageDelivery::unknownOnce),
                "both real force arrivals follow the validated order and receipt discipline");
    }
    std::printf("force-passage first=%zu transfers=%zu unknown=%zu nav=%llu host=%llu peak=%zu\n",
                first,
                report.transfers,
                report.unknownReceipts,
                static_cast<unsigned long long>(report.navigationWork),
                static_cast<unsigned long long>(report.physicalWork),
                report.peakResidentBytes);
}

void passageFallback(bool blocked) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    const PreviewScene scene(regionalPassagePreview(), {ground, volume}, {1, 1}, memory);
    auto demo = regionalPassageSettings();
    if (blocked)
        demo.fallbackWork = 5; // Two reads, two slot checks and one terminal check.
    auto coordination = defaultCoordinationSettings();
    coordination.population.horizon = demo.phaseDuration;
    RegionalPassage passage(
        scene, demo, coordination, RegionalPassageDelivery::exhaustDuringPassage, memory);
    std::optional<RegionalPassageReport> moving, awaiting;
    for (std::size_t frame = 0; frame < 144; ++frame) {
        passage.frame(demo.physicalStep);
        const auto report = passage.passageReport();
        require(report.observations[0].time == report.observations[1].time,
                "both agents keep one clock through refusal and fallback");
        if (report.phase == JourneyPhase::executing && report.transfers == 1
            && report.observations[1].state.velocity != Vec3{})
            moving = report;
        if (report.lastStop == ExecutionReceiptStatus::unknown) {
            require(report.phase == JourneyPhase::stopping && report.protectedHold
                        && report.residentBytes > 0 && report.detailBytes > 0
                        && !passage.finished(),
                    "unconfirmed stop leaves the protection and leases in place");
            awaiting = report;
        }
        if (report.phase == JourneyPhase::stopped || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = passage.passageReport();
    require(moving && report.transfers == 1 && !report.arrivals[0] && !report.arrivals[1],
            "a moving refusal cannot report an arrival");
    if (blocked) {
        require(
            report.phase == JourneyPhase::failed
                && report.problem.movement == MovementStatus::workLimit
                && report.lastStop == ExecutionReceiptStatus::declined && report.protectedHold
                && report.residentBytes == moving->residentBytes
                && report.detailBytes == moving->detailBytes && report.detailBytes > 0
                && report.regionalBytes == moving->regionalBytes
                && force_detail::sameObservation(report.observations[0], moving->observations[0])
                && force_detail::sameObservation(report.observations[1], moving->observations[1]),
            "a refused fallback keeps the last moving observations and both owners");
        return;
    }
    require(awaiting && passage.finished() && report.phase == JourneyPhase::stopped
                && report.lastStop == ExecutionReceiptStatus::applied && !report.protectedHold
                && report.residentBytes == 0 && report.detailBytes == 0 && report.regionalBytes == 0
                && report.fallbackWork <= demo.fallbackWork
                && report.observations[0].state == moving->observations[0].state
                && report.observations[1].state.velocity == Vec3{}
                && report.observations[1].state.position != moving->observations[1].state.position
                && report.observations[1].time == awaiting->observations[1].time
                && report.observations[1].time
                       == moving->observations[1].time + demo.maximumBrakeDuration,
            "reconcile the bounded fallback without replay and release both routes");
    std::printf("force-passage-fallback work=%llu clock=%.17g\n",
                static_cast<unsigned long long>(report.fallbackWork),
                report.observations[1].time);
}

struct CourseMetrics {
    std::size_t windows, summary, scratch;
    std::uint64_t navigation, physical;
    std::size_t detail, combined, builds, hits;
    std::uint64_t detailWork;
    std::size_t indexBytes, peakIndexBytes;
    std::uint64_t indexWork;
};

CourseMetrics regionalCourse(std::size_t passages,
                             rgn::studio::RegionalPassageDelivery delivery,
                             bool quota = false,
                             std::size_t distantObstacles = 0,
                             std::optional<std::size_t> indexQuota = {},
                             rgn::studio::SceneDomain domain = rgn::studio::SceneDomain::volume) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = regionalPassageSettings();
    demo.lanes = {RegionalPassageLane{{2, 4, 3}, {4, 4, 3}, {10, 4, 8}},
                  RegionalPassageLane{{2, 4, 8}, {4, 4, 8}, {10, 4, 3}}};
    demo.passages = passages;
    demo.passageStride = {8, 0, 0};
    demo.faultPassage = 1;
    demo.regionBounds = *Aabb::fromCorners({0, 2, 0}, {12, 6, 13});
    if (quota)
        demo.maximumJointBytes = 600; // Holds one route, below the pair's required windows.
    if (indexQuota)
        demo.maximumIndexBytes = *indexQuota;
    auto definition = regionalPassagePreview();
    constexpr std::size_t obstaclesPerRow = 8;
    const auto farEdge =
        distantObstacles == 0 ? 13. : 17. + static_cast<double>(distantObstacles / obstaclesPerRow);
    definition.localBounds =
        *Aabb::fromCorners({0, 2, 0}, {5 + demo.passageStride.x * passages, 6, farEdge});
    definition.obstacles.clear();
    definition.obstacles.reserve(passages + 1 + distantObstacles);
    // Include the far boundary's closed solid as well: the short and long
    // corpora then classify identical local geometry at every tile seam.
    for (std::size_t passage = 0; passage <= passages; ++passage) {
        const auto offset = demo.passageStride * static_cast<double>(passage);
        definition.obstacles.push_back(
            *Aabb::fromCorners(Vec3{4, 2.25, 6} + offset, Vec3{4.75, 3, 7} + offset));
    }
    for (std::size_t index = 0; index < distantObstacles; ++index) {
        const Vec3 lower{static_cast<double>(index % obstaclesPerRow),
                         3.75,
                         16. + static_cast<double>(index / obstaclesPerRow)};
        definition.obstacles.push_back(*Aabb::fromCorners(lower, lower + Vec3{.25, .5, .25}));
    }
    if (domain == SceneDomain::ground) {
        demo = regionalPassageSettings(domain);
        demo.passages = passages;
        if (quota)
            demo.maximumDetailBytes = 1;
        definition = groundRegionalPassagePreview(demo);
    }
    definition.spawn = demo.lanes.front().spawn;
    definition.goal = demo.lanes.front().goal;
    const PreviewScene scene(
        std::move(definition), {ground, volume}, {1, 1}, memory, PreviewNavigation::regional);
    require(!scene.ground().mesh && !scene.volume().volume,
            "the course never prebuilds whole-scene navigation");
    auto coordination = defaultCoordinationSettings();
    coordination.population.horizon = demo.phaseDuration;
    RegionalPassage course(scene, demo, coordination, delivery, memory);
    bool pending = false, yieldedPlanning = false;
    const auto frameLimit = 4 * demo.phaseDuration * passages / demo.physicalStep + 16 * passages;
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = course.passageReport();
        course.frame(demo.physicalStep);
        const auto report = course.passageReport();
        if (report.phase == JourneyPhase::planning) {
            require(!report.observations[0].owner && !report.observations[1].owner
                        && (before.phase != JourneyPhase::planning
                            || (report.observations[0].time == before.observations[0].time
                                && report.transfers == before.transfers)),
                    "a yielded planning slice keeps both bodies unowned at the settled prefix");
            yieldedPlanning = true;
        }
        require(report.observations[0].time == report.observations[1].time
                    && report.residentBytes <= demo.maximumJointBytes
                    && report.detailBytes <= demo.maximumDetailBytes
                    && report.indexBytes <= demo.maximumIndexBytes
                    && report.peakIndexBytes <= demo.maximumIndexBytes
                    && report.regionalBytes <= demo.maximumRegionalBytes
                    && report.regionalBytes >= report.residentBytes + report.detailBytes,
                "bounded passage windows and one clock throughout the course");
        if (domain == SceneDomain::ground) {
            std::array<std::optional<Aabb>, 2> bodies;
            for (std::size_t member = 0; member < bodies.size(); ++member) {
                const auto& observed = report.observations[member];
                require(observed.state.support && observed.state.support->value == 1
                            && observed.state.position.y == 0 && observed.state.velocity.y == 0,
                        "every published Ground observation retains physical support");
                const auto& envelope = scene.definition().body.envelope();
                bodies[member] = Aabb::fromCorners(observed.state.position + envelope.minimum(),
                                                   observed.state.position + envelope.maximum());
            }
            require(bodies[0] && bodies[1] && !bodies[0]->overlaps(*bodies[1]),
                    "observed Ground body envelopes remain separated");
        }
        if (report.lastTransfer == ExecutionReceiptStatus::unknown) {
            require(report.completedPassages == demo.faultPassage && report.protectedHold
                        && report.residentBytes == report.peakResidentBytes && !course.finished()
                        && report.detailBytes > 0 && report.detailBytes == before.detailBytes
                        && report.regionalBytes == before.regionalBytes
                        && report.detailBuilds == before.detailBuilds,
                    "a later unknown transfer retains the new windows and the confirmed prefix");
            pending = true;
        }
        if (course.finished() || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = course.passageReport();
    if (indexQuota) {
        require(report.phase == JourneyPhase::failed
                    && report.problem.movement == MovementStatus::memoryLimit
                    && report.indexBytes == 0 && report.regionalBytes == 0 && report.transfers == 0
                    && report.physicalWork == 0 && report.observations[0].time == 0
                    && !report.observations[0].owner && !report.observations[1].owner,
                "refuse a partial index before loading regions or applying motion");
        return {};
    }
    require(yieldedPlanning || quota,
            "the distant itinerary retains its query across bounded slices");
    if (quota) {
        require(report.phase == JourneyPhase::failed
                    && report.problem.movement == MovementStatus::memoryLimit
                    && report.residentBytes == 0
                    && report.peakResidentBytes <= demo.maximumJointBytes
                    && report.completedPassages == 0 && report.transfers == 0
                    && report.detailBytes == 0 && report.regionalBytes == 0
                    && !report.observations[0].owner && !report.observations[1].owner,
                "refuse the pair under the same cap and release the prepared route");
        return {report.peakResidentBytes,
                report.routeBytes,
                report.transactionBytes,
                report.navigationWork,
                report.physicalWork};
    }
    if (!course.finished())
        std::fprintf(
            stderr,
            "course phase=%u issue=%u movement=%u completed=%zu transfers=%zu time=%g nav=%llu resident=%zu\n",
            static_cast<unsigned>(report.phase),
            static_cast<unsigned>(report.problem.issue),
            static_cast<unsigned>(report.problem.movement),
            report.completedPassages,
            report.transfers,
            report.observations[0].time,
            static_cast<unsigned long long>(report.navigationWork),
            report.residentBytes);
    require(course.finished() && report.residentBytes == 0 && !report.protectedHold
                && report.detailBytes == 0 && report.regionalBytes == 0,
            "finish the course and return native detail, sources and physical windows");
    if (delivery == RegionalPassageDelivery::exhaustDuringPassage) {
        require(report.phase == JourneyPhase::stopped
                    && report.completedPassages == demo.faultPassage
                    && report.transfers > 2 * demo.faultPassage && !report.arrivals[0]
                    && !report.arrivals[1] && report.fallbackWork > 0
                    && report.fallbackWork <= demo.fallbackWork,
                "a confirmed prefix survives a later physical fallback");
    } else {
        for (std::size_t member = 0; member < demo.lanes.size(); ++member) {
            const auto& lane = demo.lanes[(member + passages - 1) % demo.lanes.size()];
            require(report.arrivals[member]
                        && report.observations[member].state.position
                               == lane.goal
                                      + demo.passageStride * static_cast<double>(passages - 1),
                    "observe each distant destination after all coordinated passages");
        }
        require(report.completedPassages == passages && report.transfers == 2 * passages
                    && pending == (delivery == RegionalPassageDelivery::unknownOnce),
                "resolve every pass, including the delayed receipt");
    }
    return {report.peakResidentBytes,
            report.routeBytes,
            report.transactionBytes,
            report.navigationWork,
            report.physicalWork,
            report.peakDetailBytes,
            report.peakRegionalBytes,
            report.detailBuilds,
            report.detailHits,
            report.detailWork,
            report.indexBytes,
            report.peakIndexBytes,
            report.indexWork};
}

void regionalClosure(rgn::studio::SceneDomain domain,
                     bool unavailable = false,
                     bool stale = false,
                     std::optional<std::size_t> passages = {}) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = regionalPassageSettings(domain);
    if (passages)
        demo.passages = *passages;
    if (unavailable)
        for (auto& lane : demo.lanes)
            lane.alternateFrontier.reset();
    const auto definition = domain == SceneDomain::ground ? groundRegionalPassagePreview(demo)
                                                          : regionalPassagePreview();
    const PreviewScene scene(
        definition, {ground, volume}, {1, 1}, memory, PreviewNavigation::regional);
    auto coordination = defaultCoordinationSettings();
    coordination.population.horizon = demo.phaseDuration;
    RegionalPassage journey(scene,
                            demo,
                            coordination,
                            stale ? RegionalPassageDelivery::invalidateRecovery
                                  : RegionalPassageDelivery::closePort,
                            memory);
    bool pending{}, alternate{};
    std::uint64_t beforeResumeWork{}, stoppedPhysics{};
    const auto frameLimit = (demo.passages + 1) * 64 * demo.phaseDuration / demo.physicalStep;
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = journey.passageReport();
        journey.frame(demo.physicalStep);
        const auto report = journey.passageReport();
        if (report.lastStop == ExecutionReceiptStatus::unknown) {
            pending = true;
            beforeResumeWork = report.navigationWork;
            stoppedPhysics = report.physicalWork;
            require(report.protectedHold && report.residentBytes && report.detailBytes
                        && !report.recoveryStops && report.completedPassages == demo.faultPassage
                        && before.navigationWork == report.navigationWork,
                    "a delayed stop receipt keeps the old leases and blocks suffix search");
        }
        if (report.recoveryStops && !before.recoveryStops) {
            require(pending && !report.protectedHold && !report.regionalBytes
                        && report.navigationWork >= beforeResumeWork,
                    "release the old protection and detail at joint settlement");
            for (const auto& stop : *report.recoveryStops)
                require(!stop.owner && stop.state.velocity == Vec3{}
                            && bool(stop.state.support) == (domain == SceneDomain::ground),
                        "the confirmed stops preserve the real body state");
        }
        if (report.recoveryStops && report.completedPassages == demo.faultPassage) {
            const auto view = journey.view();
            const std::array guides{view.prediction, view.companionPrediction};
            for (std::size_t member = 0; member < guides.size(); ++member) {
                const auto& lane = demo.lanes[(member + demo.faultPassage) % demo.lanes.size()];
                const auto offset = demo.passageStride * static_cast<double>(demo.faultPassage);
                if (lane.alternateFrontier && !guides[member].empty()
                    && guides[member].front().from == (*report.recoveryStops)[member].state.position
                    && guides[member].front().to == *lane.alternateFrontier + offset
                    && guides[member].front().from != lane.frontier + offset)
                    alternate = true;
            }
        }
        if (journey.finished() || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = journey.passageReport();
    require(pending && report.recoveryStops && !report.protectedHold && !report.regionalBytes
                && report.peakRegionalBytes <= demo.maximumRegionalBytes,
            "settlement releases regional detail and reports the abstract summaries separately");
    if (unavailable || stale) {
        require(report.phase == JourneyPhase::failed && report.physicalWork == stoppedPhysics
                    && report.completedPassages == demo.faultPassage
                    && (unavailable ? report.itineraryStatus == SearchStatus::noPath
                                    : report.problem.movement == MovementStatus::stale),
                "missing route or obsolete suffix refuses before any new physical effect");
        return;
    }
    if (!journey.finished())
        std::fprintf(
            stderr,
            "closure phase=%u issue=%u movement=%u refusal=%u search=%u transfers=%zu clock=%g\n",
            unsigned(report.phase),
            unsigned(report.problem.issue),
            unsigned(report.problem.movement),
            unsigned(report.problem.refusal),
            unsigned(report.itineraryStatus),
            report.transfers,
            report.observations[0].time);
    require(journey.finished() && alternate && report.routeBytes > 0
                && report.navigationWork > beforeResumeWork && report.physicalWork > stoppedPhysics
                && report.fallbackWork <= demo.fallbackWork
                && report.completedPassages == demo.passages,
            "resume under cumulative budgets and observe both goals");
    for (std::size_t member = 0; member < demo.lanes.size(); ++member) {
        const auto& lane = demo.lanes[(member + demo.passages - 1) % demo.lanes.size()];
        require(report.arrivals[member]
                    && report.observations[member].state.position
                           == lane.goal
                                  + demo.passageStride * static_cast<double>(demo.passages - 1),
                "recover the original destinations");
    }
    std::printf(
        "closure windows=%zu detail=%zu regional=%zu summaries=%zu nav=%llu host=%llu fallback=%llu\n",
        report.peakResidentBytes,
        report.peakDetailBytes,
        report.peakRegionalBytes,
        report.routeBytes,
        static_cast<unsigned long long>(report.navigationWork),
        static_cast<unsigned long long>(report.physicalWork),
        static_cast<unsigned long long>(report.fallbackWork));
}

rgn::studio::RegionalPassageReport jointCourse(rgn::studio::SceneDomain domain,
                                               std::size_t passages,
                                               bool parallel,
                                               bool quota = false) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = regionalPassageSettings(domain, parallel);
    demo.passages = passages;
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto coordination = defaultCoordinationSettings();
    coordination.simultaneous = true;
    if (quota)
        coordination.transactionBytes = ForceGroup::regionalPairStagingBytes();
    coordination.population.horizon = demo.phaseDuration;
    RegionalPassage journey(scene,
                            demo,
                            coordination,
                            parallel ? RegionalPassageDelivery::unknownOnce
                                     : RegionalPassageDelivery::normal,
                            memory);
    bool pending{};
    const auto frameLimit =
        static_cast<std::size_t>((4 * demo.phaseDuration / demo.physicalStep + 16) * passages);
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = journey.passageReport();
        journey.frame(demo.physicalStep);
        const auto report = journey.passageReport();
        require(report.observations[0].time == report.observations[1].time
                    && report.regionalBytes <= demo.maximumRegionalBytes
                    && report.residentBytes <= demo.maximumJointBytes
                    && report.regionalBytes >= report.residentBytes + report.detailBytes,
                "both actors share one observed clock under the regional budgets");
        if (report.lastTransfer == ExecutionReceiptStatus::unknown) {
            pending = true;
            require(report.protectedHold && report.residentBytes == before.residentBytes
                        && report.detailBytes == before.detailBytes && report.residentBytes > 0
                        && report.transfers == 2 * demo.faultPassage
                        && report.simultaneousPassages == demo.faultPassage,
                    "delayed joint receipt retains both outgoing windows and the group authority");
        }
        if (journey.finished() || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = journey.passageReport();
    if (quota) {
        require(
            report.phase == JourneyPhase::failed
                && report.problem.movement == MovementStatus::memoryLimit && !report.regionalBytes
                && !report.protectedHold && !report.transfers && report.observations[0].time == 0
                && report.observations[1].time == 0 && !report.observations[0].owner
                && !report.observations[1].owner,
            "an insufficient transaction quota leaves both bodies untouched and releases the group");
        return report;
    }
    if (!journey.finished())
        std::fprintf(
            stderr,
            "joint course phase=%u issue=%u movement=%u refusal=%u passages=%zu transfers=%zu time=%g\n",
            unsigned(report.phase),
            unsigned(report.problem.issue),
            unsigned(report.problem.movement),
            unsigned(report.problem.refusal),
            report.completedPassages,
            report.transfers,
            report.observations[0].time);
    require(journey.finished() && report.completedPassages == passages
                && report.simultaneousPassages == (parallel ? passages : 0)
                && report.transfers == 2 * passages && pending == parallel
                && report.unknownReceipts == (parallel ? 1 : 0) && !report.protectedHold
                && !report.regionalBytes
                && report.observations[0].time
                       == (parallel ? 2 : 4) * demo.phaseDuration * passages,
            "select a common slot only with a separation proof and settle the complete course");
    for (std::size_t member = 0; member < demo.lanes.size(); ++member) {
        const auto& lane = demo.lanes[demo.laneAt(member, passages - 1)];
        require(report.arrivals[member] && !report.observations[member].owner
                    && report.observations[member].state.position
                           == lane.goal + demo.passageStride * static_cast<double>(passages - 1),
                "each physical owner reaches its configured destination");
    }
    std::printf(
        "joint course passages=%zu simultaneous=%zu windows=%zu detail=%zu regional=%zu summaries=%zu builds=%zu detail_work=%llu nav=%llu host=%llu\n",
        passages,
        report.simultaneousPassages,
        report.peakResidentBytes,
        report.peakDetailBytes,
        report.peakRegionalBytes,
        report.routeBytes,
        report.detailBuilds,
        static_cast<unsigned long long>(report.detailWork),
        static_cast<unsigned long long>(report.navigationWork),
        static_cast<unsigned long long>(report.physicalWork));
    return report;
}

enum class TripleCourse {
    parallel,
    partial,
    quota,
    conflict
};

rgn::studio::RegionalPassageSettings
triplePassageSettings(rgn::studio::SceneDomain domain, std::size_t passages, TripleCourse mode) {
    using namespace rgn::studio;
    auto demo = regionalPassageSettings(domain, true);
    demo.passages = passages;
    const bool partial = mode == TripleCourse::partial;
    // In the parallel Volume case both endpoints of the first leg are in
    // one free leaf, and the third body transfers at constant pose. The
    // conflict and partial cases put it in the first lane with separate
    // resting poses but conflicting trajectories in a common slot.
    const Vec3 spawn =
        domain == SceneDomain::ground
            ? Vec3{0.5, 0, demo.lanes.front().spawn.z}
            : Vec3{1,
                   4,
                   partial || mode == TripleCourse::conflict ? demo.lanes.front().spawn.z : 10};
    const auto goal = spawn + demo.passageStride;
    const auto conflictFrontier =
        domain == SceneDomain::ground ? Vec3{2.25, 0, spawn.z} : demo.lanes.front().frontier;
    demo.lanes.push_back(
        {spawn, partial || mode == TripleCourse::conflict ? conflictFrontier : goal, goal});
    return demo;
}

rgn::studio::CoordinatedJourneySettings
tripleCoordinationSettings(const rgn::studio::RegionalPassageSettings& demo, bool partial) {
    using namespace rgn::studio;
    auto options = defaultCoordinationSettings();
    options.simultaneous = true;
    options.maximumSlots = partial ? 2 : 1;
    if (partial)
        options.subgroups = {{0b011}};
    options.population.horizon = demo.phaseDuration;
    options.neighbors.maximumActors = options.neighbors.maximumLeafActors = demo.lanes.size();
    options.separation.maximumMembers = demo.lanes.size();
    options.separation.maximumNeighbors = demo.lanes.size() - 1;
    return options;
}

rgn::studio::RegionalPassageReport
tripleCourse(std::size_t passages,
             TripleCourse mode,
             std::optional<std::size_t> windowLimit = {},
             rgn::studio::SceneDomain domain = rgn::studio::SceneDomain::volume) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = triplePassageSettings(domain, passages, mode);
    const bool partial = mode == TripleCourse::partial;
    if (windowLimit)
        demo.maximumJointBytes = *windowLimit;
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto options = tripleCoordinationSettings(demo, partial);
    RegionalPassage journey(scene, demo, options, RegionalPassageDelivery::unknownOnce, memory);
    require(journey.memberCount() == demo.lanes.size()
                && !journey.memberObservation(journey.memberCount()),
            "observations are available for exactly the configured members");
    bool pending{}, held{}, heldAfterTransfer{};
    const auto frameLimit =
        static_cast<std::size_t>((4 * demo.phaseDuration / demo.physicalStep + 16) * passages);
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = journey.passageReport();
        const auto lastBefore = *journey.memberObservation(2);
        journey.frame(demo.physicalStep);
        const auto report = journey.passageReport();
        const auto last = *journey.memberObservation(2);
        require(last.time == report.observations[0].time && last.time == report.observations[1].time
                    && report.regionalBytes <= demo.maximumRegionalBytes
                    && report.residentBytes <= demo.maximumJointBytes
                    && report.regionalBytes >= report.residentBytes + report.detailBytes,
                "every body shares the clock and aggregate byte limits");
        if (report.lastTransfer == ExecutionReceiptStatus::unknown) {
            pending = true;
            require(report.protectedHold && report.residentBytes == before.residentBytes
                        && report.detailBytes == before.detailBytes && report.residentBytes > 0
                        && report.transfers == demo.lanes.size() * demo.faultPassage,
                    "a deferred receipt preserves all outgoing windows and detail");
        }
        if (last.time > lastBefore.time) {
            const auto elapsed =
                lastBefore.time - (partial ? 4 : 2) * before.completedPassages * demo.phaseDuration;
            if (partial && elapsed >= 2 * demo.phaseDuration) {
                for (std::size_t member = 0; member < before.observations.size(); ++member)
                    require(report.observations[member].state == before.observations[member].state,
                            "the first two bodies hold in the arrival tile");
                heldAfterTransfer = heldAfterTransfer || last.state != lastBefore.state;
            } else if (partial || elapsed >= demo.phaseDuration) {
                require(last.state == lastBefore.state,
                        "the third body holds while the first wave advances");
                held = held || report.observations[0].state != before.observations[0].state;
            }
        }
        if (journey.finished() || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = journey.passageReport();
    if (!partial && mode != TripleCourse::parallel) {
        const auto status =
            mode == TripleCourse::quota ? MovementStatus::memoryLimit : MovementStatus::unsupported;
        require(report.phase == JourneyPhase::failed && report.problem.movement == status
                    && !report.regionalBytes && !report.protectedHold && !report.transfers,
                "a refused full wave releases all staged windows before any effect");
        for (std::size_t member = 0; member < journey.memberCount(); ++member) {
            const auto body = *journey.memberObservation(member);
            require(!body.owner && body.time == 0
                        && body.state.position == demo.lanes[member].spawn,
                    "no body is changed by the rejected wave");
        }
        return report;
    }
    if (!journey.finished())
        std::fprintf(stderr,
                     "triple course phase=%u issue=%u movement=%u refusal=%u passages=%zu\n",
                     unsigned(report.phase),
                     unsigned(report.problem.issue),
                     unsigned(report.problem.movement),
                     unsigned(report.problem.refusal),
                     report.completedPassages);
    require(journey.finished() && held && pending && report.unknownReceipts == 1
                && (!partial || heldAfterTransfer)
                && report.transfers == demo.lanes.size() * passages
                && report.simultaneousPassages == (partial ? 0 : passages) && !report.protectedHold
                && !report.regionalBytes,
            "finish every triple passage and release all leases");
    for (std::size_t member = 0; member < journey.memberCount(); ++member) {
        const auto body = *journey.memberObservation(member);
        require(!body.owner && body.state.velocity == Vec3{}
                    && body.state.position
                           == demo.lanes[member].goal
                                  + demo.passageStride * static_cast<double>(passages - 1),
                "observe the final destination of every member");
    }
    std::printf(
        "triple course domain=%u partial=%d passages=%zu windows=%zu detail=%zu regional=%zu summaries=%zu builds=%zu nav=%llu host=%llu\n",
        unsigned(domain),
        partial,
        passages,
        report.peakResidentBytes,
        report.peakDetailBytes,
        report.peakRegionalBytes,
        report.routeBytes,
        report.detailBuilds,
        static_cast<unsigned long long>(report.navigationWork),
        static_cast<unsigned long long>(report.physicalWork));
    return report;
}

void compareTripleCourses() {
    const auto pair = jointCourse(rgn::studio::SceneDomain::volume, 2, true);
    const auto shorter = tripleCourse(2, TripleCourse::parallel);
    const auto longer = tripleCourse(8, TripleCourse::parallel);
    require(pair.peakDetailBytes == shorter.peakDetailBytes
                && pair.peakResidentBytes < shorter.peakResidentBytes
                && shorter.peakResidentBytes == longer.peakResidentBytes
                && shorter.peakDetailBytes == longer.peakDetailBytes
                && longer.peakRegionalBytes <= shorter.peakRegionalBytes
                && shorter.routeBytes < longer.routeBytes && shorter.detailBuilds == 2
                && longer.detailBuilds == 8,
            "detail and live windows stay bounded while the route summaries grow");
    // Three bodies over eight passages. Absolute fixture ceilings complement
    // the two-length comparison without gating on machine-dependent timings.
    require(longer.navigationWork <= 22'000 && longer.physicalWork <= 23'000,
            "three-body reference exceeded its navigation or physical work ceiling");
    require(longer.peakResidentBytes <= 1'280 && longer.peakDetailBytes <= 920
                && longer.peakRegionalBytes <= 1'900 && longer.routeBytes <= 1'850,
            "three-body reference exceeded its window, detail, preparation or summary ceiling");
    const auto quota = tripleCourse(2, TripleCourse::quota, pair.peakResidentBytes);
    require(quota.peakResidentBytes > 0 && quota.peakResidentBytes <= pair.peakResidentBytes,
            "the pair-sized quota refuses during bounded preparation");
    tripleCourse(2, TripleCourse::conflict);
}

struct ScaledCourseLength {
    std::size_t passages;
    std::optional<std::size_t> delayedPassage;
    std::optional<std::uint64_t> navigationGrant{};
    bool expectWorkLimit{};
};

rgn::studio::RegionalPassageReport scaledCourse(rgn::studio::SceneDomain domain,
                                                std::size_t members,
                                                std::optional<std::size_t> jointLimit = {},
                                                bool conflict = false,
                                                std::optional<ScaledCourseLength> length = {}) {
    using namespace rgn::studio;
    const bool ground = domain == SceneDomain::ground;
    auto demo = regionalPassageSettings(domain, true);
    if (length) {
        demo.passages = length->passages;
        demo.faultPassage = length->delayedPassage.value_or(demo.faultPassage);
        demo.navigationWork = length->navigationGrant;
    }
    const auto first = demo.lanes.front().spawn;
    demo.lanes.clear();
    demo.lanes.reserve(members);
    // Hold the tile extent and raster/octree settings fixed for 3, 8 and
    // 16 members. Only the number of parallel lanes changes.
    constexpr double width = 34, laneSpacing = 2;
    const auto low = demo.regionBounds.minimum(), high = demo.regionBounds.maximum();
    demo.regionBounds = *Aabb::fromCorners(low, {high.x, high.y, width});
    for (std::size_t member = 0; member < members; ++member) {
        const auto spawn = first + Vec3{0, 0, laneSpacing * static_cast<double>(member)};
        demo.lanes.push_back({spawn, spawn + demo.passageStride * .5, spawn + demo.passageStride});
    }
    if (conflict) {
        demo.passages = 1;
        demo.faultPassage = 0;
        // Both bodies are separated at rest and both individual legs are
        // reachable. Their first legs cross in the one permitted slot.
        auto& a = demo.lanes[0];
        auto& b = demo.lanes[1];
        const auto nearby = a.spawn.z + 1.5;
        b.spawn.z = nearby;
        a.frontier.z = a.goal.z = nearby;
        b.frontier.z = b.goal.z = a.spawn.z;
    }
    demo.maximumDetailBytes = 1 << 20;
    demo.maximumRegionalBytes = 4 << 20;
    demo.maximumWindowBytes = 256 << 10;
    demo.maximumJointBytes = jointLimit.value_or(2 << 20);
    auto definition = regionalCoursePreview(domain, demo);
    definition.obstacles.clear();
    if (ground) {
        const auto platform = definition.platforms.front();
        const auto top = platform.maximum();
        definition.platforms = {*Aabb::fromCorners(platform.minimum(), {top.x, top.y, width})};
    }
    QuotaResource memory(8 << 20, *std::pmr::new_delete_resource());
    RecastGroundBuilder groundBuilder;
    SparseVolumeBuilder volumeBuilder;
    const PreviewScene scene(std::move(definition),
                             {groundBuilder, volumeBuilder},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto options = tripleCoordinationSettings(demo, false);
    RegionalPassage journey(scene, demo, options, RegionalPassageDelivery::unknownOnce, memory);
    require(journey.memberCount() == members && !journey.memberObservation(members),
            "scaled course exposes every member and no out-of-range observation");
    bool pending{}, settled{};
    // One prior owner per member, outside the measured host PMR resource.
    // Only the unknown-to-applied boundary requires comparison.
    std::vector<std::optional<SourceRevision>> owners(members);
    const auto frameLimit =
        demo.passages
        * (static_cast<std::size_t>(4 * demo.phaseDuration / demo.physicalStep) + 32 * members);
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = journey.passageReport();
        journey.frame(demo.physicalStep);
        const auto after = journey.passageReport();
        const bool awaiting = after.lastTransfer == ExecutionReceiptStatus::unknown;
        const bool resolved = before.lastTransfer == ExecutionReceiptStatus::unknown
                              && after.lastTransfer == ExecutionReceiptStatus::applied;
        for (std::size_t member = 0; member < members; ++member) {
            const auto observed = *journey.memberObservation(member);
            require(observed.time == after.observations.front().time,
                    "every member shares the observed physical clock");
            if (awaiting || resolved)
                require(observed.owner && observed.owner == owners[member],
                        "the transfer and reconciliation retain each engaged authority");
            owners[member] = observed.owner;
        }
        if (awaiting) {
            pending = true;
            require(after.protectedHold && after.residentBytes == before.residentBytes
                        && after.detailBytes == before.detailBytes && after.residentBytes > 0
                        && after.completedPassages == demo.faultPassage
                        && after.transfers == members * demo.faultPassage,
                    "the unresolved receipt retains every outgoing window and the shared detail");
        }
        if (resolved) {
            settled = true;
            require(after.completedPassages == demo.faultPassage
                        && after.transfers == before.transfers + members,
                    "reconciliation settles the transfers once before the next passage");
        }
        if (journey.finished() || after.phase == JourneyPhase::failed)
            break;
    }
    const auto report = journey.passageReport();
    if (length && length->expectWorkLimit) {
        require(report.phase == JourneyPhase::failed
                    && report.problem.movement == MovementStatus::workLimit && pending && settled
                    && report.completedPassages > demo.faultPassage
                    && report.completedPassages < demo.passages
                    && report.transfers == members * report.completedPassages
                    && !report.regionalBytes && !report.protectedHold,
                "the original grant stops at a settled boundary without a partial transfer");
        const auto offset = demo.passageStride * static_cast<double>(report.completedPassages - 1);
        for (std::size_t member = 0; member < members; ++member) {
            const auto observed = *journey.memberObservation(member);
            require(observed.state.position == demo.lanes[member].goal + offset
                        && observed.state.velocity == Vec3{} && !observed.owner,
                    "the budget refusal preserves the last confirmed rest observations");
        }
        std::printf(
            "scaled-limit passages=%zu transfers=%zu nav=%llu detail_builds=%zu detail_work=%llu regional=%zu\n",
            report.completedPassages,
            report.transfers,
            static_cast<unsigned long long>(report.navigationWork),
            report.detailBuilds,
            static_cast<unsigned long long>(report.detailWork),
            report.peakRegionalBytes);
        return report;
    }
    if (jointLimit || conflict) {
        const auto expected =
            jointLimit ? MovementStatus::memoryLimit : MovementStatus::unsupported;
        if (report.problem.movement != expected)
            std::fprintf(stderr,
                         "scaled refusal ground=%d members=%zu issue=%u movement=%u refusal=%u\n",
                         ground,
                         members,
                         unsigned(report.problem.issue),
                         unsigned(report.problem.movement),
                         unsigned(report.problem.refusal));
        require(report.phase == JourneyPhase::failed && report.problem.movement == expected
                    && !report.transfers && !report.regionalBytes,
                "the refused group releases every staged lease without publishing");
        if (jointLimit)
            require(report.peakResidentBytes <= *jointLimit,
                    "the smaller group quota bounds the refused preparation");
        else
            require(report.calendarProof.sweeps > 0 && report.admissionProof.sweeps == 0,
                    "the crossing is checked in the calendar before a physical admission");
        for (std::size_t member = 0; member < members; ++member) {
            const auto body = *journey.memberObservation(member);
            require(!body.owner && body.time == 0
                        && body.state.position == demo.lanes[member].spawn,
                    "a refused group leaves all bodies at their initial observations");
        }
        return report;
    }
    if (!journey.finished())
        std::fprintf(
            stderr,
            "scaled course ground=%d members=%zu phase=%u issue=%u movement=%u refusal=%u detail=%zu windows=%zu regional=%zu nav=%llu host=%llu\n",
            ground,
            members,
            unsigned(report.phase),
            unsigned(report.problem.issue),
            unsigned(report.problem.movement),
            unsigned(report.problem.refusal),
            report.peakDetailBytes,
            report.peakResidentBytes,
            report.peakRegionalBytes,
            static_cast<unsigned long long>(report.navigationWork),
            static_cast<unsigned long long>(report.physicalWork));
    require(journey.finished() && pending && settled && report.unknownReceipts == 1
                && report.transfers == members * demo.passages
                && report.simultaneousPassages == demo.passages && !report.regionalBytes
                && !report.residentBytes && !report.detailBytes && !report.protectedHold,
            "all passages complete and the final receipts release the regional leases");
    for (std::size_t member = 0; member < members; ++member) {
        const auto body = *journey.memberObservation(member);
        const auto goal =
            demo.lanes[member].goal + demo.passageStride * static_cast<double>(demo.passages - 1);
        require(body.state.position == goal && body.state.velocity == Vec3{} && !body.owner,
                "every member arrives at its own declared goal at rest");
    }
    const auto proofWork = [](const CoordinationProofWork& work) {
        return work.rootBounds + work.neighborhood + work.sweeps;
    };
    require(report.calendarProof.sweeps > 0 && report.admissionProof.sweeps > 0
                && proofWork(report.calendarProof) <= report.navigationWork
                && proofWork(report.admissionProof) <= report.physicalWork,
            "calendar and admitted pair sweeps are each charged to their owner");
    std::printf(
        "scaled-course ground=%d members=%zu passages=%zu windows=%zu detail=%zu regional=%zu summaries=%zu population=%zu inputs=%zu aggregate=%zu nav=%llu host=%llu\n",
        ground,
        members,
        demo.passages,
        report.peakResidentBytes,
        report.peakDetailBytes,
        report.peakRegionalBytes,
        report.routeBytes,
        report.peakPopulationBytes,
        report.neighborInputBytes,
        memory.peak(),
        static_cast<unsigned long long>(report.navigationWork),
        static_cast<unsigned long long>(report.physicalWork));
    std::printf("scaled-proof calendar=%llu/%llu/%llu admission=%llu/%llu/%llu\n",
                static_cast<unsigned long long>(report.calendarProof.rootBounds),
                static_cast<unsigned long long>(report.calendarProof.neighborhood),
                static_cast<unsigned long long>(report.calendarProof.sweeps),
                static_cast<unsigned long long>(report.admissionProof.rootBounds),
                static_cast<unsigned long long>(report.admissionProof.neighborhood),
                static_cast<unsigned long long>(report.admissionProof.sweeps));
    if (length)
        std::printf(
            "scaled-profile distance=%g arrival_error=0 transaction_bytes=%zu delayed_passage=%zu transfers=%zu detail_builds=%zu detail_work=%llu\n",
            demo.passageStride.length() * static_cast<double>(demo.passages),
            options.transactionBytes,
            demo.faultPassage,
            report.transfers,
            report.detailBuilds,
            static_cast<unsigned long long>(report.detailWork));
    return report;
}

void compareLongCourses(rgn::studio::SceneDomain domain) {
    constexpr std::size_t members = 8, shortPassages = 8, longPassages = 32;
    // The observed short Ground course consumed 9.44M credits. This
    // explicit fixture grant covers four times that work with headroom
    // and is identical for both lengths and both domains.
    constexpr std::uint64_t navigationGrant = 40'000'000;
    const auto shorter =
        scaledCourse(domain,
                     members,
                     {},
                     false,
                     ScaledCourseLength{shortPassages, shortPassages / 2, navigationGrant});
    const auto longer =
        scaledCourse(domain,
                     members,
                     {},
                     false,
                     ScaledCourseLength{longPassages, longPassages / 2, navigationGrant});
    require(shorter.peakResidentBytes == longer.peakResidentBytes
                && shorter.peakDetailBytes == longer.peakDetailBytes
                && shorter.peakRegionalBytes == longer.peakRegionalBytes,
            "live regional windows and detail are bounded independently of course length");
    require(shorter.routeBytes < longer.routeBytes && shorter.navigationWork < longer.navigationWork
                && shorter.physicalWork < longer.physicalWork
                && shorter.detailBuilds == shortPassages && longer.detailBuilds == longPassages,
            "summaries and cumulative work account for the longer course");
}

void compareScaledCourses(rgn::studio::SceneDomain domain) {
    const auto three = scaledCourse(domain, 3);
    const auto eight = scaledCourse(domain, 8);
    const auto sixteen = scaledCourse(domain, 16);
    require(three.peakDetailBytes == eight.peakDetailBytes
                && eight.peakDetailBytes == sixteen.peakDetailBytes
                && three.detailBuilds == sixteen.detailBuilds
                && three.peakResidentBytes < eight.peakResidentBytes
                && eight.peakResidentBytes < sixteen.peakResidentBytes,
            "shared tile detail remains stable while the live body windows grow");
    if (domain == rgn::studio::SceneDomain::ground)
        require(sixteen.peakResidentBytes <= 16 * 1024 && sixteen.peakRegionalBytes <= 230'000,
                "shared Ground samples stay under the reference window and aggregate ceilings");
    scaledCourse(domain, 16, eight.peakResidentBytes);
}

void comparePartialCourses() {
    const auto shorter = tripleCourse(2, TripleCourse::partial);
    const auto longer = tripleCourse(8, TripleCourse::partial);
    require(shorter.peakResidentBytes == longer.peakResidentBytes
                && shorter.peakDetailBytes == longer.peakDetailBytes
                && longer.peakRegionalBytes <= shorter.peakRegionalBytes
                && shorter.detailBuilds == 2 && longer.detailBuilds == 8
                && shorter.routeBytes < longer.routeBytes,
            "a partial schedule keeps the same two-tile cap over the longer course");
    tripleCourse(2, TripleCourse::partial, {}, rgn::studio::SceneDomain::ground);
}

void compareJointCourses(rgn::studio::SceneDomain domain) {
    const auto shorter = jointCourse(domain, 2, true);
    const auto longer = jointCourse(domain, 8, true);
    require(shorter.peakResidentBytes == longer.peakResidentBytes
                && shorter.peakDetailBytes == longer.peakDetailBytes
                && longer.peakRegionalBytes <= shorter.peakRegionalBytes
                && shorter.detailBuilds == 2 && longer.detailBuilds == 8
                && shorter.routeBytes < longer.routeBytes
                && shorter.navigationWork < longer.navigationWork,
            "shared regional detail and windows stay bounded across route lengths");
}

enum class JointEditCase {
    clear,
    collision,
    blockedConnector,
    quota
};

void jointCollisionEdit(rgn::studio::SceneDomain domain, JointEditCase scenario) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = regionalPassageSettings(domain, true);
    if (scenario == JointEditCase::quota)
        demo.maximumIndexBytes = sizeof(Aabb);
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto coordination = defaultCoordinationSettings();
    coordination.simultaneous = true;
    coordination.population.horizon = demo.phaseDuration;
    RegionalPassage journey(scene, demo, coordination, RegionalPassageDelivery::normal, memory);
    const auto frameLimit = static_cast<std::size_t>(4 * demo.phaseDuration / demo.physicalStep);
    const auto editPassage =
        domain == SceneDomain::volume && scenario == JointEditCase::clear ? demo.faultPassage : 0;
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        journey.frame(demo.physicalStep);
        const auto before = journey.passageReport();
        if (before.completedPassages != editPassage
            || before.transfers != demo.lanes.size() * (editPassage + 1)
            || before.observations[1].state.velocity == Vec3{})
            continue;
        auto boxes = scene.definition().obstacles;
        const auto& mover = before.observations[1].state;
        const Vec3 padding{.25, .25, .25};
        const auto& lane = demo.lanes[1];
        const auto start = scenario == JointEditCase::collision ? mover.position
                           : scenario == JointEditCase::blockedConnector
                               ? (lane.spawn + lane.frontier) * .5
                               : scene.definition().localBounds.maximum() - padding * 2;
        const auto end = scenario == JointEditCase::collision
                             ? start + mover.velocity * demo.maximumBrakeDuration
                             : start;
        const auto obstacle = Aabb::fromCorners(start - padding, start + padding)
                                  ->merged(*Aabb::fromCorners(end - padding, end + padding));
        boxes.push_back(obstacle);
        const auto source = scene.revision();
        require(!journey.requestCollisionEdit({source.identity, source.revision + 1}, boxes)
                    && journey.editReport().phase == EditPhase::none,
                "a stale edit cannot start group braking");
        const auto accepted = journey.requestCollisionEdit(source, boxes);
        if (scenario == JointEditCase::quota) {
            require(!accepted && journey.editReport().issue == EditIssue::geometryLimit
                        && journey.passageReport().phase == JourneyPhase::executing
                        && journey.editReport().revision == source,
                    "the shared index quota refuses an edit before changing either authority");
            for (std::size_t member = 0; member < before.observations.size(); ++member)
                require(force_detail::sameObservation(before.observations[member],
                                                      *journey.memberObservation(member)),
                        "staging failure has no physical effect");
            return;
        }
        require(accepted && journey.editReport().phase == EditPhase::waitingForStop,
                "queue replacement collision geometry under the common budget");
        boxes.clear();
        std::optional<RegionalPassageReport> pending;
        for (std::size_t brakeFrame = 0; brakeFrame < frameLimit; ++brakeFrame) {
            journey.frame(demo.physicalStep);
            const auto result = journey.passageReport();
            const auto edit = journey.editReport();
            if (result.lastStop == ExecutionReceiptStatus::unknown) {
                pending = result;
                require(edit.phase == EditPhase::waitingForStop && edit.revision == source
                            && result.protectedHold && result.detailBytes > 0,
                        "a delayed stop receipt pins the old collision world and its leases");
            }
            if (edit.phase == EditPhase::waitingForStop)
                continue;
            const bool published = scenario != JointEditCase::collision;
            const auto phase = published ? JourneyPhase::planning : JourneyPhase::stopped;
            const auto view = journey.view();
            if (!pending || result.phase != phase || result.detailBytes
                || edit.issue != (published ? EditIssue::none : EditIssue::collision))
                std::fprintf(stderr,
                             "joint edit phase=%u edit=%u reason=%u issue=%u detail=%zu\n",
                             unsigned(result.phase),
                             unsigned(edit.phase),
                             unsigned(edit.issue),
                             unsigned(result.problem.issue),
                             result.detailBytes);
            require(pending && result.phase == phase && !result.protectedHold
                        && result.lastStop == ExecutionReceiptStatus::applied && !result.detailBytes
                        && view.prediction.empty() && view.companionPrediction.empty()
                        && result.peakIndexBytes <= demo.maximumIndexBytes
                        && edit.phase == (published ? EditPhase::published : EditPhase::refused)
                        && edit.issue == (published ? EditIssue::none : EditIssue::collision),
                    "settle both receipts, then accept or reject collision geometry as a group");
            for (std::size_t member = 0; member < before.observations.size(); ++member) {
                const auto& old = pending->observations[member];
                const auto& current = result.observations[member];
                require(
                    !current.owner && current.state == old.state && current.time == old.time
                        && current.source == edit.revision
                        && current.source.identity == source.identity
                        && current.source.revision == source.revision + published
                        && current.version == old.version + published,
                    "publication preserves both stopped poses and advances both versions together");
                if (!published)
                    require((obstacle.classify(current.state.position) == PointRelation::inside)
                                == (member == 1),
                            "a collision with only the second body rejects the whole publication");
            }
            if (!published)
                return;
            const auto resumed = [&] {
                const auto& envelope = scene.definition().body.envelope();
                const auto lateralWidth = envelope.maximum().z - envelope.minimum().z;
                for (std::size_t tick = 0; tick < frameLimit * demo.passages; ++tick) {
                    journey.frame(demo.physicalStep);
                    const auto current = journey.passageReport();
                    require(current.observations[0].time == current.observations[1].time
                                && current.regionalBytes <= demo.maximumRegionalBytes
                                && std::abs(current.observations[0].state.position.z
                                            - current.observations[1].state.position.z)
                                       > lateralWidth,
                            "resumption preserves separation, the shared clock and regional quota");
                    if (journey.finished() || current.phase == JourneyPhase::failed)
                        return current;
                }
                return journey.passageReport();
            }();
            if (scenario == JointEditCase::blockedConnector) {
                if (resumed.problem.refusal != MovementRefusal::collision || resumed.regionalBytes)
                    std::fprintf(
                        stderr,
                        "blocked connector phase=%u issue=%u movement=%u refusal=%u regional=%zu\n",
                        unsigned(resumed.phase),
                        unsigned(resumed.problem.issue),
                        unsigned(resumed.problem.movement),
                        unsigned(resumed.problem.refusal),
                        resumed.regionalBytes);
                require(resumed.phase == JourneyPhase::failed
                            && resumed.problem.movement == MovementStatus::refused
                            && resumed.problem.refusal == MovementRefusal::collision
                            && !resumed.regionalBytes && !resumed.protectedHold,
                        "an unsafe connector retires all new windows before admission");
                for (std::size_t i = 0; i < result.observations.size(); ++i)
                    require(force_detail::sameObservation(resumed.observations[i],
                                                          result.observations[i]),
                            "connector refusal keeps both bodies at their confirmed stops");
                return;
            }
            if (!journey.finished())
                std::fprintf(stderr,
                             "joint resume phase=%u issue=%u movement=%u refusal=%u time=%g\n",
                             unsigned(resumed.phase),
                             unsigned(resumed.problem.issue),
                             unsigned(resumed.problem.movement),
                             unsigned(resumed.problem.refusal),
                             resumed.observations[0].time);
            require(journey.finished() && !resumed.protectedHold && !resumed.regionalBytes
                        && resumed.transfers == demo.lanes.size() * (demo.passages + 1)
                        && resumed.admissionProof.sweeps > result.admissionProof.sweeps,
                    "verified connector and crossing preserve the original regional transfers");
            for (std::size_t i = 0; i < resumed.observations.size(); ++i)
                require(resumed.arrivals[i] && !resumed.observations[i].owner
                            && resumed.observations[i].source == edit.revision
                            && resumed.observations[i].state.position
                                   == demo.lanes[i].goal
                                          + demo.passageStride
                                                * static_cast<double>(demo.passages - 1),
                        "both original destinations are reached under the edited world");
            return;
        }
        throw std::runtime_error("Joint edit did not settle");
    }
    throw std::runtime_error("Joint edit did not reach a moving traverse");
}

void jointBrakeCourse(rgn::studio::SceneDomain domain, bool quota = false) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = regionalPassageSettings(domain, true);
    if (quota)
        demo.fallbackWork = 5; // Only the two-body receipt reserve is available.
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto coordination = defaultCoordinationSettings();
    coordination.simultaneous = true;
    coordination.population.horizon = demo.phaseDuration;
    RegionalPassage journey(
        scene, demo, coordination, RegionalPassageDelivery::closeJointPort, memory);
    bool pending{};
    const auto frameLimit = static_cast<std::size_t>(
        (4 * demo.phaseDuration + demo.maximumBrakeDuration) / demo.physicalStep * demo.passages);
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = journey.passageReport();
        journey.frame(demo.physicalStep);
        const auto report = journey.passageReport();
        require(report.observations[0].time == report.observations[1].time
                    && report.regionalBytes <= demo.maximumRegionalBytes,
                "joint braking and recovery respect a common clock and regional quota");
        if (report.lastStop == ExecutionReceiptStatus::unknown) {
            pending = true;
            require(report.protectedHold && report.residentBytes > 0
                        && report.residentBytes == before.residentBytes
                        && report.detailBytes == before.detailBytes && !report.recoveryStops
                        && report.completedPassages == demo.faultPassage,
                    "both regional leases remain until the delayed stop receipt settles");
            for (std::size_t member = 0; member < report.observations.size(); ++member)
                require(before.observations[member].state.velocity != Vec3{}
                            && report.observations[member].state.velocity == Vec3{}
                            && report.observations[member].time
                                   == before.observations[member].time + demo.maximumBrakeDuration,
                        "each body brakes from actual motion to a common observed stop");
        }
        if (report.recoveryStops && !before.recoveryStops) {
            require(!report.protectedHold && report.lastStop == ExecutionReceiptStatus::applied,
                    "confirmed stops release the joint slot before reopening planning");
            for (std::size_t member = 0; member < report.observations.size(); ++member)
                require(force_detail::sameObservation((*report.recoveryStops)[member],
                                                      report.observations[member]),
                        "replanning uses the complete confirmed observation of each body");
        }
        if (quota && report.phase == JourneyPhase::failed) {
            require(report.problem.movement == MovementStatus::workLimit && !pending
                        && !report.recoveryStops && report.protectedHold
                        && report.residentBytes > 0,
                    "braking quota refusal preserves both active leases and protection");
            for (std::size_t member = 0; member < report.observations.size(); ++member)
                require(force_detail::sameObservation(before.observations[member],
                                                      report.observations[member]),
                        "braking quota refusal produces no physical effect");
            return;
        }
        if (journey.finished() || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = journey.passageReport();
    if (!journey.finished())
        std::fprintf(stderr,
                     "joint brake phase=%u issue=%u movement=%u refusal=%u time=%g\n",
                     unsigned(report.phase),
                     unsigned(report.problem.issue),
                     unsigned(report.problem.movement),
                     unsigned(report.problem.refusal),
                     report.observations[0].time);
    require(!quota && journey.finished() && pending && report.recoveryStops
                && report.unknownReceipts == 1 && !report.protectedHold && !report.regionalBytes
                && report.simultaneousPassages == demo.passages
                && report.fallbackWork <= demo.fallbackWork,
            "finish the complete course under the original budgets after both confirmed stops");
    for (std::size_t member = 0; member < demo.lanes.size(); ++member)
        require(report.arrivals[member] && !report.observations[member].owner
                    && report.observations[member].state.position
                           == demo.lanes[member].goal
                                  + demo.passageStride * static_cast<double>(demo.passages - 1),
                "the replacement routes reach the original destinations");
    std::printf("joint brake stop=%g arrival=%g regional=%zu nav=%llu host=%llu fallback=%llu\n",
                report.recoveryStops->front().time,
                report.observations[0].time,
                report.peakRegionalBytes,
                static_cast<unsigned long long>(report.navigationWork),
                static_cast<unsigned long long>(report.physicalWork),
                static_cast<unsigned long long>(report.fallbackWork));
}

rgn::studio::RegionalPassageReport
partialBrakeCourse(rgn::studio::SceneDomain domain,
                   std::optional<std::uint64_t> fallbackLimit = {}) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = triplePassageSettings(domain, 2, TripleCourse::partial);
    if (fallbackLimit)
        demo.fallbackWork = *fallbackLimit;
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    const auto options = tripleCoordinationSettings(demo, true);
    RegionalPassage journey(scene, demo, options, RegionalPassageDelivery::closeJointPort, memory);
    bool pending{}, released{};
    const auto frameLimit =
        static_cast<std::size_t>((8 * demo.phaseDuration + 4 * demo.maximumBrakeDuration)
                                 / demo.physicalStep * demo.passages);
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = journey.passageReport();
        const auto waitingBefore = *journey.memberObservation(2);
        journey.frame(demo.physicalStep);
        const auto report = journey.passageReport();
        const auto waiting = *journey.memberObservation(2);
        require(waiting.time == report.observations[0].time
                    && waiting.time == report.observations[1].time
                    && report.regionalBytes <= demo.maximumRegionalBytes,
                "partial braking uses one clock and the shared regional quota");
        if (report.lastStop == ExecutionReceiptStatus::unknown) {
            pending = true;
            require(report.protectedHold && report.residentBytes == before.residentBytes
                        && report.detailBytes == before.detailBytes && report.residentBytes
                        && report.completedPassages == demo.faultPassage && !report.recoveryStops
                        && waiting.state == waitingBefore.state && !waiting.owner
                        && waiting.time == waitingBefore.time + demo.maximumBrakeDuration,
                    "hold stays at its observed pose and all leases survive the delayed receipt");
            for (std::size_t member = 0; member < report.observations.size(); ++member)
                require(before.observations[member].state.velocity != Vec3{}
                            && report.observations[member].state.velocity == Vec3{}
                            && !report.observations[member].owner
                            && report.observations[member].state.position
                                   != before.observations[member].state.position,
                        "each mover brakes to an observed rest");
        }
        if (report.recoveryStops && !before.recoveryStops) {
            released = true;
            require(pending && !report.protectedHold
                        && report.lastStop == ExecutionReceiptStatus::applied
                        && force_detail::sameObservation(waitingBefore, waiting),
                    "settle the local hold before preparing replacement routes");
            for (std::size_t member = 0; member < report.observations.size(); ++member)
                require(force_detail::sameObservation((*report.recoveryStops)[member],
                                                      report.observations[member]),
                        "replacement routes start at the confirmed stop boundary");
        }
        if (fallbackLimit && report.phase == JourneyPhase::failed) {
            require(report.problem.movement == MovementStatus::workLimit && !pending
                        && report.lastStop == ExecutionReceiptStatus::declined
                        && report.protectedHold && report.residentBytes == before.residentBytes
                        && report.detailBytes == before.detailBytes
                        && force_detail::sameObservation(waitingBefore, waiting),
                    "a late work refusal preserves the holder and all leases");
            for (std::size_t member = 0; member < report.observations.size(); ++member)
                require(force_detail::sameObservation(before.observations[member],
                                                      report.observations[member]),
                        "a refused brake leaves each mover untouched");
            return report;
        }
        if (journey.finished() || report.phase == JourneyPhase::failed)
            break;
    }
    const auto report = journey.passageReport();
    if (!journey.finished())
        std::fprintf(
            stderr,
            "partial brake phase=%u issue=%u movement=%u refusal=%u time=%g transfers=%zu\n",
            unsigned(report.phase),
            unsigned(report.problem.issue),
            unsigned(report.problem.movement),
            unsigned(report.problem.refusal),
            report.observations.front().time,
            report.transfers);
    require(!fallbackLimit && journey.finished() && pending && released
                && report.unknownReceipts == 1 && !report.protectedHold && !report.regionalBytes
                && report.transfers == demo.lanes.size() * demo.passages + 2,
            "the stopped movers get a new handoff and all three agents finish");
    for (std::size_t member = 0; member < demo.lanes.size(); ++member) {
        const auto body = *journey.memberObservation(member);
        require(!body.owner && body.state.velocity == Vec3{}
                    && body.state.position == demo.lanes[member].goal + demo.passageStride,
                "each physical destination is preserved after the stop");
    }
    std::printf(
        "partial brake domain=%u scratch=%zu windows=%zu detail=%zu regional=%zu nav=%llu host=%llu fallback=%llu\n",
        unsigned(domain),
        report.transactionBytes,
        report.peakResidentBytes,
        report.peakDetailBytes,
        report.peakRegionalBytes,
        static_cast<unsigned long long>(report.navigationWork),
        static_cast<unsigned long long>(report.physicalWork),
        static_cast<unsigned long long>(report.fallbackWork));
    return report;
}

void partialBrakeCourses() {
    const auto ground = partialBrakeCourse(rgn::studio::SceneDomain::ground);
    const auto volume = partialBrakeCourse(rgn::studio::SceneDomain::volume);
    // The successful run consumed three receipt credits. Seven were reserved.
    // Adding three to the measured total leaves the brake grant one short.
    const auto refused =
        partialBrakeCourse(rgn::studio::SceneDomain::volume, volume.fallbackWork + 3);
    require(ground.fallbackWork > 0 && refused.fallbackWork + 4 == volume.fallbackWork,
            "the one-credit-short brake fails before the publication boundary");
}

enum class ExternalCourse {
    reference,
    clear,
    interception,
    lostTransfer,
    revoked,
    brake
};

rgn::studio::RegionalPassageReport externalPassageCourse(ExternalCourse mode) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    const auto domain = SceneDomain::volume;
    const auto demo = triplePassageSettings(domain, 2, TripleCourse::partial);
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto options = tripleCoordinationSettings(demo, true);
    constexpr MovementBody outside{40};
    constexpr SourceRevision frameRevision{90, 1};
    constexpr auto externalSpeed = .25;
    options.population.maximumActorSpeed = 2 * externalSpeed;
    ++options.neighbors.maximumActors;
    ++options.neighbors.maximumLeafActors;
    ++options.separation.maximumNeighbors;
    const auto intercepted = mode == ExternalCourse::interception;
    const auto cutoff =
        mode == ExternalCourse::lostTransfer ? std::optional{demo.physicalStep} : std::nullopt;
    LinearNeighbor neighbor(scene.definition().body,
                            {outside,
                             {330, 1},
                             331,
                             intercepted ? Vec3{1, 4, 2} : Vec3{2, 4, 12},
                             intercepted ? Vec3{0, 0, -externalSpeed} : Vec3{externalSpeed, 0, 0},
                             scene.definition().body,
                             Aabb::fromCorners({-32, -32, -32}, {32, 32, 32}),
                             cutoff,
                             options.neighbors,
                             options.population,
                             {frameRevision,
                              options.trackingError,
                              options.separation.maximumNeighbors,
                              options.separation.maximumScratchBytes,
                              options.separation.maximumSubdivision},
                             0});
    const auto delivery = mode == ExternalCourse::brake ? RegionalPassageDelivery::closeJointPort
                                                        : RegionalPassageDelivery::normal;
    RegionalPassage journey(scene,
                            demo,
                            options,
                            delivery,
                            memory,
                            mode == ExternalCourse::reference ? nullptr : &neighbor);
    require(journey.memberCount() == demo.lanes.size()
                && !journey.memberObservation(outside.value - 1),
            "the autonomous body is an observation, not a group member");
    bool revoked{}, held{}, appliedStop{};
    const auto frameLimit =
        static_cast<std::size_t>((8 * demo.phaseDuration + 4 * demo.maximumBrakeDuration)
                                 / demo.physicalStep * demo.passages);
    for (std::size_t frame = 0; frame < frameLimit; ++frame) {
        const auto before = journey.passageReport();
        const auto waitingBefore = *journey.memberObservation(2);
        if (mode == ExternalCourse::revoked && !revoked
            && before.observations.front().state.velocity != Vec3{}) {
            neighbor.revokeBounds();
            revoked = true;
        }
        journey.frame(demo.physicalStep);
        const auto report = journey.passageReport();
        const auto waiting = *journey.memberObservation(2);
        const auto external = neighbor.observe(waiting.time);
        require(external && !external->owner && external->body.value == outside.value
                    && external->time == waiting.time && external->state.velocity != Vec3{}
                    && report.regionalBytes <= demo.maximumRegionalBytes,
                "the outside actor follows its own clock law without a group command");
        if (!report.completedPassages && report.observations.front().state.velocity != Vec3{}
            && waiting.time <= demo.phaseDuration) {
            held = true;
            require(waiting.state.position == demo.lanes.back().spawn
                        && waiting.state.velocity == Vec3{},
                    "the local hold remains part of the admitted phase");
        }
        appliedStop = appliedStop || report.lastStop == ExecutionReceiptStatus::applied;
        if (report.phase == JourneyPhase::failed) {
            if (intercepted) {
                require(
                    report.problem.movement == MovementStatus::unsupported && !waiting.time
                        && !report.transfers && !report.protectedHold && !report.regionalBytes,
                    "the forecast intercepting the held pose rejects the passage before effects");
                return report;
            }
            if (mode == ExternalCourse::lostTransfer || revoked) {
                require(report.problem.movement == MovementStatus::stale
                            && report.problem.refusal == MovementRefusal::coverage
                            && report.protectedHold && report.residentBytes && !report.transfers
                            && !report.lastStop && !report.lastTransfer
                            && force_detail::sameObservation(waitingBefore, waiting),
                        "lost external evidence declines effects without inventing a stop");
                for (std::size_t member = 0; member < report.observations.size(); ++member)
                    require(force_detail::sameObservation(before.observations[member],
                                                          report.observations[member]),
                            "no body consumes a command after the evidence is lost");
                require(
                    mode == ExternalCourse::lostTransfer
                        ? waiting.time == demo.phaseDuration
                              && report.observations.front().state.velocity == Vec3{}
                        : waiting.time < demo.phaseDuration
                              && report.observations.front().state.velocity != Vec3{},
                    "sample loss preserves the admitted approach, promise revocation fences it");
                return report;
            }
            std::fprintf(stderr,
                         "external course mode=%u movement=%u refusal=%u time=%g\n",
                         unsigned(mode),
                         unsigned(report.problem.movement),
                         unsigned(report.problem.refusal),
                         waiting.time);
            break;
        }
        if (journey.finished())
            break;
    }
    const auto report = journey.passageReport();
    require((mode == ExternalCourse::reference || mode == ExternalCourse::clear
             || mode == ExternalCourse::brake)
                && journey.finished() && held && !report.regionalBytes && !report.protectedHold
                && appliedStop == (mode == ExternalCourse::brake),
            "finish the observed course and settle any independently proved stop");
    const auto last = *journey.memberObservation(2);
    const auto finalExternal = neighbor.observe(last.time);
    require(finalExternal && finalExternal->state.position.x > 2
                && last.state.position == demo.lanes.back().goal + demo.passageStride,
            "the autonomous body advances independently while the group reaches its goals");
    std::printf(
        "external course mode=%u population=%zu inputs=%zu regional=%zu nav=%llu host=%llu fallback=%llu\n",
        unsigned(mode),
        report.peakPopulationBytes,
        report.neighborInputBytes,
        report.peakRegionalBytes,
        static_cast<unsigned long long>(report.navigationWork),
        static_cast<unsigned long long>(report.physicalWork),
        static_cast<unsigned long long>(report.fallbackWork));
    return report;
}

void externalPassageCourses() {
    const auto reference = externalPassageCourse(ExternalCourse::reference);
    const auto clear = externalPassageCourse(ExternalCourse::clear);
    require(clear.peakRegionalBytes == reference.peakRegionalBytes
                && clear.peakPopulationBytes > reference.peakPopulationBytes
                && clear.navigationWork > reference.navigationWork
                && clear.physicalWork > reference.physicalWork,
            "the outside actor costs observation work while region residency stays the same");
    externalPassageCourse(ExternalCourse::interception);
    externalPassageCourse(ExternalCourse::lostTransfer);
    externalPassageCourse(ExternalCourse::revoked);
    externalPassageCourse(ExternalCourse::brake);
}

rgn::studio::RegionalPassageReport
rollingDetail(rgn::studio::SceneDomain domain, std::size_t passages, std::string_view scenario) {
    using namespace rgn::studio;
    auto& memory = *std::pmr::new_delete_resource();
    const RecastGroundBuilder ground;
    const SparseVolumeBuilder volume;
    const bool streamed = scenario.starts_with("streaming-");
    auto demo = regionalPassageSettings(domain, true, streamed);
    demo.passages = passages;
    if (scenario == "streaming-budget")
        demo.streaming->frameWork = 0;
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto coordination = defaultCoordinationSettings();
    coordination.population.horizon = demo.phaseDuration;
    coordination.simultaneous = true;
    const auto limit =
        static_cast<std::size_t>((4 * demo.phaseDuration / demo.physicalStep + 16) * passages);
    const auto reachWait = [&](RegionalPassage& journey) {
        for (std::size_t frame = 0; frame < limit; ++frame) {
            journey.frame(demo.physicalStep);
            const auto report = journey.passageReport();
            if (report.missingDetail) {
                require(report.phase == JourneyPhase::stopped
                            && report.itineraryStatus == SearchStatus::missingData
                            && report.problem.movement == MovementStatus::missingData
                            && report.completedPassages == demo.faultPassage
                            && report.transfers == 2 * demo.faultPassage && !report.protectedHold
                            && (streamed || !report.regionalBytes) && !report.routeBytes
                            && !report.observations[0].owner && !report.observations[1].owner
                            && report.observations[0].time == report.observations[1].time
                            && report.observations[0].state.velocity == Vec3{}
                            && report.observations[1].state.velocity == Vec3{},
                        "wait at a settled frontier without windows, detail or stale itinerary");
                return report;
            }
            require(report.phase != JourneyPhase::failed, "reach the missing detail frontier");
        }
        throw std::runtime_error("rolling detail wait not reached");
    };
    if (scenario == "rolling-detail-budget") {
        RegionalPassage measured(
            scene, demo, coordination, RegionalPassageDelivery::awaitDetail, memory);
        demo.navigationWork = reachWait(measured).navigationWork;
    }
    RegionalPassage journey(
        scene, demo, coordination, RegionalPassageDelivery::awaitDetail, memory);
    const auto waiting = reachWait(journey);
    const auto unchanged = [&](const RegionalPassageReport& report) {
        return force_detail::sameObservation(waiting.observations[0], report.observations[0])
               && force_detail::sameObservation(waiting.observations[1], report.observations[1])
               && report.completedPassages == waiting.completedPassages
               && report.navigationWork == waiting.navigationWork
               && report.physicalWork == waiting.physicalWork
               && report.regionalBytes == waiting.regionalBytes;
    };
    const auto missing = *waiting.missingDetail;
    auto stale = missing;
    ++stale.revision;
    for (std::size_t frame = 0; frame < limit; ++frame) {
        require(journey.publishAvailability(stale) == SearchSourceStatus::stale,
                "a mismatched publication cannot open the route");
        journey.frame(demo.physicalStep);
    }
    require(unchanged(journey.passageReport()) && !journey.report().backlog
                && journey.passageReport().missingDetail == missing,
            "wait frames neither poll the detail nor advance physical observations");
    const auto offeredAt = std::chrono::steady_clock::now();
    require(journey.publishAvailability(missing) == SearchSourceStatus::ready
                && journey.publishAvailability(missing) == SearchSourceStatus::stale
                && unchanged(journey.passageReport()),
            "an offer never advances the physical observations");
    if (scenario == "rolling-detail-cancel" || scenario == "streaming-cancel") {
        if (streamed) {
            for (std::size_t frame = 0; frame < limit; ++frame) {
                journey.frame(demo.physicalStep);
                if (journey.passageReport().streaming->submissions)
                    break;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            require(journey.passageReport().streaming->submissions == 1
                        && journey.passageReport().streaming->publications == 0,
                    "cancel an admitted job before its owner publishes the detail");
        }
        require(journey.request(JourneyAction::interrupt), "cancel the waiting course");
        journey.frame(demo.physicalStep);
        require(journey.passageReport().detailCancelled && unchanged(journey.passageReport())
                    && !journey.passageReport().missingDetail
                    && journey.publishAvailability(missing) == SearchSourceStatus::stale,
                "cancelled detail wait cannot restart the two bodies");
        if (streamed) {
            for (std::size_t frame = 0;
                 frame < limit && journey.passageReport().streaming->reservedBytes;
                 ++frame) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                journey.frame(demo.physicalStep);
            }
            const auto retired = *journey.passageReport().streaming;
            require(retired.publications == 0 && retired.acquisitions == 0 && retired.discarded == 1
                        && retired.reservedBytes == 0 && unchanged(journey.passageReport()),
                    "withdrawal discards the completion and releases its reservation");
        }
        return journey.passageReport();
    }
    if (streamed) {
        const auto deadline = offeredAt + std::chrono::seconds(5);
        while (journey.passageReport().missingDetail
               && journey.passageReport().phase == JourneyPhase::stopped
               && std::chrono::steady_clock::now() < deadline) {
            require(unchanged(journey.passageReport()), "waiting cannot consume a physical grant");
            journey.frame(demo.physicalStep);
            if (journey.passageReport().phase == JourneyPhase::stopped)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        const auto admitted = journey.passageReport();
        if (scenario == "streaming-budget") {
            require(admitted.phase == JourneyPhase::failed && unchanged(admitted)
                        && admitted.problem.movement == MovementStatus::workLimit
                        && !admitted.streaming->submissions && !admitted.streaming->reservedBytes,
                    "zero work refuses before queueing and preserves the settled state");
            return admitted;
        }
        require(admitted.phase == JourneyPhase::planning && unchanged(admitted)
                    && admitted.streaming->publications == 1 && !admitted.streaming->reservedBytes,
                "publication precedes physical preparation and resume");
        const auto wait = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now() - offeredAt);
        std::printf("streaming-availability frames=%zu wait_ns=%llu\n",
                    admitted.streaming->frames,
                    static_cast<unsigned long long>(wait.count()));
    }
    for (std::size_t frame = 0; frame < limit && !journey.finished()
                                && journey.passageReport().phase != JourneyPhase::failed;
         ++frame)
        journey.frame(demo.physicalStep);
    const auto report = journey.passageReport();
    if (scenario == "rolling-detail-budget") {
        require(report.phase == JourneyPhase::failed && unchanged(report)
                    && report.problem.movement == MovementStatus::workLimit,
                "the existing grant refuses the refresh before either body moves");
        return report;
    }
    require(journey.finished() && report.simultaneousPassages == passages
                && (streamed || report.detailBuilds == passages + 1)
                && report.transfers == 2 * passages && (streamed || !report.regionalBytes)
                && report.observations[0].time == 2 * demo.phaseDuration * passages
                && report.observations[0].time == report.observations[1].time,
            "the resumed itinerary keeps the prefix and completes all remaining passages");
    if (streamed) {
        const auto& streaming = *report.streaming;
        require(streaming.submissions == 1 && streaming.publications == 1
                    && streaming.acquisitions > 0 && streaming.constructionWork > 0
                    && streaming.peakBytes <= demo.streaming->cacheBytes
                    && streaming.controlBytes <= demo.streaming->controlBytes,
                "the resumed route consumes the bounded resident geometry");
        std::printf(
            "streaming-work owner=%llu construction=%llu owner_ns=%llu peak=%zu resident=%zu control=%zu\n",
            static_cast<unsigned long long>(streaming.ownerWork),
            static_cast<unsigned long long>(streaming.constructionWork),
            static_cast<unsigned long long>(streaming.maximumOwnerNanoseconds),
            streaming.peakBytes,
            streaming.residentBytes,
            streaming.controlBytes);
    }
    for (std::size_t member = 0; member < demo.lanes.size(); ++member)
        require(report.arrivals[member] && !report.observations[member].owner
                    && report.observations[member].state.position
                           == demo.lanes[member].goal
                                  + demo.passageStride * static_cast<double>(passages - 1),
                "each body confirms its original physical destination");
    std::printf(
        "rolling-detail passages=%zu wait_nav=%llu wait_host=%llu nav=%llu host=%llu peak=%zu builds=%zu detail_work=%llu\n",
        passages,
        static_cast<unsigned long long>(waiting.navigationWork),
        static_cast<unsigned long long>(waiting.physicalWork),
        static_cast<unsigned long long>(report.navigationWork),
        static_cast<unsigned long long>(report.physicalWork),
        report.peakRegionalBytes,
        report.detailBuilds,
        static_cast<unsigned long long>(report.detailWork));
    return report;
}

void handoffDetailQuota() {
    using namespace rgn::studio;
    constexpr auto domain = SceneDomain::ground;
    auto& memory = *std::pmr::new_delete_resource();
    const RecastGroundBuilder ground;
    const SparseVolumeBuilder volume;
    auto demo = regionalPassageSettings(domain, true);
    const auto prefix = rollingDetail(domain, demo.passages, "rolling-detail-cancel");
    demo.navigationWork = prefix.navigationWork;
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    auto coordination = defaultCoordinationSettings();
    coordination.population.horizon = demo.phaseDuration;
    coordination.simultaneous = true;
    RegionalPassage journey(scene, demo, coordination, RegionalPassageDelivery::normal, memory);
    const auto limit =
        static_cast<std::size_t>(4 * demo.phaseDuration / demo.physicalStep * demo.passages);
    for (std::size_t frame = 0; frame < limit && journey.report().phase != JourneyPhase::failed;
         ++frame)
        journey.frame(demo.physicalStep);
    const auto report = journey.passageReport();
    require(report.phase == JourneyPhase::failed && report.completedPassages == demo.faultPassage
                && report.problem.movement == MovementStatus::workLimit && !report.regionalBytes
                && !report.detailBytes && !report.residentBytes && !report.protectedHold
                && report.physicalWork == prefix.physicalWork
                && force_detail::sameObservation(prefix.observations[0], report.observations[0])
                && force_detail::sameObservation(prefix.observations[1], report.observations[1]),
            "a refused next preparation returns the bridge lease and keeps the confirmed prefix");
}

void groundCourse(std::string_view category) {
    using namespace rgn::studio;
    const auto run = [](std::size_t count, RegionalPassageDelivery delivery, bool quota = false) {
        return regionalCourse(count, delivery, quota, 0, {}, SceneDomain::ground);
    };
    if (category == "ground-course-residence") {
        const auto shortCourse = run(2, RegionalPassageDelivery::normal);
        const auto longCourse = run(8, RegionalPassageDelivery::normal);
        require(shortCourse.windows == longCourse.windows && shortCourse.detail == longCourse.detail
                    && shortCourse.combined == longCourse.combined
                    && shortCourse.summary < longCourse.summary && shortCourse.builds == 2
                    && longCourse.builds == 8 && longCourse.hits == 40,
                "longer Ground courses stream the same detail and windows under bounded residency");
        std::printf("ground-course windows=%zu detail=%zu combined=%zu summaries=%zu/%zu\n",
                    longCourse.windows,
                    longCourse.detail,
                    longCourse.combined,
                    shortCourse.summary,
                    longCourse.summary);
    } else if (category == "ground-course-unknown")
        (void)run(2, RegionalPassageDelivery::unknownOnce);
    else if (category == "ground-course-fallback")
        (void)run(2, RegionalPassageDelivery::exhaustDuringPassage);
    else if (category == "ground-course-quota")
        (void)run(2, RegionalPassageDelivery::normal, true);
}

void courseLocality() {
    using rgn::studio::RegionalPassageDelivery;
    constexpr std::size_t distantObstacles = 32;
    struct Reference {
        std::size_t passages;
        std::uint64_t detail, navigation, host;
    };
    // Measured exhaustive traversal with the same solids and arrival oracle.
    constexpr std::array references{Reference{2, 15588, 22392, 24475},
                                    Reference{8, 72432, 100482, 109039}};
    for (const auto baseline : references) {
        const auto passages = baseline.passages;
        const auto local = regionalCourse(passages, RegionalPassageDelivery::normal);
        const auto distant =
            regionalCourse(passages, RegionalPassageDelivery::normal, false, distantObstacles);
        require(local.windows == distant.windows && local.detail == distant.detail
                    && local.combined == distant.combined && local.builds == distant.builds
                    && local.hits == distant.hits,
                "distant solids leave local volumes and their leases unchanged");
        require(distant.detailWork < baseline.detail / 2 && distant.physical < baseline.host / 2
                    && distant.navigation < baseline.navigation && distant.indexBytes > 0
                    && distant.indexWork > 0,
                "reduce both traversals and repay index construction inside the navigation grant");
        std::printf(
            "course locality passages=%zu distant=%zu detail=%llu/%llu nav=%llu/%llu host=%llu/%llu index=%zu/%zu peak=%zu/%zu index_work=%llu/%llu\n",
            passages,
            distantObstacles,
            static_cast<unsigned long long>(local.detailWork),
            static_cast<unsigned long long>(distant.detailWork),
            static_cast<unsigned long long>(local.navigation),
            static_cast<unsigned long long>(distant.navigation),
            static_cast<unsigned long long>(local.physical),
            static_cast<unsigned long long>(distant.physical),
            local.indexBytes,
            distant.indexBytes,
            local.peakIndexBytes,
            distant.peakIndexBytes,
            static_cast<unsigned long long>(local.indexWork),
            static_cast<unsigned long long>(distant.indexWork));
    }
}

void boxIndexParity() {
    using rgn::studio::BoxIndex;
    using rgn::studio::BoxVolumeGeometry;
    auto& memory = *std::pmr::new_delete_resource();
    const auto box = [](Vec3 low, Vec3 high) { return *Aabb::fromCorners(low, high); };
    const std::array solids{box({0, 0, 0}, {1, 1, 1}),
                            box({1, 0, 0}, {2, 1, 1}),
                            box({0, 0, 0}, {2, 2, 2}),
                            box({0, 0, 0}, {2, 2, 2}),
                            box({3, 0, 0}, {3, 1, 1}),
                            box({-8, -2, -2}, {-6, 1, 1}),
                            box({5, 0, 0}, {7, 1, 1}),
                            box({9, 0, 0}, {11, 1, 1}),
                            box({16, 0, 0}, {18, 1, 1})};
    WorkBudget build(1000);
    const auto index = BoxIndex::build(solids, build, memory);
    require(index.has_value() && build.used() > solids.size(), "build a charged shared hierarchy");
    BoxVolumeGeometry indexed({}, solids, {1, 1}, &*index);
    BoxVolumeGeometry exhaustive({}, solids, {1, 1});
    for (const auto& query : {box({1, 0, 0}, {2, 2, 2}),
                              box({2, 0, 0}, {3, 1, 1}),
                              box({3, 0, 0}, {3, 1, 1}),
                              box({3.01, 0, 0}, {4, 1, 1}),
                              box({-9, -3, -3}, {19, 3, 3})}) {
        std::array<bool, solids.size()> visited{};
        WorkBudget work(1000);
        require(index->visitOverlapping(query,
                                        work,
                                        [&](const Aabb& solid) {
                                            const auto id =
                                                static_cast<std::size_t>(&solid - solids.data());
                                            require(id < visited.size() && !visited[id],
                                                    "visit every original solid at most once");
                                            visited[id] = true;
                                            return true;
                                        }),
                "visit complete under the grant");
        for (std::size_t id = 0; id < solids.size(); ++id)
            require(visited[id] == query.overlaps(solids[id]), "match exhaustive closed overlap");
        WorkContext context{work, memory};
        const auto expected = exhaustive.classify(query, context);
        const auto actual = indexed.classify(query, context);
        require(expected.status == VolumeStatus::ready && actual.status == VolumeStatus::ready
                    && expected.region == actual.region,
                "preserve free, mixed and blocked across touching and nested solids");
    }
    BoxBodyWorld reference(body, {1, 1}, {}, Vec3{.25, .25, .25}, false, 0, 6);
    reference.sceneObstacles = solids;
    auto accelerated = reference;
    accelerated.obstacleIndex = &*index;
    for (const auto& motion : {ForceMotion{{0, 4, 0}, {7, 0, 0}, {}, {}, 0},
                               ForceMotion{{3, .5, 0}, {}, {}, {}, 0},
                               ForceMotion{{-3, .5, 0}, {6, 0, 0}, {}, {}, 0}}) {
        ForceTrajectory path(motion, 0, 1);
        WorkBudget work(1000);
        WorkContext context{work, memory};
        const auto expected = reference.validateActual(body, path, context);
        const auto actual = accelerated.validateActual(body, path, context);
        require(expected.status != MovementStatus::workLimit && actual.status == expected.status
                    && actual.refusal == expected.refusal,
                "the same real body sweep keeps its collision decision");
    }
    QuotaResource quota(bytes, memory);
    WorkBudget partial(solids.size());
    require(!BoxIndex::build(solids, partial, quota) && partial.exhausted()
                && quota.resident() == 0,
            "abort an incomplete build and return its allocations");
    WorkBudget shortQuery(1);
    WorkContext restricted{shortQuery, memory};
    const auto incomplete = indexed.classify(solids[0], restricted);
    require(incomplete.status == VolumeStatus::workLimit
                && incomplete.region == VolumeRegion::unknown,
            "a truncated traversal cannot certify free or mixed space");
}

void compareCourses() {
    using rgn::studio::RegionalPassageDelivery;
    const auto shortCourse = regionalCourse(2, RegionalPassageDelivery::normal);
    const auto longCourse = regionalCourse(8, RegionalPassageDelivery::unknownOnce);
    require(shortCourse.windows == longCourse.windows && shortCourse.scratch == longCourse.scratch
                && shortCourse.detail == longCourse.detail
                && shortCourse.combined == longCourse.combined && shortCourse.detail > 0
                && shortCourse.combined > shortCourse.windows
                && shortCourse.summary < longCourse.summary
                && shortCourse.navigation < longCourse.navigation
                && shortCourse.physical < longCourse.physical,
            "only summary storage and cumulative work grow with route length");
    require(shortCourse.builds == 2 && longCourse.builds == 8
                && shortCourse.hits > shortCourse.builds && longCourse.hits > longCourse.builds
                && shortCourse.detailWork < longCourse.detailWork,
            "each native region is built once and shared across adjacent passages");
    for (const auto result : {shortCourse, longCourse})
        std::printf(
            "force-regional-course windows=%zu summary=%zu scratch_cap=%zu nav=%llu host=%llu detail=%zu combined=%zu builds=%zu hits=%zu detail_work=%llu\n",
            result.windows,
            result.summary,
            result.scratch,
            static_cast<unsigned long long>(result.navigation),
            static_cast<unsigned long long>(result.physical),
            result.detail,
            result.combined,
            result.builds,
            result.hits,
            static_cast<unsigned long long>(result.detailWork));
}

void editedRegionalDetail(rgn::studio::SceneDomain domain) {
    using namespace rgn::studio;
    using rgn::studio::navigation_detail::PassageMap;
    using rgn::studio::navigation_detail::PassageRegions;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    const auto demo = regionalPassageSettings(domain, true);
    const auto profile =
        domain == SceneDomain::ground ? defaultJourneySettings() : defaultVolumeJourneySettings();
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    WorkBudget work(profile.navigationWork);
    QuotaResource indexMemory(demo.maximumIndexBytes, memory);
    QuotaResource aggregate(demo.maximumRegionalBytes, memory);
    auto boxes = scene.definition().obstacles;
    const auto point = demo.lanes.front().spawn;
    boxes.push_back(*Aabb::fromCorners(point - Vec3{.75, .25, .75}, point + Vec3{.75, 2, .75}));
    const auto index = BoxIndex::build(boxes, work, indexMemory);
    require(bool(index), "stage the edited collision index under the existing quota");
    PassageMap map(scene, demo, profile, aggregate, 1);
    const auto old = map.detailRevision(0);
    const auto missing = map.missingDetail(1);
    auto world = makeSceneWorld(scene, profile, {1}, true);
    const auto model = MovementBuilder(profile.volume ? profile.volume->movement : profile.walk)
                           .build({106, 1})
                           .model;
    PassageRegions provider(map, 0, demo, profile, world, model);
    // The topology and first replacement detail both have sequence 2.
    const auto anchor = PassageMap::anchorOverride(0, 2);
    provider.replaceAnchors(
        anchor, provider.resting(point), provider.resting(demo.lanes.front().frontier));
    require(provider.load(anchor, work, memory).status == SearchSourceStatus::ready,
            "a revised anchor can load its original physical detail");
    auto detail = map.load(old, work);
    auto peer = map.borrowResident(old);
    require(detail.detail && detail.detail == peer && missing,
            "both clients own the same original regional detail");
    require(map.attachInitialObstacleIndex(*index) == SearchSourceStatus::stale,
            "an edited index cannot be installed as initial geometry");
    std::vector<Vec3> groundVertices;
    if (detail.detail->ground)
        groundVertices.assign(detail.detail->ground->vertices().begin(),
                              detail.detail->ground->vertices().end());
    else {
        WorkContext context{work, memory};
        const auto cell = detail.detail->volume->locate(point, context);
        require(cell.cell && cell.cell->region == VolumeRegion::free,
                "the old world has a free cell at the obstacle site");
    }
    const SourceRevision edited{scene.revision().identity, scene.revision().revision + 1};
    const auto resident = map.residentBytes();
    const auto used = work.used();
    detail.detail.reset();
    require(map.publishCollision(edited, *index) == SearchSourceStatus::memoryLimit
                && map.detailRevision(0) == old && map.borrowResident(old) == peer
                && map.residentBytes() == resident && work.used() == used,
            "one outstanding borrower preserves the original snapshot");
    peer.reset();
    require(map.publishCollision(edited, *index) == SearchSourceStatus::ready
                && !map.residentBytes() && work.used() == used,
            "publication follows the last lease and creates no detail implicitly");
    const auto fresh = map.detailRevision(0);
    const auto deferred = map.missingDetail(1);
    require(fresh != old && fresh != anchor && deferred && deferred != missing
                && map.publishCollision(edited, *index) == SearchSourceStatus::stale
                && map.load(old, work).status == SearchSourceStatus::stale
                && provider.load(anchor, work, memory).status == SearchSourceStatus::stale
                && map.publishDetail(*missing) == SearchSourceStatus::stale
                && map.load(*deferred, work).status == SearchSourceStatus::missingData
                && map.publishDetail(*deferred) == SearchSourceStatus::ready && work.used() == used,
            "old detail and deferred tickets cannot reappear in the edited world");
    auto revised = map.load(fresh, work);
    if (!revised.detail)
        std::fprintf(stderr,
                     "edited regional detail domain=%u status=%u peak=%zu credits=%llu\n",
                     unsigned(domain),
                     unsigned(revised.status),
                     map.peakBytes(),
                     static_cast<unsigned long long>(work.used()));
    require(revised.detail && map.borrowResident(fresh) == revised.detail,
            "rebuild one edited detail for both clients");
    if (revised.detail->ground)
        require(revised.detail->ground->revision() == fresh
                    && !std::ranges::equal(revised.detail->ground->vertices(), groundVertices),
                "Ground rasterizes the replacement collision geometry");
    else {
        WorkContext context{work, memory};
        const auto cell = revised.detail->volume->locate(point, context);
        require(revised.detail->volume->revision() == fresh && cell.cell
                    && cell.cell->region != VolumeRegion::free,
                "Volume no longer certifies the edited cell as free");
    }
    revised.detail.reset();
    map.retireExpired();
    const auto restored = map.detailRevision(1);
    require(!aggregate.resident()
                && map.publishCollision({edited.identity, edited.revision + 1}, *index)
                       == SearchSourceStatus::ready
                && map.detailRevision(1) != restored && !map.missingDetail(1),
            "another collision publication invalidates already restored detail without hiding it");
}

void equivalentRegionalDetail(rgn::studio::SceneDomain domain) {
    using namespace rgn::studio;
    using rgn::studio::navigation_detail::PassageMap;
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto demo = regionalPassageSettings(domain, true);
    demo.passages = 3;
    const auto profile =
        domain == SceneDomain::ground ? defaultJourneySettings() : defaultVolumeJourneySettings();
    const PreviewScene scene(regionalCoursePreview(domain, demo),
                             {ground, volume},
                             {1, 1},
                             memory,
                             PreviewNavigation::regional);
    WorkBudget work(profile.navigationWork);
    QuotaResource indexMemory(demo.maximumIndexBytes, memory);
    QuotaResource aggregate(demo.maximumRegionalBytes, memory);
    const auto index = BoxIndex::build(scene.definition().obstacles, work, indexMemory);
    require(bool(index), "stage the next collision snapshot");
    PassageMap map(scene, demo, profile, aggregate, demo.passages);
    const auto lastTile = map.detailRevision(demo.passages - 1);
    const auto missing = map.detailRevision(demo.passages);
    auto first = map.load(lastTile, work);
    require(first.detail && map.builds() == 1, "build the final physical tile once");
    const auto beforeMissing = work.used();
    require(map.load(missing, work).status == SearchSourceStatus::missingData
                && !map.borrowResident(missing) && work.used() == beforeMissing,
            "the resident physical tile cannot reveal an unavailable window");
    require(map.publishDetail(missing) == SearchSourceStatus::ready
                && map.load(missing, work).status == SearchSourceStatus::stale,
            "publishing the window invalidates its old ticket");
    const auto terminal = map.detailRevision(demo.passages);
    WorkBudget empty(0);
    require(map.load(terminal, empty).status == SearchSourceStatus::workLimit
                && !map.borrowResident(terminal),
            "an equivalent window needs its own successful acquisition");
    auto second = map.load(terminal, work);
    require(second.detail == first.detail && map.builds() == 1 && map.hits() == 1
                && map.borrowResident(terminal) == second.detail,
            "both tickets use one physical detail");
    const auto physicalRevision = [](const auto& detail) {
        return detail->ground ? detail->ground->revision() : detail->volume->revision();
    };
    require(physicalRevision(second.detail) == lastTile,
            "publishing availability does not change the physical tile revision");
    first.detail.reset();
    require(!map.borrowResident(lastTile) && map.borrowResident(terminal) == second.detail,
            "retiring the first logical lease frees its ring slot");
    auto other = map.load(map.detailRevision(0), work);
    require(other.detail && other.detail != second.detail && map.builds() == 2,
            "a distinct tile can take the freed slot while the alias remains live");
    const SourceRevision edited{scene.revision().identity, scene.revision().revision + 1};
    other.detail.reset();
    require(map.publishCollision(edited, *index) == SearchSourceStatus::memoryLimit,
            "the alias independently holds the collision snapshot");
    second.detail.reset();
    require(map.publishCollision(edited, *index) == SearchSourceStatus::ready
                && !aggregate.resident() && !map.borrowResident(terminal)
                && map.load(lastTile, work).status == SearchSourceStatus::stale,
            "publishing the replacement invalidates both former tickets");
    second = map.load(map.detailRevision(demo.passages), work);
    first = map.load(map.detailRevision(demo.passages - 1), work);
    require(second.detail && second.detail == first.detail && map.builds() == 3
                && physicalRevision(second.detail) == map.detailRevision(demo.passages - 1),
            "acquiring the terminal first also shares one detail in the new epoch");
}

void nativeDetails() {
    using namespace rgn::studio;
    using rgn::studio::navigation_detail::PassageMap;
    editedRegionalDetail(SceneDomain::ground);
    editedRegionalDetail(SceneDomain::volume);
    equivalentRegionalDetail(SceneDomain::ground);
    equivalentRegionalDetail(SceneDomain::volume);
    auto& memory = *std::pmr::new_delete_resource();
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    const PreviewScene scene(regionalPassagePreview(), {ground, volume}, {1, 1}, memory);
    auto demo = regionalPassageSettings();
    demo.passages = 3;
    QuotaResource aggregate(demo.maximumRegionalBytes, memory);
    const auto profile = rgn::studio::defaultVolumeJourneySettings();
    PassageMap map(scene, demo, profile, aggregate);
    WorkBudget work(defaultVolumeJourneySettings().navigationWork);
    auto first = map.load(PassageMap::at(0), work);
    auto shared = map.load(PassageMap::at(0), work);
    require(first.detail && first.detail == shared.detail && map.builds() == 1 && map.hits() == 1
                && first.detail->volume->statistics().cells > 1,
            "both clients borrow the same sparse native detail, not anchor placeholders");
    const auto retained = map.residentBytes();
    const auto beforeBorrow = work.used();
    auto borrowed = map.borrowResident(PassageMap::at(0));
    require(borrowed == first.detail && map.residentBytes() == retained
                && work.used() == beforeBorrow
                && !map.borrowResident({PassageMap::at(0).identity, 2})
                && !map.borrowResident(PassageMap::at(2)),
            "a bridge borrows only the resident exact revision without work or allocation");
    borrowed.reset();
    const auto blocked = map.load(PassageMap::at(2), work);
    require(!blocked.detail && blocked.status == SearchSourceStatus::memoryLimit
                && map.residentBytes() == retained && first.detail == shared.detail,
            "a live slot refuses replacement without invalidating its borrowers");
    first.detail.reset();
    map.retireExpired();
    require(map.residentBytes() == retained, "one remaining client pins the entire native volume");
    shared.detail.reset();
    map.retireExpired();
    require(map.residentBytes() == 0 && aggregate.resident() == 0,
            "the last borrower and weak control return the combined allocation");
    auto next = map.load(PassageMap::at(2), work);
    require(next.detail && next.detail->volume->revision() == PassageMap::at(2)
                && map.builds() == 2,
            "a released slot accepts a new immutable regional identity");
    next.detail.reset();
    map.retireExpired();
    PassageMap deferred(scene, demo, profile, aggregate, 1);
    const auto unpublished = PassageMap::at(1);
    const auto beforePublication = work.used();
    require(deferred.missingDetail(1) == unpublished
                && deferred.load(unpublished, work).status == SearchSourceStatus::missingData
                && work.used() == beforePublication && !deferred.residentBytes(),
            "unpublished detail fails before work or allocation");
    require(deferred.publishDetail(unpublished) == SearchSourceStatus::ready
                && deferred.load(unpublished, work).status == SearchSourceStatus::stale,
            "publication leaves the old regional revision stale");
    const auto published = deferred.detailRevision(1);
    auto restored = deferred.load(published, work);
    require(published != unpublished && restored.detail
                && restored.detail->volume->revision() == unpublished,
            "the published ticket leases the unchanged physical revision");
    restored.detail.reset();
    deferred.retireExpired();
    auto limited = demo;
    limited.maximumDetailBytes = retained - 1;
    PassageMap narrow(scene, limited, profile, aggregate);
    const auto refused = narrow.load(PassageMap::at(0), work);
    narrow.retireExpired();
    require(!refused.detail && refused.status == SearchSourceStatus::memoryLimit
                && narrow.residentBytes() == 0 && aggregate.resident() == 0,
            "the detail quota includes payload and shared control and releases failed builds");
    for (const bool detailLimit : {false, true}) {
        auto caps = regionalPassageSettings();
        if (detailLimit)
            caps.maximumDetailBytes = 1;
        else
            caps.maximumRegionalBytes = 1;
        auto coordination = defaultCoordinationSettings();
        coordination.population.horizon = caps.phaseDuration;
        RegionalPassage passage(scene, caps, coordination, RegionalPassageDelivery::normal, memory);
        passage.frame(caps.physicalStep);
        const auto report = passage.passageReport();
        require(
            report.phase == JourneyPhase::failed
                && report.problem.movement == MovementStatus::memoryLimit && report.detailBytes == 0
                && report.regionalBytes == 0 && !report.observations[0].owner
                && !report.observations[1].owner && report.physicalWork == 0,
            "detail and combined regional quotas refuse before effects with no retained leases");
    }
}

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

void restart() {
    const rgn::RecastGroundBuilder ground;
    const rgn::SparseVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    const rgn::studio::PreviewScene scene(
        rgn::studio::regionalRecoveryPreview(), {ground, volume}, {1, 1}, memory);
    const auto demo = rgn::studio::regionalRecoverySettings();
    auto narrow = demo;
    narrow.maximumJointBytes = 1;
    rgn::studio::RegionalJourney limited(scene, narrow, .25, memory);
    limited.frame(demo.physicalStep);
    require(limited.report().phase == rgn::studio::JourneyPhase::failed
                && limited.report().source == SearchSourceStatus::memoryLimit
                && limited.report().physicalWork == 0 && !limited.view().observation.owner,
            "a tiny window quota refuses the development route before effects");
    for (const bool cancel : {false, true}) {
        rgn::studio::RegionalJourney journey(scene, demo, .25, memory);
        std::optional<SourceRevision> original;
        bool queued = false, sawConfirmedStop = false, sawReplacement = false;
        std::uint64_t navigation = 0, physical = 0;
        for (unsigned frame = 0; frame < 256; ++frame) {
            journey.frame(demo.physicalStep);
            const auto report = journey.report();
            const auto view = journey.view();
            require(report.regional && report.recovery && report.navigationWork >= navigation
                        && report.physicalWork >= physical,
                    "the shared Studio control retains both cumulative grants");
            navigation = report.navigationWork;
            physical = report.physicalWork;
            if (report.regional->directClosed) {
                require(view.closedRegionalGuide.size() == 1, "closed direct guide stays visible");
                if (cancel && !queued) {
                    require(journey.request(rgn::studio::JourneyAction::interrupt),
                            "cancel the regional intent at the observed frontier");
                    queued = true;
                }
            }
            if (view.observation.owner && !original)
                original = view.observation.owner;
            if (report.recovery->stop) {
                require(view.steeringTarget
                            && view.steeringTarget->position
                                   == report.recovery->stop->state.position,
                        "the stop marker uses the physical observation");
                if (!view.observation.owner && report.phase == rgn::studio::JourneyPhase::planning)
                    sawConfirmedStop = true;
            }
            if (view.observation.owner && view.observation.owner != original) {
                require(sawConfirmedStop && report.regional->alternateSelected,
                        "the replacement owner follows the confirmed stop and alternate plan");
                sawReplacement = true;
            }
            if (report.phase == rgn::studio::JourneyPhase::failed
                || report.phase == rgn::studio::JourneyPhase::stopped || journey.finished())
                break;
        }
        const auto report = journey.report();
        const auto observed = journey.view().observation;
        if (report.phase == rgn::studio::JourneyPhase::failed)
            std::fprintf(stderr,
                         "regional journey: %.*s, issue=%d movement=%d source=%d\n",
                         static_cast<int>(report.problem.size()),
                         report.problem.data(),
                         static_cast<int>(report.execution.issue),
                         static_cast<int>(report.execution.movement),
                         static_cast<int>(report.source));
        require(!observed.owner && report.regional->residentBytes == 0
                    && report.regional->peakResidentBytes > 0,
                "physical release retires the bounded windows");
        if (cancel) {
            require(queued && report.phase == rgn::studio::JourneyPhase::stopped
                        && report.recovery->phase == rgn::studio::JourneyRecoveryPhase::cancelled
                        && !report.regional->alternateSelected && !journey.finished(),
                    "cancelled regional intent settles without publishing arrival");
        } else {
            require(
                journey.finished() && sawReplacement && report.regional->alternateObserved
                    && (observed.state.position - scene.definition().goal).length() <= 1e-7,
                "the window controller traverses the distinct port and reaches the original goal");
            std::printf("studio-regional-restart navigation=%llu physical=%llu peak_windows=%zu\n",
                        static_cast<unsigned long long>(navigation),
                        static_cast<unsigned long long>(physical),
                        report.regional->peakResidentBytes);
        }
    }
}

void regionalAvailability(std::string_view scenario) {
    using namespace rgn::studio;
    const RecastGroundBuilder ground;
    const SparseVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    const PreviewScene scene(regionalRecoveryPreview(), {ground, volume}, {1, 1}, memory);
    auto demo = regionalRecoverySettings();
    const auto reachWait = [&](RegionalJourney& journey, bool early) {
        bool published{}, braking{};
        for (std::size_t frame = 0; frame < 256; ++frame) {
            journey.frame(demo.physicalStep);
            const auto report = journey.report();
            const auto observed = journey.view().observation;
            if (report.recovery->phase == JourneyRecoveryPhase::braking)
                braking = true;
            if (early && !published && report.regional->missingDetail && observed.owner) {
                const auto revision = *report.regional->missingDetail;
                require(journey.publishAvailability(revision) == SearchSourceStatus::ready
                            && journey.publishAvailability(revision) == SearchSourceStatus::stale
                            && force_detail::sameObservation(observed, journey.view().observation)
                            && journey.report().navigationWork == report.navigationWork,
                        "early publication changes no physical observation or search");
                published = true;
            }
            if (report.recovery->phase == JourneyRecoveryPhase::waitingForDetail) {
                require(braking && published == early && report.regional->missingDetail
                            && report.source == SearchSourceStatus::missingData
                            && report.recovery->stop && !observed.owner
                            && observed.state.velocity == Vec3{} && !report.regional->residentBytes
                            && !report.backlog,
                        "the confirmed stop releases both windows before waiting");
                return report;
            }
            require(report.phase != JourneyPhase::failed, "reach the explicit regional wait");
        }
        throw std::runtime_error("regional wait was never reached");
    };
    if (scenario == "availability-budget") {
        RegionalJourney measured(scene, demo, .25, memory, RegionalRecoveryMode::awaitAvailability);
        demo.navigationWork = reachWait(measured, false).navigationWork;
    }
    RegionalJourney journey(scene, demo, .25, memory, RegionalRecoveryMode::awaitAvailability);
    const bool early = scenario == "availability-early";
    const auto waiting = reachWait(journey, early);
    const auto stopped = journey.view().observation;
    const auto missing = *waiting.regional->missingDetail;
    if (!early) {
        auto stale = missing;
        --stale.revision;
        for (std::size_t frame = 0; frame < demo.availabilityWaitFrames; ++frame) {
            require(journey.publishAvailability(stale) == SearchSourceStatus::stale,
                    "ignore a notification for an old missing revision");
            journey.frame(demo.physicalStep);
        }
        const auto unchanged = journey.report();
        require(unchanged.recovery->phase == JourneyRecoveryPhase::waitingForDetail
                    && unchanged.navigationWork == waiting.navigationWork
                    && unchanged.physicalWork == waiting.physicalWork && !unchanged.backlog
                    && !unchanged.regional->residentBytes
                    && force_detail::sameObservation(stopped, journey.view().observation),
                "waiting spends no credits, retains no window and adds no catch-up time");
        require(journey.publishAvailability(missing) == SearchSourceStatus::ready
                    && journey.publishAvailability(missing) == SearchSourceStatus::stale,
                "only the first matching publication makes the source available");
    }
    if (scenario == "availability-cancel") {
        require(journey.request(JourneyAction::interrupt), "cancel the stopped intent");
        journey.frame(demo.physicalStep);
        require(journey.report().recovery->phase == JourneyRecoveryPhase::cancelled
                    && journey.report().navigationWork == waiting.navigationWork
                    && !journey.report().regional->missingDetail
                    && journey.publishAvailability(missing) == SearchSourceStatus::stale
                    && force_detail::sameObservation(stopped, journey.view().observation),
                "cancellation wins even after the publication was queued");
        return;
    }
    journey.frame(demo.physicalStep);
    require(journey.report().recovery->phase == JourneyRecoveryPhase::replanning
                && journey.report().navigationWork == waiting.navigationWork
                && force_detail::sameObservation(stopped, journey.view().observation),
            "dispatch the event only after the observation and receipts have settled");
    journey.frame(demo.physicalStep);
    if (scenario == "availability-budget") {
        const auto refused = journey.report();
        require(refused.phase == JourneyPhase::failed
                    && refused.source == SearchSourceStatus::workLimit
                    && refused.navigation.issue == NavigationIssue::workLimit
                    && refused.navigationWork == waiting.navigationWork
                    && !refused.regional->residentBytes
                    && force_detail::sameObservation(stopped, journey.view().observation),
                "the exhausted original grant refuses the refresh before loading or movement");
        return;
    }
    for (std::size_t frame = 0;
         frame < 256 && !journey.finished() && journey.report().phase != JourneyPhase::failed;
         ++frame)
        journey.frame(demo.physicalStep);
    const auto arrived = journey.report();
    const auto final = journey.view().observation;
    require(journey.finished() && !final.owner && !arrived.regional->residentBytes
                && (final.state.position - scene.definition().goal).length() <= 1e-7,
            "the returned detail allows physical arrival at the same destination");
    std::printf(
        "studio-regional-availability nav_wait=%llu host_wait=%llu nav=%llu host=%llu peak=%zu\n",
        static_cast<unsigned long long>(waiting.navigationWork),
        static_cast<unsigned long long>(waiting.physicalWork),
        static_cast<unsigned long long>(arrived.navigationWork),
        static_cast<unsigned long long>(arrived.physicalWork),
        arrived.regional->peakResidentBytes);
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 5 && std::string_view(argv[1]) == "profile-course") {
            const std::string_view domain = argv[2], bodies = argv[3], length = argv[4];
            std::size_t members{}, passages{};
            const auto bodyCount =
                std::from_chars(bodies.data(), bodies.data() + bodies.size(), members);
            const auto passageCount =
                std::from_chars(length.data(), length.data() + length.size(), passages);
            if ((domain != "ground" && domain != "volume") || bodyCount.ec != std::errc{}
                || bodyCount.ptr != bodies.data() + bodies.size() || passageCount.ec != std::errc{}
                || passageCount.ptr != length.data() + length.size()
                || (members != 3 && members != 8 && members != 16)
                || (passages != 2 && passages != 8))
                return 2;
            scaledCourse(domain == "ground" ? rgn::studio::SceneDomain::ground
                                            : rgn::studio::SceneDomain::volume,
                         members,
                         {},
                         false,
                         ScaledCourseLength{passages, {}});
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view name = argv[1];
        if (name == "handoff")
            handoff();
        else if (name == "coordinated")
            coordinatedPassage(CoordinatedPassage::applied);
        else if (name == "coordinated-unknown")
            coordinatedPassage(CoordinatedPassage::unknown);
        else if (name == "coordinated-refusals") {
            for (const auto scenario : {CoordinatedPassage::revoked,
                                        CoordinatedPassage::conflict,
                                        CoordinatedPassage::stale})
                coordinatedPassage(scenario);
        } else if (name == "revoked")
            revoked();
        else if (name == "paired-refusals")
            coordinatedPassage(CoordinatedPassage::pairedRefusals);
        else if (name == "paired-frontier") {
            const auto required = pairedFrontier();
            require(required > 1, "measure the complete frontier staging cost");
            require(pairedFrontier(required - 1) == required,
                    "the rejected preparation leaves the original frontier work unchanged");
        } else if (name == "paired-unknown")
            coordinatedPassage(CoordinatedPassage::pairedUnknown);
        else if (name == "brake-refusal")
            brakeRefusal();
        else if (name == "drift")
            drift();
        else if (name == "restart")
            restart();
        else if (name == "paired-decline")
            coordinatedPassage(CoordinatedPassage::pairedDecline);
        else if (name == "paired-stop")
            coordinatedPassage(CoordinatedPassage::pairedStop);
        else if (name == "joint-regional-ground")
            jointRegional(true);
        else if (name == "joint-regional-volume")
            jointRegional(false);
        else if (name == "joint-regional-conflict")
            jointRegional(false, true);
        else if (name == "bound-regional-group") {
            boundRegionalGroup(false);
            boundRegionalGroup(true);
        } else if (name == "joint-course-ground")
            compareJointCourses(rgn::studio::SceneDomain::ground);
        else if (name == "joint-course-volume")
            compareJointCourses(rgn::studio::SceneDomain::volume);
        else if (name == "joint-course-conflict")
            (void)jointCourse(rgn::studio::SceneDomain::ground, 2, false);
        else if (name == "joint-course-quota")
            (void)jointCourse(rgn::studio::SceneDomain::ground, 2, true, true);
        else if (name == "joint-course-triple")
            compareTripleCourses();
        else if (name == "joint-course-scale-ground")
            compareScaledCourses(rgn::studio::SceneDomain::ground);
        else if (name == "joint-course-scale-volume")
            compareScaledCourses(rgn::studio::SceneDomain::volume);
        else if (name == "joint-course-long-ground")
            compareLongCourses(rgn::studio::SceneDomain::ground);
        else if (name == "joint-course-long-volume")
            compareLongCourses(rgn::studio::SceneDomain::volume);
        else if (name == "joint-course-long-ground-work-limit") {
            scaledCourse(
                rgn::studio::SceneDomain::ground, 8, {}, false, ScaledCourseLength{32, 16});
            // This smaller fixture grant still reaches the delayed receipt
            // and stops before the last passage with topology reuse active.
            constexpr std::uint64_t limitedGrant = 3'500'000;
            scaledCourse(rgn::studio::SceneDomain::ground,
                         8,
                         {},
                         false,
                         ScaledCourseLength{32, 16, limitedGrant, true});
        } else if (name == "joint-course-scale-conflict") {
            scaledCourse(rgn::studio::SceneDomain::ground, 8, {}, true);
            scaledCourse(rgn::studio::SceneDomain::volume, 8, {}, true);
        } else if (name == "joint-course-partial")
            comparePartialCourses();
        else if (name == "partial-brake-course")
            partialBrakeCourses();
        else if (name == "external-course")
            externalPassageCourses();
        else if (name == "joint-edit-ground")
            jointCollisionEdit(rgn::studio::SceneDomain::ground, JointEditCase::clear);
        else if (name == "joint-edit-volume")
            jointCollisionEdit(rgn::studio::SceneDomain::volume, JointEditCase::clear);
        else if (name == "joint-edit-collision")
            jointCollisionEdit(rgn::studio::SceneDomain::ground, JointEditCase::collision);
        else if (name == "joint-edit-connector-refused")
            jointCollisionEdit(rgn::studio::SceneDomain::ground, JointEditCase::blockedConnector);
        else if (name == "joint-edit-quota")
            jointCollisionEdit(rgn::studio::SceneDomain::volume, JointEditCase::quota);
        else if (name == "joint-brake-ground")
            jointBrakeCourse(rgn::studio::SceneDomain::ground);
        else if (name == "joint-brake-volume")
            jointBrakeCourse(rgn::studio::SceneDomain::volume);
        else if (name == "joint-brake-quota")
            jointBrakeCourse(rgn::studio::SceneDomain::ground, true);
        else if (name == "joint-brake-coverage")
            jointRegional(false, false, true);
        else if (name.starts_with("availability-"))
            regionalAvailability(name);
        else if (name == "rolling-detail-ground" || name == "rolling-detail-volume") {
            const auto domain = name == "rolling-detail-ground" ? rgn::studio::SceneDomain::ground
                                                                : rgn::studio::SceneDomain::volume;
            const auto shorter = rollingDetail(domain, 2, name);
            const auto longer = rollingDetail(domain, 8, name);
            require(longer.peakRegionalBytes <= shorter.peakRegionalBytes
                        && shorter.navigationWork < longer.navigationWork,
                    "the deferred detail does not grow the regional peak with course length");
        } else if (name == "rolling-detail-cancel" || name == "rolling-detail-budget")
            (void)rollingDetail(rgn::studio::SceneDomain::ground, 2, name);
        else if (name == "streaming-ground" || name == "streaming-volume") {
            const auto domain = name == "streaming-ground" ? rgn::studio::SceneDomain::ground
                                                           : rgn::studio::SceneDomain::volume;
            const auto reference = rollingDetail(domain, 2, "reference");
            const auto streamed = rollingDetail(domain, 2, name);
            require(reference.arrivals == streamed.arrivals
                        && reference.transfers == streamed.transfers
                        && reference.physicalWork == streamed.physicalWork,
                    "the paired runs reach the same physical outcome at the same simulated times");
        } else if (name == "streaming-cancel" || name == "streaming-budget")
            (void)rollingDetail(rgn::studio::SceneDomain::ground, 2, name);
        else if (name == "passage-fallback")
            passageFallback(false);
        else if (name == "passage-fallback-refused")
            passageFallback(true);
        else if (name.starts_with("ground-course-"))
            groundCourse(name);
        else if (name == "closure-ground") {
            regionalClosure(rgn::studio::SceneDomain::ground);
            regionalClosure(rgn::studio::SceneDomain::ground, false, false, 8);
        } else if (name == "closure-volume")
            regionalClosure(rgn::studio::SceneDomain::volume);
        else if (name == "closure-unavailable")
            regionalClosure(rgn::studio::SceneDomain::ground, true);
        else if (name == "closure-stale")
            regionalClosure(rgn::studio::SceneDomain::volume, false, true);
        else if (name == "course-residence")
            compareCourses();
        else if (name == "course-locality")
            courseLocality();
        else if (name == "course-index-quota")
            (void)regionalCourse(2, rgn::studio::RegionalPassageDelivery::normal, false, 32, 1);
        else if (name == "box-index")
            boxIndexParity();
        else if (name == "native-details")
            nativeDetails();
        else if (name == "handoff-detail-quota")
            handoffDetailQuota();
        else if (name == "course-fallback")
            (void)regionalCourse(4, rgn::studio::RegionalPassageDelivery::exhaustDuringPassage);
        else if (name == "course-quota") {
            (void)regionalCourse(2, rgn::studio::RegionalPassageDelivery::normal, true);
            (void)regionalCourse(8, rgn::studio::RegionalPassageDelivery::normal, true);
        } else if (name == "passage-order") {
            serializedPassage(rgn::studio::RegionalPassageDelivery::normal);
            serializedPassage(rgn::studio::RegionalPassageDelivery::normal, true);
        } else if (name == "passage-unknown")
            serializedPassage(rgn::studio::RegionalPassageDelivery::unknownOnce);
        else if (name == "passage-revoked")
            serializedPassage(rgn::studio::RegionalPassageDelivery::revokeBeforeTransfer);
        else if (name == "passage-quota")
            serializedPassage(rgn::studio::RegionalPassageDelivery::normal, false, true);
        else
            return 2;
        std::printf("Studio regional force %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Studio regional force: %s\n", error.what());
        return 1;
    }
}
