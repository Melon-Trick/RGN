// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include "support/box_world.h"
#include "support/tracking_resource.h"
#include "simulation/force_host.h"
#include <array>
#include <cstdio>
#include <functional>
#include <limits>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
constexpr std::uint64_t credits = 100000000;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Chain final : MovementSource {
    SourceRevision version{22, 1};
    std::array<MovementState, 4> states{{{{0, 2, 0}, {}, {}, 0},
                                         {{2, 2, 0}, {}, {}, 0},
                                         {{4, 2, 0}, {}, {}, 0},
                                         {{6, 2, 0}, {}, {}, 0}}};
    std::shared_ptr<const MovementModel> model =
        MovementBuilder()
            .kinematics({20, 40, 20, 20}, MovementMetric::spatial)
            .objective({1, 1, 0})
            .contacts(MovementContact::endpointSupport, EndpointSupport::forbidden)
            .velocityTransfer({})
            .controlAcceleration(20)
            .build({20, 1})
            .model;
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementNodeResult state(SearchState id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        return id.value < states.size()
                   ? MovementNodeResult{SearchSourceStatus::ready, states[id.value]}
                   : MovementNodeResult{SearchSourceStatus::invalid, {}};
    }
    MovementLookup describe(SearchAction id, WorkContext& c) override {
        if (!c.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= 3)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready,
                MovementTransition{{id.value},
                                   {id.value + 1},
                                   id,
                                   model,
                                   {states[id.value], states[id.value + 1], {1}, 2}}};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& sink, WorkContext& c) override {
        if (id.value >= 3)
            return SearchSourceStatus::ready;
        auto edge = describe({id.value}, c);
        if (edge.transition)
            sink.offer(*edge.transition);
        return edge.status;
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& sink, WorkContext& c) override {
        if (id.value == 0 || id.value >= 4)
            return SearchSourceStatus::ready;
        auto edge = describe({id.value - 1}, c);
        if (edge.transition)
            sink.offer(*edge.transition);
        return edge.status;
    }
    SearchPresence presence(SearchState id, WorkContext&) override {
        return {SearchSourceStatus::ready, id.value < 4};
    }
};
struct RetiringResource final : std::pmr::memory_resource {
    rgn_tests::TrackingResource tracked;
    std::function<void()> onRetire;
    void* watch{};
    void* do_allocate(std::size_t n, std::size_t a) override {
        return tracked.allocate(n, a);
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        const bool watched = p == watch;
        tracked.deallocate(p, n, a);
        if (watched && onRetire) {
            watch = nullptr;
            onRetire();
        }
    }
    bool do_is_equal(const std::pmr::memory_resource& r) const noexcept override {
        return this == &r;
    }
};
NavigationConfiguration config(bool session,
                               std::string_view strategy = smoothingAlgorithms::greedyShortcut,
                               std::size_t attempts = 64,
                               bool useChain = false) {
    NavigationSettings settings{
        std::string(session ? searchAlgorithms::lpaStar : searchAlgorithms::aStar),
        {32, 32, 1 << 20},
        {1 << 16, 1e-7, 1e-7},
        {32, 1 << 18, 1 << 18},
        {1e-6, 1e-6, 1e-6, .125, 1 << 16},
        1 << 18};
    settings.incremental = NavigationIncrementalResources{1 << 18, 32};
    settings.smoothing =
        SmoothingSettings{std::string(strategy), attempts, 32, 4, 32, 1 << 18, 1 << 18};
    if (useChain) {
        settings.smoothing->strategy.clear();
        settings.smoothing->chain = {std::string(strategy), "host.finish"};
        settings.smoothing->maximumPasses = settings.smoothing->chain.size();
    }
    auto made = NavigationConfigurationBuilder()
                    .common(settings, {60, 1})
                    .requestPolicy({})
                    .resolve({61, 1}, 128);
    require(bool(made.configuration), "configuration");
    return std::move(*made.configuration);
}
struct Fixture {
    RetiringResource memory;
    std::shared_ptr<Chain> source = std::make_shared<Chain>();
    std::shared_ptr<rgn_tests::BoxWorld> current = std::make_shared<rgn_tests::BoxWorld>(),
                                         snapshot = std::make_shared<rgn_tests::BoxWorld>();
    SearchRegistry search;
    IncrementalSearchRegistry incremental;
    SmoothingRegistry smoothing;
    WorkBudget planning{credits};
    NavigationConfiguration configuration;
    std::unique_ptr<NavigationPlan> plan;
    std::unique_ptr<NavigationSession> session;
    explicit Fixture(bool persistent,
                     std::string_view key = smoothingAlgorithms::greedyShortcut,
                     std::size_t attempts = 64,
                     bool useChain = false)
        : configuration(config(persistent, key, attempts, useChain)) {
        for (auto world : {current, snapshot})
            world->field = {};
        NavigationBuilder builder;
        builder.body({1}, current).configuration(configuration).source(source, {0}, {3});
        if (persistent) {
            auto made = builder.planning(snapshot)
                            .search(incremental)
                            .buildSession(source->states[0],
                                          source->states[3],
                                          {{22, 1}, {40, 1}, {41, 1}},
                                          planning,
                                          memory);
            require(bool(made.session), "session construction");
            session = std::move(made.session);
            for (unsigned i = 0;
                 i < 64 && session->report().phase == NavigationSessionPhase::planning;
                 ++i)
                session->advance(16);
        } else {
            auto made = builder.search(search).build(
                source->states[0], source->states[3], {41, 1}, planning, memory);
            require(bool(made.plan), "plan construction");
            plan = std::move(made.plan);
            for (unsigned i = 0; i < 64 && plan->report().phase == NavigationPhase::planning; ++i)
                plan->advance(16);
        }
        require(prepared() && prepared()->phases().size() == 3 && prepared()->cost() == 9,
                "canonical chain physically prepared");
    }
    const MovementSequence* prepared() const {
        return plan ? plan->prepared() : session->prepared();
    }
    NavigationSmoothing smooth(WorkBudget& work,
                               SourceRevision revision = {70, 1},
                               std::span<const std::size_t> fences = {}) {
        const std::array<std::shared_ptr<const MovementModel>, 1> allowed{source->model};
        SmoothingPermissions permission{
            {71, 1}, allowed, fences, prepared() ? prepared()->revision() : SourceRevision{}};
        return plan ? plan->smooth(smoothing, permission, revision, work)
                    : session->smooth(smoothing, permission, revision, work);
    }
    std::optional<SmoothingReport> published() const {
        return plan ? plan->report().smoothing : session->report().smoothing;
    }
    void cancel() {
        if (plan)
            plan->cancel();
        else
            session->cancel();
    }
    bool cancelled() const {
        return plan ? plan->report().phase == NavigationPhase::cancelled
                    : session->report().phase == NavigationSessionPhase::cancelled;
    }
    bool failed() const {
        return plan ? plan->report().phase == NavigationPhase::failed
                    : session->report().phase == NavigationSessionPhase::failed;
    }
    SearchReport canonical() const {
        return plan ? plan->report().search : session->report().search.search;
    }
};
void composition() {
    {
        Fixture first(false), second(false);
        std::optional<MovementExecution> destination;
        const auto* next = second.prepared();
        const auto before = first.planning.used();
        const auto allocations = first.memory.tracked.allocations;
        require(first.plan->execution(destination, {72, 1}) && destination && !first.prepared()
                    && first.planning.used() == before
                    && first.memory.tracked.allocations == allocations,
                "empty-slot transfer has no work, allocation or effects");
        require(!first.plan->execution(destination, {72, 2})
                    && !second.plan->execution(destination, {72, 2}) && second.prepared() == next
                    && destination->report().phase == ExecutionPhase::ready,
                "occupied slot preserves BOTH old authority and new proposal");
        destination->requestInterruption();
        require(destination->report().phase == ExecutionPhase::interrupted
                    && !second.plan->execution(destination, {72, 2}),
                "terminal slot is not implicitly overwritten");
        destination.reset();
        require(second.plan->execution(destination, {72, 2}) && !second.prepared(),
                "caller explicitly retires terminal authority before next transfer");
    }
    for (bool persistent : {false, true}) {
        Fixture f(persistent);
        const auto before = f.canonical();
        const auto oldPlanning = f.planning.used();
        WorkBudget work(credits);
        // A separate transformation grant remains usable even after the original
        // planning grant is exhausted. No search retry/implicit budget increase.
        if (!persistent) {
            require(f.planning.consume(f.planning.limit() - f.planning.used())
                        && !f.planning.consume(1),
                    "exhaust retired grant");
        }
        const auto result = f.smooth(work);
        require(result.accepted() && result.problem.issue == NavigationIssue::none,
                "owner publication");
        require(result.report.changed && f.prepared()->phases().size() == 1
                    && f.prepared()->cost() == 7
                    && f.prepared()->revision() == SourceRevision{70, 1},
                "physical shortcut replaces proposal");
        require(result.work == work.used() && result.work == result.report.statistics.work + 2,
                "wrapper scans separately accounted");
        require(f.canonical().cost == before.cost && f.canonical().pathSize == before.pathSize
                    && f.canonical().revision == before.revision,
                "canonical report unchanged");
        require(f.published() && f.published()->configuration == SourceRevision{61, 1}
                    && f.published()->output == SourceRevision{70, 1},
                "published provenance");
        if (persistent) {
            std::array<SearchPathStep, 4> path;
            require(f.session->copyPath(path) == SearchCopyStatus::copied && path.back().cost == 9,
                    "canonical path separate from smoothed cost");
        } else
            require(f.planning.exhausted() && oldPlanning < credits,
                    "no retired source access or grant use");
        Fixture fixed(persistent);
        WorkBudget pinned(credits);
        const std::array<std::size_t, 1> fences{1};
        require(fixed.smooth(pinned, {70, 2}, fences).accepted()
                    && fixed.prepared()->phases().size() == 2,
                "full mandatory junction retained");
        Fixture limited(persistent, smoothingAlgorithms::greedyShortcut, 0);
        WorkBudget limit(credits);
        require(limited.smooth(limit).accepted() && limited.published()->statistics.attemptLimited
                    && !limited.published()->changed,
                "configured zero trial cap");
    }
}
void transactions() {
    for (bool persistent : {false, true}) {
        Fixture f(persistent);
        const auto* old = f.prepared();
        WorkBudget work(credits);
        SmoothingPermissions wrong{{71, 1}, {}, {}, {99, 1}};
        auto rejected = f.plan ? f.plan->smooth(f.smoothing, wrong, {70, 1}, work)
                               : f.session->smooth(f.smoothing, wrong, {70, 1}, work);
        require(!rejected.accepted() && f.prepared() == old && !f.published(),
                "wrong revision preserves old proposal");
        f.current->hook = [](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            throw std::runtime_error("host failure");
        };
        rejected = f.smooth(work);
        require(!rejected.accepted() && rejected.report.status == MovementStatus::callbackFailure
                    && f.prepared() == old,
                "callback failure rolls back proposal");
        f.current->hook = {};
        require(f.smooth(work).accepted(), "explicit retry after host repair");
        old = f.prepared();
        rejected = f.smooth(work, {70, 1});
        require(!rejected.accepted() && f.prepared() == old
                    && f.published()->output == SourceRevision{70, 1},
                "fresh identity required, last publication retained");
        Fixture cancel(persistent);
        cancel.current->hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            cancel.cancel();
            return {};
        };
        rejected = cancel.smooth(work);
        require(!rejected.accepted() && cancel.cancelled() && !cancel.prepared(),
                "callback cancellation settles after preparation");
        Fixture stale(persistent);
        stale.current->hook = [&](const auto&, auto&, auto&) -> std::optional<MovementBodyCheck> {
            stale.current->version = {7, 2};
            return {};
        };
        rejected = stale.smooth(work);
        require(!rejected.accepted() && rejected.report.status == MovementStatus::stale
                    && stale.failed() && !stale.prepared(),
                "world epoch invalidates planning");
        Fixture reenter(persistent, "owner-reentry");
        reenter.smoothing.add("owner-reentry", [&](auto&, auto& context) {
            reenter.smooth(context.work);
            return MovementStatus::ready;
        });
        rejected = reenter.smooth(work);
        require(!rejected.accepted() && reenter.failed() && !reenter.prepared(),
                "reentry latched, no candidate retained");
        for (unsigned fault = 0; fault < 3; ++fault) {
            Fixture retire(persistent);
            retire.memory.watch =
                const_cast<PreparedMovementPhase*>(retire.prepared()->phases().data());
            bool observed = false;
            retire.memory.onRetire = [&] {
                observed =
                    retire.prepared() && retire.prepared()->revision() == SourceRevision{70, 1};
                if (fault == 0)
                    retire.cancel();
                else if (fault == 1)
                    retire.current->version = {7, 2};
                else
                    retire.smooth(work);
            };
            rejected = retire.smooth(work);
            require(observed && rejected.accepted()
                        && rejected.problem.issue != NavigationIssue::none
                        && (fault == 0 ? retire.cancelled() : retire.failed()) && !retire.prepared()
                        && retire.published(),
                    "retirement fault reports commit before terminal state");
        }
    }
}
void resources() {
    for (bool persistent : {false, true}) {
        Fixture baseline(persistent);
        WorkBudget full(credits);
        const auto reference = baseline.smooth(full);
        require(reference.accepted(), "work baseline");
        // Cover every insufficient grant, including both publication scans. These
        // are small deterministic fixtures, not a retry policy in the runtime.
        for (std::uint64_t limit = 0; limit < reference.work; ++limit) {
            Fixture f(persistent);
            const auto* old = f.prepared();
            const auto live = f.memory.tracked.live;
            WorkBudget work(limit);
            const auto result = f.smooth(work);
            require(!result.accepted() && result.report.status == MovementStatus::workLimit
                        && f.prepared() == old && f.memory.tracked.live == live && !f.published(),
                    "every insufficient credit preserves proposal and storage");
        }
        for (std::size_t allowance = 0; allowance < 32; ++allowance) {
            Fixture f(persistent);
            const auto* old = f.prepared();
            const auto live = f.memory.tracked.live;
            f.memory.tracked.successfulLimit = f.memory.tracked.allocations + allowance;
            WorkBudget work(credits);
            const auto result = f.smooth(work);
            f.memory.tracked.successfulLimit = std::numeric_limits<std::size_t>::max();
            if (result.accepted())
                break;
            require(result.report.status == MovementStatus::allocationFailure && f.prepared() == old
                        && f.memory.tracked.live == live,
                    "each upstream allocation refusal rolls back without leak");
            require(allowance < 31, "fixture reaches successful allocation count");
        }
        Fixture exact(persistent);
        WorkBudget grant(reference.work);
        require(exact.smooth(grant).accepted() && grant.used() == reference.work,
                "exact grant accepted");
    }
}
struct Contacts final : GroundContacts {
    double plane() const noexcept override {
        return -100;
    }
    std::optional<MovementSupport> contact(Vec3, Vec3) const override {
        return {};
    }
    bool covers(const Aabb&) const override {
        return false;
    }
};
ForceBodySettings physicsSettings() {
    return {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7};
}
void authority() {
    Fixture f(true);
    auto& session = *f.session;
    WorkBudget execution(credits), physics(credits), repair(credits), smoothing(credits),
        batchWork(credits);
    Contacts contacts;
    ForceHost host(*f.current, contacts, {1}, f.source->states[0], physicsSettings());
    WorkContext context{physics, f.memory};
    require(session.admit({72, 1}, execution).status == NavigationAdmissionStatus::ready,
            "initial admission");
    auto command = session.propose(host.observe({1}, context), .125);
    require(command && command->command, "begin command");
    const auto receipt = host.submit(*command->command, context);
    const auto pending = *session.pending();
    session.acknowledge(
        {pending.execution(), pending.sequence(), ExecutionReceiptStatus::unknown, {}, {}});
    const auto executionUsed = execution.used();
    const auto observed = host.snapshot();
    std::array<SearchState, 4> ids{{{0}, {1}, {2}, {3}}};
    auto changes = SearchChangeSetBuilder().states(ids).build(
        {40, 1}, {40, 2}, {4, 4096}, batchWork, f.memory);
    require(changes.changes
                && session.update(f.snapshot, *changes.changes, {41, 2}, repair).accepted(),
            "new planning episode beside unknown authority");
    for (unsigned i = 0; i < 64 && session.report().phase == NavigationSessionPhase::planning; ++i)
        session.advance(16);
    require(session.prepared() && !session.report().smoothing && f.smooth(smoothing).accepted(),
            "future proposal transforms with old receipt unresolved");
    require(session.pending() && session.pending()->sequence() == pending.sequence()
                && execution.used() == executionUsed && host.snapshot().state == observed.state
                && host.snapshot().owner == observed.owner,
            "planning preserves real authority and grant");
    require(session.admit({72, 2}, execution).status
                == NavigationAdmissionStatus::authorityUnresolved,
            "smoothed future proposal cannot replace unknown authority");
    // A later episode drops the previous stage snapshot and ordinal permissions.
    auto more = SearchChangeSetBuilder().states(ids).build(
        {40, 2}, {40, 3}, {4, 4096}, batchWork, f.memory);
    WorkBudget next(credits);
    require(session.update(f.snapshot, *more.changes, {41, 3}, next).accepted()
                && !session.report().smoothing,
            "repair clears last published stage metadata");
    session.cancel();
    require(session.pending() && session.execution()->phase == ExecutionPhase::awaitingReceipt,
            "planning cancel keeps physical receipt");
    session.acknowledge(receipt);
    session.requestInterruption();
    for (unsigned i = 0; i < 1024 && session.execution()->phase != ExecutionPhase::interrupted;
         ++i) {
        if (const auto* waiting = session.pending()) {
            if (host.stopping())
                host.safetyTick(.125, context);
            session.acknowledge(host.reconcile(waiting->execution(), waiting->sequence(), context));
            continue;
        }
        auto proposal = session.propose(host.observe({1}, context), .125);
        require(proposal && proposal->command, "explicit release command");
        session.acknowledge(host.submit(*proposal->command, context));
    }
    require(session.execution()->phase == ExecutionPhase::interrupted && !host.snapshot().owner,
            "existing authority releases body after cancellation");
}
void integration(bool useChain = false) {
    for (bool persistent : {false, true}) {
        Fixture f(persistent, smoothingAlgorithms::greedyShortcut, 64, useChain);
        WorkBudget smoothing(credits), physics(credits), authority(credits);
        bool refuse = true;
        if (useChain) {
            require(f.smoothing.add("host.finish",
                                    [&](SmoothingPass& pass, WorkContext&) {
                                        require(pass.phases().size() == 1,
                                                "second stage receives the merged phases");
                                        return refuse ? MovementStatus::refused : pass.keep();
                                    }),
                    "register owner chain callback");
            const auto* original = f.prepared();
            const auto failed = f.smooth(smoothing);
            require(!failed.committed && f.prepared() == original && !f.published()
                        && failed.report.statistics.completedPasses == 1,
                    "late stage refusal preserves the owner's canonical proposal");
            refuse = false;
        }
        const auto published = f.smooth(smoothing);
        require(published.accepted()
                    && published.report.statistics.completedPasses == (useChain ? 2u : 1u),
                "smoothed owner publishes the complete chain once");
        Contacts contacts;
        ForceHost host(*f.current, contacts, {1}, f.source->states[0], physicsSettings());
        WorkContext context{physics, f.memory};
        std::optional<MovementExecution> executor;
        if (persistent)
            require(f.session->admit({72, 1}, authority).status == NavigationAdmissionStatus::ready,
                    "session admission");
        else
            require(f.plan->execution(executor, {72, 1}) && executor && !f.plan->prepared(),
                    "existing execution transfer, no manual owner reconstruction");
        for (unsigned i = 0; i < 1024; ++i) {
            auto report = persistent ? *f.session->execution() : executor->report();
            if (report.phase == ExecutionPhase::completed)
                break;
            auto proposal = persistent ? *f.session->propose(host.observe({1}, context), .125)
                                       : executor->propose(host.observe({1}, context), .125);
            require(bool(proposal.command), "smoothed physical command");
            const auto receipt = host.submit(*proposal.command, context);
            require(receipt.status == ExecutionReceiptStatus::applied,
                    "physical force host accepted command");
            if (persistent)
                f.session->acknowledge(receipt);
            else
                executor->acknowledge(receipt);
        }
        require((persistent ? f.session->execution()->phase : executor->report().phase)
                        == ExecutionPhase::completed
                    && !host.snapshot().owner
                    && (host.snapshot().state.position - f.source->states[3].position).length()
                           < 1e-6
                    && host.snapshot().state.velocity.length() < 1e-6 && host.physicsSteps > 0,
                "observed body arrives and releases authority");
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "composition")
            composition();
        else if (category == "transactions")
            transactions();
        else if (category == "authority")
            authority();
        else if (category == "resources")
            resources();
        else if (category == "integration")
            integration();
        else if (category == "chain-owners")
            integration(true);
        else
            return 2;
        std::printf("navigation smoothing %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
