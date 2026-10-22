#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/query_options.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <vector>

#include <rgn_test/composition_cases.h>
#include <rgn_test/stationary_cohort_fixture.h>

namespace {
using namespace rgn;
using namespace rgn_test::stationary_cohort;
// Deliberately default-initialize without {}. A constexpr object must have all
// required permission fields initialized, so this also rejects indeterminate
// ceilings at compile time, independently of stack contents or optimization.
constexpr StationaryCohortGrant ungrantedCohort;
static_assert(ungrantedCohort.maximumBodies == 0 && ungrantedCohort.maximumOrders == 0
              && ungrantedCohort.maximumCertificateChecks == 0);
struct PublicFixture {
    Fixture base;
    std::vector<MovementController> configurations;
    std::vector<StationaryGroundCohortMember> requests;
    StationaryCohortGrant grant;
    PublicFixture(float scale = 1, unsigned turn = 0, Vec3 offset = {}, bool reverse = false)
        : base(scale, turn, offset, reverse), grant{16, 2, 100000, base.margin, base.forecast} {
        configurations.reserve(base.members.size());
        requests.reserve(base.members.size());
        for (std::size_t i = 0; i < base.members.size(); ++i) {
            const auto& member = base.members[i];
            const auto& request = member.request;
            configurations.emplace_back(member.agent, request.controller);
            requests.push_back({.identity = i + 1,
                                .revision = 1,
                                .configuration = configurations.back(),
                                .terrain = request.terrain,
                                .expectedSource = {navigation_domains::ground, 1, 1},
                                .initial = member.initial,
                                .centerOffset = request.mover.centerOffset,
                                .target = request.target,
                                .bodyRadius = request.mover.radius,
                                .clearanceRadius = request.clearance,
                                .arrivalPrecision = request.arrivalPrecision,
                                .routing = request.routing,
                                .visibility = request.visibility,
                                .maximumPairChecks = request.maximumPairChecks,
                                .modes = member.modes,
                                .execution = request.actorControl});
        }
    }
    PreparedStationaryGroundCohort prepare() {
        return prepareStationaryGroundCohort(requests, *base.fixed, grant, base.control);
    }
};
void certifyPublicOccupations(const PreparedStationaryGroundCohort&);
void composedCapabilities(const char* path) {
    std::unique_ptr<FILE, CompositionFileCloser> source(std::fopen(path, "r"));
    require(bool(source), "shared composition corpus opens");
    CompositionCase row{};
    std::size_t count{};
    constexpr std::array domains{
        navigation_domains::ground, navigation_domains::volume, navigation_domains::surface};
    while (read_composition_case(source.get(), &row) == 7) {
        require(row.domain < domains.size(), "composition input domain index");
        for (float scale : {.5F, 1.F, 2.F})
            for (bool reverse : {false, true}) {
                PublicFixture fixture(scale, 0, {}, reverse);
                fixture.grant.maximumOrders = row.orders;
                fixture.grant.maximumCertificateChecks = row.checks;
                for (auto& request : fixture.requests) {
                    request.expectedSource.domain = domains[row.domain];
                    request.initial.velocity.x = row.velocity * scale;
                }
                const auto owner = fixture.prepare();
                require(static_cast<unsigned>(owner.info().status) == row.native_status,
                        "native composed capability receipt matches common input contract");
                if (owner)
                    certifyPublicOccupations(owner);
                else
                    require(!owner.candidate(0) && fixture.base.budget->used() == 0,
                            "unsupported composition exposes no candidate or retained prefix");
                std::cout << "composition_cpp " << row.name << " scale=" << scale
                          << " reverse=" << reverse
                          << " status=" << static_cast<unsigned>(owner.info().status) << '\n';
                ++count;
            }
    }
    require(count == 48 && std::feof(source.get()), "complete composed capability corpus");
}
void omittedGrantsRefuseBeforeCallbacks() {
    for (unsigned granted = 0; granted < 7; ++granted) {
        PublicFixture fixture;
        StationaryCohortGrant grant;
        if (granted & 1U)
            grant.maximumBodies = fixture.grant.maximumBodies;
        if (granted & 2U)
            grant.maximumOrders = fixture.grant.maximumOrders;
        if (granted & 4U)
            grant.maximumCertificateChecks = fixture.grant.maximumCertificateChecks;
        bool callback{};
        fixture.base.terrain->onStamp = [&] { callback = true; };
        const auto result = prepareStationaryGroundCohort(
            fixture.requests, *fixture.base.fixed, grant, fixture.base.control);
        require(result.info().status == MovementPreparationStatus::invalidRequest && !result
                    && !result.info().orders && !result.info().physicalSteps
                    && !result.info().certificateChecks && !callback
                    && fixture.base.budget->used() == 0,
                "each omitted cohort ceiling refuses before callbacks and releases admission");
    }
}
void certifyPublicOccupations(const PreparedStationaryGroundCohort& cohort) {
    NavigationReservationSettings settings;
    settings.agents(16).points(16384);
    NavigationReservations table(settings);
    require(table.advance(1, cohort.info().beginSeconds) == ReservationStatus::success,
            "table uses declared common begin");
    for (std::size_t i = 0; i < cohort.info().members; ++i) {
        std::vector<NavigationTimedPoint> points;
        points.reserve(cohort.pointCount(i));
        for (std::size_t p = 0; p < cohort.pointCount(i); ++p)
            points.push_back(*cohort.point(i, p));
        const auto receipt = *cohort.member(i);
        const auto grant = *cohort.grant();
        require(points.front().seconds == cohort.info().beginSeconds
                    && points.back().seconds == cohort.info().endSeconds,
                "public points include full initial waits and terminal holds");
        require(
            table.reserve(1, receipt.identity, receipt.bodyRadius + grant.trackingMargin, points)
                    .status
                == ReservationStatus::success,
            "public occupation values pass unchanged native table");
    }
}
void transformedOwnership(bool future) {
    unsigned variants{};
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (const Vec3 offset : {Vec3{}, Vec3{16, -8, 2}})
                for (const bool reverse : {false, true}) {
                    PublicFixture fixture(scale, turn, offset, reverse);
                    if (future) {
                        const auto first = reverse ? 1U : 0U, second = 1U - first;
                        fixture.requests[first].initial.position =
                            transform({-3, 0, 0}, scale, turn, offset);
                        fixture.requests[first].target = transform({}, scale, turn, offset);
                        fixture.requests[second].initial.position =
                            transform({3, 0, 0}, scale, turn, offset);
                        fixture.requests[second].target =
                            transform({-3, 0, 0}, scale, turn, offset);
                    }
                    const auto before = fixture.base.budget->used();
                    {
                        const auto result = fixture.prepare();
                        require(bool(result), "public owned capture prepares conditional cohort");
                        require(result.info().members == 2 && result.info().orders >= 1
                                    && result.info().certificateChecks > 3,
                                "initial and full certificates share one reported allowance");
                        certifyPublicOccupations(result);
                        require(!result.member(2) && !result.order(2) && !result.candidate(2)
                                    && !result.point(2, 0)
                                    && !result.point(0, result.pointCount(0)),
                                "out-of-range queries lend no prefix");
                    }
                    require(fixture.base.budget->used() == before,
                            "whole owner releases its ledger");
                    ++variants;
                }
    std::cout << "owned transformed cohorts, future=" << future << ", variants=" << variants
              << '\n';
}
void freezesBeforeFirstCallback() {
    PublicFixture fixture;
    bool changed{};
    fixture.base.terrain->onStamp = [&] {
        if (changed)
            return;
        changed = true;
        fixture.base.modes.fill(MovementPredictionMode::brakingPrefix);
        fixture.grant.maximumOrders = fixture.grant.maximumCertificateChecks = 0;
        for (auto& request : fixture.requests) {
            request.identity += 100;
            request.modes = {};
            request.target = {100, 100, 100};
            request.routing.maximumExpansions = 0;
        }
        for (auto& controller : fixture.configurations)
            controller = MovementController{};
        fixture.base.control.runtimeCancellationFlags.clear();
        fixture.base.control.memoryBudget.reset();
    };
    const auto owner = fixture.prepare();
    require(changed && bool(owner),
            "all peer inputs were captured before the FIRST stamp callback");
    require(owner.grant()->maximumOrders == 2 && owner.grant()->maximumCertificateChecks == 100000,
            "frozen explicit grant survives host mutation");
    require(owner.member(0)->identity == 1 && owner.member(1)->identity == 2,
            "identities are owned receipts, not reread caller records");
    require(owner.candidate(0).controller()->agent().radius == .125F,
            "configuration profiles are admitted independent values");
    require(owner.candidate(0).diagnostics().selected == MovementPredictionMode::tracking,
            "mode identity buffer is owned before callback mutation");
    certifyPublicOccupations(owner);
}
void independentLifetimesAndStaleness() {
    PreparedStationaryGroundCohort result;
    std::shared_ptr<RetainedMemoryBudget> budget;
    std::weak_ptr<Plane> terrain;
    {
        PublicFixture fixture;
        budget = fixture.base.budget;
        terrain = fixture.base.terrain;
        result = fixture.prepare();
    }
    require(bool(result) && result.sourceStatus() == MovementPreparationStatus::success,
            "owner survives every caller request/configuration/mode/control object");
    certifyPublicOccupations(result);
    const auto first = *result.order(0);
    const auto initial = result.member(first)->initial;
    const auto forecast = result.grant()->forecast;
    auto candidate = result.candidate(first);
    result = {};
    require(bool(candidate) && candidate.controller()->valid() && candidate.pointCount() > 2,
            "extracted candidate survives complete cohort destruction");
    require(budget->used() > 0, "extracted forecast retains its own admitted storage");
    require(!terrain.expired(), "candidate owns its oracle after all caller/cohort handles retire");
    {
        QueryControl execution;
        execution.memoryBudget = budget;
        const std::array modes{*candidate.diagnostics().selected};
        const auto replay =
            prepareMovementController(*candidate.controller(), initial, modes, forecast, execution);
        require(bool(replay) && replay.pointCount() == candidate.pointCount(),
                "independently granted consumer can query the retained controller/support");
        for (std::size_t i = 0; i < replay.pointCount(); ++i)
            require(replay.point(i)->position == candidate.point(i)->position
                        && replay.point(i)->seconds == candidate.point(i)->seconds,
                    "post-destruction native replay is exactly the original forecast");
    }
    candidate = {};
    require(terrain.expired() && budget->used() == 0,
            "last candidate releases the terrain and all admitted storage");
    {
        PublicFixture fixture;
        auto owner = fixture.prepare();
        ++fixture.base.terrain->revision;
        require(owner.sourceStatus() == MovementPreparationStatus::staleSource,
                "retained world generation must be revalidated before publication");
    }
}
void explicitGrantsAndRefusals() {
    PublicFixture fixture;
    unsigned callbacks{};
    fixture.base.terrain->onStamp = [&] { ++callbacks; };
    fixture.grant.maximumOrders = 0;
    require(fixture.prepare().info().status == MovementPreparationStatus::invalidRequest
                && !callbacks,
            "individual permission never grants a cohort order search");
    fixture.grant.maximumOrders = 2;
    fixture.grant.maximumCertificateChecks = 1;
    const auto denied = fixture.prepare();
    require(!denied && denied.info().status == MovementPreparationStatus::budgetExceeded
                && denied.info().certificateChecks == 1 && !denied.info().physicalSteps
                && !denied.candidate(0),
            "initial geometry spends the same bounded allowance without a partial result");
    fixture.grant.maximumCertificateChecks = 100000;
    fixture.requests[1].initial.position = fixture.requests[0].initial.position;
    const auto overlap = fixture.prepare();
    require(!overlap && overlap.info().status == MovementPreparationStatus::noPath
                && overlap.info().physicalSteps == 0 && overlap.info().orders == 0,
            "overlapping initial tubes refuse before graph or physical work");
    require(fixture.base.budget->used() == 0, "all refused owner generations retire");
}
void oracleClearanceContract() {
    unsigned variants{};
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (const bool reverse : {false, true})
                for (const float factor : {0.F, .5F, 1.F, 2.F}) {
                    PublicFixture fixture(scale, turn, {16, -8, 2}, reverse);
                    const auto clearance = fixture.requests[0].bodyRadius * factor;
                    unsigned exact{};
                    for (auto& request : fixture.requests)
                        request.clearanceRadius = clearance;
                    fixture.base.terrain->onRadius = [&](float radius) {
                        require(radius >= clearance, "oracle clearance is never reduced");
                        exact += radius == clearance ? 1U : 0U;
                    };
                    const auto owner = fixture.prepare();
                    require(bool(owner) && exact,
                            "zero/below/equal/above profile radius preserve the oracle's "
                            "extra-clearance contract");
                    require(owner.member(0)->bodyRadius == .125F * scale,
                            "baked terrain does not shrink the independent reservation body");
                    certifyPublicOccupations(owner);
                    ++variants;
                }
    PublicFixture negative;
    negative.requests[0].clearanceRadius = -.01F;
    require(negative.prepare().info().status == MovementPreparationStatus::invalidRequest,
            "negative clearance remains invalid");
    std::cout << "owned oracle-clearance variants=" << variants << '\n';
}
void admittedCaptureAndLastOwner() {
    unsigned refusals{}, successes{};
    for (const std::size_t maximum : {0U, 64U, 256U, 1024U, 4096U, 16384U, 65536U, 2097152U}) {
        PublicFixture fixture;
        auto budget = std::make_shared<RetainedMemoryBudget>(maximum);
        fixture.base.control.memoryBudget = budget;
        for (auto& execution : fixture.base.actorControls)
            execution.memoryBudget = budget;
        for (auto& request : fixture.requests)
            request.routing.memoryBudget = budget;
        {
            auto result = fixture.prepare();
            if (result) {
                ++successes;
                certifyPublicOccupations(result);
            } else {
                ++refusals;
                require(
                    result.info().status == MovementPreparationStatus::budgetExceeded,
                    "admission refusal remains typed across capture, graph and forecast stages");
                require(!result.member(0) && !result.candidate(0) && !result.pointCount(0),
                        "no admitted prefix escapes an exhausted shared ledger");
            }
        }
        require(budget->used() == 0, "every admitted generation retires before its credits");
    }
    require(refusals && successes, "memory sweep exercises both refusal and complete success");
    PreparedStationaryGroundCohort owner;
    std::weak_ptr<RetainedMemoryBudget> weak;
    {
        PublicFixture fixture;
        weak = fixture.base.budget;
        owner = fixture.prepare();
    }
    require(bool(owner) && !weak.expired(), "owned capture keeps its ledger object alive");
    auto candidate = owner.candidate(0);
    owner = {};
    require(bool(candidate) && !weak.expired(), "last candidate retains its independent ledger");
    candidate = {};
    require(weak.expired(), "no external ledger owner is required through final deallocation");
}
void controlsAndForeignExceptions() {
    PublicFixture fixture;
    const auto flag = std::make_shared<std::atomic_bool>(false);
    fixture.base.actorControls[1].cancellationFlag = flag;
    fixture.base.terrain->onStamp = [&] { flag->store(true); };
    const auto cancelled = fixture.prepare();
    require(cancelled.info().status == MovementPreparationStatus::cancelled
                && !cancelled.info().physicalSteps && fixture.base.budget->used() == 0,
            "actor signals are frozen into the aggregate and polled after callbacks");
    flag->store(false);
    fixture.base.terrain->onStamp = [] { throw std::bad_alloc{}; };
    bool propagated{};
    try {
        static_cast<void>(fixture.prepare());
    } catch (const std::bad_alloc&) {
        propagated = true;
    }
    require(propagated && fixture.base.budget->used() == 0,
            "foreign allocation exceptions are not misclassified as owner admission");
}
void prunedOrderingPublic() {
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn) {
            PublicFixture fixture(scale, turn);
            fixture.requests[0].target = fixture.requests[1].initial.position;
            fixture.requests[1].target = transform({4, 2, 0}, scale, turn, {});
            for (unsigned i = 0; i < 2; ++i) {
                auto member = fixture.requests.front();
                member.identity = i + 3;
                const auto y = i ? -6.F : -8.F;
                member.initial.position = transform({12, y, 0}, scale, turn, {});
                member.target = transform({14, y, 0}, scale, turn, {});
                fixture.requests.push_back(member);
            }
            const auto prepared = fixture.prepare();
            require(prepared && prepared.info().orders == 2 && prepared.info().candidates == 5
                        && prepared.info().certificates == 1 && prepared.info().members == 4
                        && prepared.order(0) == 1 && prepared.order(1) == 0,
                    "public owner reaches a different first member within two granted trials");
            certifyPublicOccupations(prepared);
        }
    std::cout << "stationary_public_pruned_orders=12\n";
}
void initialConflictReceipts() {
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (unsigned kind = 0; kind < 3; ++kind) {
                PublicFixture fixture(scale, turn);
                StationaryCohortInitialConflict expected{0, 1, false, false};
                fixture.base.fixed->push_back(
                    {transform({12, 12, 0}, scale, turn, {}), {}, {}, {}, .125F * scale});
                if (kind == 0)
                    fixture.requests[1].initial.position = fixture.requests[0].initial.position;
                else if (kind == 1) {
                    (*fixture.base.fixed)[0].position = fixture.requests[0].initial.position;
                    expected = {0, 0, false, true};
                } else {
                    fixture.base.fixed->push_back((*fixture.base.fixed)[0]);
                    expected = {0, 1, true, true};
                }
                const auto refused = fixture.prepare();
                require(!refused && refused.info().status == MovementPreparationStatus::noPath
                            && refused.info().initialConflict == expected && !refused.info().members
                            && !refused.info().orders && !refused.info().physicalSteps
                            && fixture.base.budget->used() == 0,
                        "initial pair receipt preserves its member/fixed namespaces without "
                        "retaining an owner");
                fixture.requests[0].initial.position = {};
                fixture.base.fixed->clear();
                require(refused.info().initialConflict == expected,
                        "a diagnostic receipt does not alias later caller mutations");
            }
    PublicFixture limited;
    limited.grant.maximumCertificateChecks = 1;
    const auto refused = limited.prepare();
    require(refused.info().status == MovementPreparationStatus::budgetExceeded
                && !refused.info().initialConflict,
            "an incomplete scan cannot fabricate a geometric pair witness");
    require(!PublicFixture{}.prepare().info().initialConflict,
            "a successful preparation has no initial conflict receipt");
    std::cout << "stationary_initial_conflict_variants=36\n";
}
} // namespace
int main(int argc, char** argv) try {
    require(argc == 1 || argc == 2, "optional composition corpus argument");
    if (argc == 2)
        composedCapabilities(argv[1]);
    omittedGrantsRefuseBeforeCallbacks();
    transformedOwnership(false);
    transformedOwnership(true);
    freezesBeforeFirstCallback();
    independentLifetimesAndStaleness();
    explicitGrantsAndRefusals();
    oracleClearanceContract();
    admittedCaptureAndLastOwner();
    controlsAndForeignExceptions();
    prunedOrderingPublic();
    initialConflictReceipts();
    std::cout << "Stationary cohort owner contracts passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
