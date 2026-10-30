#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/guidance/stationary_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/preparation/entry.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/serial_cohort.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>

#include <rgn_test/stationary_cohort_fixture.h>

namespace {
using namespace rgn;
using namespace rgn::guidance_detail;
using namespace rgn_test::stationary_cohort;
void conditionalCrossings() {
    unsigned variants{};
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (const Vec3 offset : {Vec3{}, Vec3{16, -8, 2}})
                for (const bool reverse : {false, true}) {
                    Fixture fixture(scale, turn, offset, reverse);
                    Certificate certificate(fixture);
                    independentConflict(fixture, certificate);
                    const auto before = fixture.budget->used();
                    {
                        StationarySerialPreparation preparation(fixture.members,
                                                                fixture.forecast,
                                                                fixture.margin,
                                                                certificate,
                                                                fixture.budget);
                        std::array<std::size_t, 2> output{9, 9};
                        const auto result = coordination_detail::prepareSerialCohort(
                            preparation, 2, 2, output, fixture.control);
                        require(result.status == PathStatus::success && certificate.calls == 1,
                                "conditional native forecasts pass full space-time certificate");
                        require(output == std::array<std::size_t, 2>{0, 1}, "first feasible order");
                        const auto candidates = preparation.candidates();
                        require(candidates[1].point(0)->seconds
                                    == candidates[0].point(candidates[0].pointCount() - 1)->seconds,
                                "later controller starts after earlier terminal");
                        require(preparation.physicalSteps()
                                    == candidates[0].diagnostics().physicalSteps
                                           + candidates[1].diagnostics().physicalSteps,
                                "one cumulative physical allowance");
                        require(preparation.preparationChecks(0) <= 100000
                                    && preparation.preparationChecks(1) <= 100000,
                                "spatial credits stay within their explicit allowances");
                    }
                    require(fixture.budget->used() == before, "all admitted candidates retire");
                    ++variants;
                }
    std::cout << "conditional crossing variants=" << variants << '\n';
}
void orderAndQuota() {
    Fixture fixture;
    Certificate certificate(fixture);
    certificate.reject = 1;
    {
        StationarySerialPreparation preparation(
            fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
        std::array<std::size_t, 2> output{9, 9};
        const auto result =
            coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
        require(result.status == PathStatus::success && result.orders == 2
                    && output == std::array<std::size_t, 2>{1, 0},
                "ordinary certificate refusal permits explicitly granted next order");
        const auto candidates = preparation.candidates();
        require(preparation.physicalSteps() > candidates[0].diagnostics().physicalSteps
                                                  + candidates[1].diagnostics().physicalSteps,
                "discarded order retains all forecast debits");
    }
    for (const std::size_t steps : {std::size_t{1}, std::size_t{300}}) {
        auto settings = fixture.forecast;
        settings.steps(steps);
        Certificate limitedCertificate(fixture);
        StationarySerialPreparation preparation(
            fixture.members, settings, fixture.margin, limitedCertificate, fixture.budget);
        std::array<std::size_t, 2> output{9, 9};
        const auto result =
            coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
        require(result.status == PathStatus::budgetExceeded && preparation.physicalSteps() == steps
                    && output == std::array<std::size_t, 2>{9, 9}
                    && std::ranges::none_of(preparation.candidates(),
                                            [](const auto& c) { return bool(c); }),
                "cumulative quota refuses without retry, refund or output prefix");
    }
}
void sourceAndExceptions() {
    for (const bool throwing : {false, true}) {
        Fixture fixture;
        Certificate certificate(fixture);
        fixture.terrain->onPermit = [&] {
            if (throwing)
                throw std::runtime_error("foreign terrain");
            certificate.source = PathStatus::staleVolume;
        };
        StationarySerialPreparation preparation(
            fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
        std::array<std::size_t, 2> output{9, 9};
        bool caught{};
        try {
            const auto result = coordination_detail::prepareSerialCohort(
                preparation, 2, 2, output, fixture.control);
            require(!throwing && result.status == PathStatus::staleVolume,
                    "source mutation refuses entire cohort");
        } catch (const std::runtime_error& error) {
            caught = std::string_view(error.what()) == "foreign terrain";
        }
        require(caught == throwing && output == std::array<std::size_t, 2>{9, 9},
                "foreign exception propagates without publication");
        require(
            std::ranges::none_of(preparation.candidates(), [](const auto& c) { return bool(c); }),
            "all candidates retire after failure");
        if (throwing) {
            fixture.terrain->onPermit = {};
            require(preparation.sourceStatus() == PathStatus::invalidRequest,
                    "foreign exception poisons further attempts");
        }
    }
}
void spatialQuota() {
    Fixture fixture;
    fixture.fixed->push_back({{}, {}, {}, {}, .25F});
    for (auto& member : fixture.members)
        member.request.maximumPairChecks = 1;
    Certificate certificate(fixture);
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
    std::array<std::size_t, 2> output{9, 9};
    const auto result =
        coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
    require(result.status == PathStatus::budgetExceeded && result.orders == 1
                && preparation.preparationChecks(0) == 1 && preparation.physicalSteps() == 0
                && certificate.calls == 0 && output == std::array<std::size_t, 2>{9, 9},
            "spatial exhaustion retains its debit without forecasting or another order");
}
void exceptionalForecastDebit() {
    Fixture fixture;
    StationaryControllerStaging staging;
    const auto& member = fixture.members.front();
    require(prepareStationaryController(member.request, member.agent, staging)
                == PathStatus::success,
            "exception test starts from admitted controller");
    staging.support->beginExecution();
    unsigned calls{};
    fixture.terrain->onPermit = [&] {
        if (++calls == 4)
            throw std::runtime_error("foreign forecast");
    };
    MovementPreparationDiagnostics observed;
    bool caught{};
    try {
        const auto result =
            motion_detail::MovementPreparationAccess::prepare(*staging.controller,
                                                              member.initial,
                                                              std::as_bytes(member.modes),
                                                              fixture.forecast,
                                                              staging.support->execution(),
                                                              &observed);
        require(!result, "throwing forecast cannot return a controller");
    } catch (const std::runtime_error& error) {
        caught = std::string_view(error.what()) == "foreign forecast";
    }
    require(caught && observed.physicalSteps > 0 && observed.attempts == 1 && !observed.selected,
            "foreign exception retains spent physical work without selecting a result");
}
void cancellationAndCapacity() {
    Fixture fixture;
    const auto cancel = std::make_shared<std::atomic_bool>(false);
    fixture.control.cancellationFlag = cancel;
    Certificate certificate(fixture);
    fixture.terrain->onPermit = [&] { cancel->store(true); };
    {
        StationarySerialPreparation preparation(
            fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
        std::array<std::size_t, 2> output{9, 9};
        const auto result =
            coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
        require(result.status == PathStatus::cancelled && certificate.calls == 0
                    && output == std::array<std::size_t, 2>{9, 9},
                "captured cancellation refuses before certificate/publication");
    }
    fixture.terrain->onPermit = {};
    cancel->store(false);
    for (auto& member : fixture.members)
        member.request.maximumBodies = 1;
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
    std::array<std::size_t, 2> output{9, 9};
    const auto result =
        coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
    require(result.status == PathStatus::budgetExceeded && preparation.physicalSteps() == 0
                && result.orders == 1 && output == std::array<std::size_t, 2>{9, 9},
            "all peer bodies count toward the caller's capacity before preparation");
}
void candidateAdmission() {
    Fixture fixture;
    Certificate certificate(fixture);
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
    auto fence = fixture.budget->tryReserve(fixture.budget->maximum() - fixture.budget->used());
    require(fence.has_value(), "reserve remaining candidate allowance");
    require(preparation.prepare(0, {}) == PathStatus::budgetExceeded
                && preparation.physicalSteps() == 0 && preparation.preparationChecks(0) == 0
                && !preparation.candidates()[0],
            "candidate snapshot admission refuses before route or foreign callback");
    StationaryControllerStaging staging;
    require(prepareStationaryController(fixture.members[0].request, fixture.agent, staging)
                    == PathStatus::budgetExceeded
                && !staging.controller && !staging.support,
            "pipeline metadata admission returns typed refusal without partial owner");
}
void futureOccupationCase(float scale, unsigned turn, Vec3 offset, bool reverse) {
    Fixture fixture(scale, turn, offset, reverse);
    const std::size_t first = reverse ? 1 : 0, second = 1 - first;
    fixture.members[first].initial.position = fixture.members[first].request.mover.position =
        transform({-3, 0, 0}, scale, turn, offset);
    fixture.members[first].request.target = transform({}, scale, turn, offset);
    fixture.members[second].initial.position = fixture.members[second].request.mover.position =
        transform({3, 0, 0}, scale, turn, offset);
    fixture.members[second].request.target = transform({-3, 0, 0}, scale, turn, offset);
    Certificate certificate(fixture);
    {
        std::array<PreparedMovementController, 2> independent;
        auto settings = fixture.forecast;
        for (const auto slot : {first, second}) {
            const auto& member = fixture.members[slot];
            StationaryControllerStaging staging;
            require(prepareStationaryController(member.request, member.agent, staging)
                        == PathStatus::success,
                    "independent future-occupation route exists");
            staging.support->beginExecution();
            auto forecast = prepareMovementController(*staging.controller,
                                                      member.initial,
                                                      member.modes,
                                                      settings,
                                                      staging.support->execution());
            require(bool(forecast), "independent future-occupation rollout completes");
            settings.startSeconds = forecast.point(forecast.pointCount() - 1)->seconds;
            independent[slot] = std::move(forecast);
        }
        require(certificate.certify(independent, {}) == PathStatus::noPath,
                "serial delays alone still cross the earlier terminal occupation");
    }
    certificate.calls = 0;
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
    std::array<std::size_t, 2> output{9, 9};
    const auto result =
        coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
    require(result.status == PathStatus::success && output[0] == first && output[1] == second,
            "conditional geometry routes around the future parked body");
    require(preparation.candidates()[second].controller()->motionPlan()->path().points.size() > 2,
            "second candidate changes geometry rather than only its departure time");
}
void futureOccupation() {
    unsigned variants{};
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (const Vec3 offset : {Vec3{}, Vec3{16, -8, 2}})
                for (const bool reverse : {false, true}) {
                    futureOccupationCase(scale, turn, offset, reverse);
                    ++variants;
                }
    std::cout << "future occupation variants=" << variants << '\n';
}
void lateActorRevocation() {
    Fixture fixture;
    const auto cancel = std::make_shared<std::atomic_bool>(false);
    fixture.actorControls[0].cancellationFlag = cancel;
    Certificate certificate(fixture);
    certificate.onCertificate = [&] { cancel->store(true); };
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
    std::array<std::size_t, 2> output{9, 9};
    const auto result =
        coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
    require(result.status == PathStatus::cancelled && output == std::array<std::size_t, 2>{9, 9},
            "earlier actor revocation after certificate must refuse entire cohort");
}
void invalidMargins() {
    Fixture fixture;
    Certificate certificate(fixture);
    for (const auto margin :
         {-1.F, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        StationarySerialPreparation preparation(
            fixture.members, fixture.forecast, margin, certificate, fixture.budget);
        std::array<std::size_t, 2> output{9, 9};
        const auto result =
            coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
        require(result.status == PathStatus::invalidRequest && preparation.physicalSteps() == 0
                    && output == std::array<std::size_t, 2>{9, 9},
                "invalid explicit margin refuses before spatial or physical callbacks");
    }
    fixture.members[0].request.mover.radius = -.01F;
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
    std::array<std::size_t, 2> output{9, 9};
    const auto result =
        coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
    require(result.status == PathStatus::invalidRequest && certificate.calls == 0,
            "padding cannot turn an invalid negative physical radius into a valid body");
}
void cumulativeSearchGrant() {
    Fixture fixture;
    fixture.members[0].initial.position = fixture.members[0].request.mover.position = {-3, 0, 0};
    fixture.members[0].request.target = {};
    fixture.members[1].initial.position = fixture.members[1].request.mover.position = {3, 0, 0};
    fixture.members[1].request.target = {-3, 0, 0};
    Certificate certificate(fixture);
    std::size_t spent{};
    {
        StationarySerialPreparation baseline(
            fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
        const std::array<std::size_t, 1> prefix{0};
        require(baseline.sourceStatus() == PathStatus::success
                    && baseline.prepare(0, {}) == PathStatus::success
                    && baseline.prepare(1, prefix) == PathStatus::success,
                "reference future-occupation search completes");
        spent = baseline.expandedNodes(1);
        require(spent > 0, "detour requires actual routing expansions");
    }
    fixture.members[1].request.routing.maximumExpansions = spent;
    certificate.reject = 1;
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
    std::array<std::size_t, 2> output{9, 9};
    const auto result =
        coordination_detail::prepareSerialCohort(preparation, 2, 2, output, fixture.control);
    require(result.status == PathStatus::budgetExceeded && result.orders == 2
                && preparation.expandedNodes(1) == spent
                && output == std::array<std::size_t, 2>{9, 9},
            "another order cannot refund the earlier member's routing expansions");
}
void departureTickAlignment() {
    for (const float step : {1.F / 60, 1.F / 30, .03125F})
        for (const double hold : {0., .17, 1.})
            for (const double origin : {0., 3.25}) {
                Fixture fixture;
                fixture.forecast.step(step).hold(hold).start(origin);
                Certificate certificate(fixture);
                StationarySerialPreparation preparation(
                    fixture.members, fixture.forecast, fixture.margin, certificate, fixture.budget);
                std::array<std::size_t, 2> order{};
                const auto result = coordination_detail::prepareSerialCohort(
                    preparation, 2, 2, order, fixture.control);
                require(result.status == PathStatus::success, "time-grid cohort prepares");
                const auto previous = preparation.candidates()[order[0]];
                const auto next = preparation.candidates()[order[1]];
                const auto end = previous.point(previous.pointCount() - 1)->seconds;
                const auto begin = next.point(0)->seconds;
                const auto tick = (begin - origin) / static_cast<double>(step);
                require(begin >= end && begin < end + static_cast<double>(step)
                            && tick == std::floor(tick),
                        "every departure respects dwell and the common physical step grid");
            }
}
} // namespace
int main() try {
    departureTickAlignment();
    cumulativeSearchGrant();
    invalidMargins();
    lateActorRevocation();
    futureOccupation();
    conditionalCrossings();
    orderAndQuota();
    sourceAndExceptions();
    spatialQuota();
    exceptionalForecastDebit();
    cancellationAndCapacity();
    candidateAdmission();
    std::cout << "stationary serial preparation contracts passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
