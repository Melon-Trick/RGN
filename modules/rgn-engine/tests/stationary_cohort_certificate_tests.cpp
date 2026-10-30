#include <rgn/framework/math/timed_linear_separation.h>
#include <rgn/motion/control/guidance/cohort_certificate.h>
#include <rgn/motion/control/guidance/serial_preparation.h>
#include <rgn/motion/control/guidance/stationary_controller.h>
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/motion/control/stationary_cohort_preparation.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/coordination/serial_cohort.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <allocation_failure.h>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>

#include <rgn_test/stationary_cohort_fixture.h>

namespace {
using namespace rgn;
using namespace rgn::guidance_detail;
using namespace rgn_test::stationary_cohort;
class Source final : public StationaryCohortReadSet {
public:
    PathStatus status{PathStatus::success};
    std::function<void()> onRead;
    PathStatus sourceStatus() const override {
        if (onRead)
            onRead();
        return status;
    }
};
std::array<PreparedMovementController, 2> independent(Fixture& fixture,
                                                      std::array<double, 2> starts = {}) {
    std::array<PreparedMovementController, 2> result;
    for (std::size_t i = 0; i < result.size(); ++i) {
        const auto& member = fixture.members[i];
        StationaryControllerStaging staging;
        require(prepareStationaryController(member.request, member.agent, staging)
                    == PathStatus::success,
                "independent route admitted");
        staging.support->beginExecution();
        auto settings = fixture.forecast;
        settings.startSeconds = starts[i];
        result[i] = prepareMovementController(*staging.controller,
                                              member.initial,
                                              member.modes,
                                              settings,
                                              staging.support->execution());
        require(bool(result[i]), "independent forecast completes");
    }
    return result;
}
void transformedCohorts(bool future) {
    unsigned variants{};
    for (const float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (const Vec3 offset : {Vec3{}, Vec3{16, -8, 2}})
                for (const bool reverse : {false, true}) {
                    Fixture fixture(scale, turn, offset, reverse);
                    if (future) {
                        const auto first = reverse ? 1U : 0U, second = 1U - first;
                        fixture.members[first].initial.position =
                            fixture.members[first].request.mover.position =
                                transform({-3, 0, 0}, scale, turn, offset);
                        fixture.members[first].request.target = transform({}, scale, turn, offset);
                        fixture.members[second].initial.position =
                            fixture.members[second].request.mover.position =
                                transform({3, 0, 0}, scale, turn, offset);
                        fixture.members[second].request.target =
                            transform({-3, 0, 0}, scale, turn, offset);
                    }
                    Source source;
                    StationaryContinuousCertificate certificate(fixture.members,
                                                                *fixture.fixed,
                                                                fixture.margin,
                                                                0,
                                                                100000,
                                                                fixture.control,
                                                                source);
                    StationarySerialPreparation preparation(fixture.members,
                                                            fixture.forecast,
                                                            fixture.margin,
                                                            certificate,
                                                            fixture.budget);
                    std::array<std::size_t, 2> order{};
                    const auto result = coordination_detail::prepareSerialCohort(
                        preparation, 2, 2, order, fixture.control);
                    require(result.status == PathStatus::success,
                            "native cohort certificate admits");
                    Certificate table(fixture);
                    require(table.certify(preparation.candidates(), order) == PathStatus::success,
                            "independent table agrees on complete accepted occupations");
                    ++variants;
                }
    require(variants == 48, "all transformed families ran");
    std::cout << "certificate transformed cohorts=" << variants << '\n';
}
void waitsAndTerminalHolds() {
    Fixture fixture;
    auto& first = fixture.members[0];
    auto& second = fixture.members[1];
    first.initial.position = first.request.mover.position = {-3, 0, 0};
    first.request.target = {3, 0, 0};
    second.initial.position = second.request.mover.position = {};
    second.request.target = {0, 3, 0};
    auto candidates = independent(fixture, {0, 20});
    Source source;
    StationaryContinuousCertificate certificate(
        fixture.members, *fixture.fixed, fixture.margin, 0, 100000, fixture.control, source);
    require(certificate.certify(candidates, {}) == PathStatus::noPath,
            "later departure reserves its initial wait");
    Certificate table(fixture);
    require(table.certify(candidates, {}) == PathStatus::noPath, "table witnesses initial wait");
    first.request.target = {};
    second.initial.position = second.request.mover.position = {3, 0, 0};
    second.request.target = {-3, 0, 0};
    candidates = independent(fixture, {0, 20});
    require(certificate.certify(candidates, {}) == PathStatus::noPath,
            "earlier terminal remains occupied until the common horizon");
    require(table.certify(candidates, {}) == PathStatus::noPath, "table witnesses terminal hold");
}
void cumulativeGrantAndNoAllocation() {
    Fixture fixture;
    Certificate oracle(fixture);
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, oracle, fixture.budget);
    std::array<std::size_t, 2> order{};
    require(
        coordination_detail::prepareSerialCohort(preparation, 2, 2, order, fixture.control).status
            == PathStatus::success,
        "prepare one immutable coherent cohort");
    Source source;
    StationaryContinuousCertificate baseline(
        fixture.members, *fixture.fixed, fixture.margin, 0, 100000, fixture.control, source);
    allocation_failure::armPersistent();
    const auto accepted = baseline.certify(preparation.candidates(), order);
    const bool allocated = allocation_failure::disarm();
    require(accepted == PathStatus::success && !allocated, "success allocates no dynamic scratch");
    StationaryContinuousCertificate exact(fixture.members,
                                          *fixture.fixed,
                                          fixture.margin,
                                          0,
                                          baseline.checks(),
                                          fixture.control,
                                          source);
    require(exact.certify(preparation.candidates(), order) == PathStatus::success,
            "exact measured check allowance admits");
    const auto spent = exact.checks();
    allocation_failure::armPersistent();
    const auto refused = exact.certify(preparation.candidates(), order);
    const bool refusalAllocated = allocation_failure::disarm();
    require(refused == PathStatus::budgetExceeded && !refusalAllocated && exact.checks() == spent,
            "refusal allocates nothing and cannot refund the previous certificate");
    const auto held =
        fixture.budget->tryReserve(fixture.budget->maximum() - fixture.budget->used());
    require(bool(held), "fill remaining dynamic ledger");
    require(baseline.certify(preparation.candidates(), order) == PathStatus::success,
            "certificate needs no extra admitted dynamic bytes");
}
void initialWitnessWithoutAllocation() {
    Fixture fixture;
    fixture.members[1].initial.position = fixture.members[1].request.mover.position =
        fixture.members[0].initial.position;
    Source source;
    StationaryContinuousCertificate certificate(
        fixture.members, *fixture.fixed, fixture.margin, 0, 100000, fixture.control, source);
    allocation_failure::armPersistent();
    const auto status = certificate.certifyInitial();
    const auto witness = certificate.initialConflict();
    const bool allocated = allocation_failure::disarm();
    require(status == PathStatus::noPath && !allocated
                && witness == StationaryCohortInitialConflict{0, 1, false, false},
            "the existing exact pair scan retains only scalar witness metadata without allocation");
    source.status = PathStatus::staleVolume;
    StationaryContinuousCertificate stale(
        fixture.members, *fixture.fixed, fixture.margin, 0, 100000, fixture.control, source);
    require(stale.certifyInitial() == PathStatus::staleVolume && !stale.initialConflict()
                && certificate.initialConflict() == witness,
            "a new refused scan has no witness; the earlier snapshot receipt remains independent");
}
void controlsAndInvalidInputs() {
    Fixture fixture;
    const auto candidates = independent(fixture);
    Source source;
    const auto make = [&] {
        return StationaryContinuousCertificate(
            fixture.members, *fixture.fixed, fixture.margin, 0, 100000, fixture.control, source);
    };
    // Each independent control configuration has a fresh short-lived borrower;
    // neither controls nor geometry change while that certificate is alive.
    source.status = PathStatus::staleVolume;
    {
        auto certificate = make();
        require(certificate.certify(candidates, {}) == PathStatus::staleVolume
                    && !certificate.checks(),
                "stale source does no physical certification work");
    }
    source.status = PathStatus::success;
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    fixture.control.cancellationFlag = cancelled;
    source.onRead = [&] { cancelled->store(true); };
    require(make().sourceStatus() == PathStatus::cancelled, "recheck after source callback");
    source.onRead = {};
    fixture.control.deadline = std::chrono::steady_clock::now();
    require(make().sourceStatus() == PathStatus::cancelled, "cancellation precedes deadline");
    cancelled->store(false);
    require(make().sourceStatus() == PathStatus::timedOut, "expired deadline refuses");
    fixture.control.deadline = std::chrono::steady_clock::time_point::max();
    source.onRead = [] { throw std::runtime_error("foreign read-set"); };
    bool propagated{};
    try {
        static_cast<void>(make().sourceStatus());
    } catch (const std::runtime_error&) {
        propagated = true;
    }
    require(propagated, "foreign source exception propagates");
    source.onRead = {};
    for (const float margin : {-1.F, std::numeric_limits<float>::infinity()}) {
        StationaryContinuousCertificate invalid(
            fixture.members, *fixture.fixed, margin, 0, 100000, fixture.control, source);
        require(invalid.certify(candidates, {}) == PathStatus::invalidRequest,
                "invalid margin never changes geometry");
    }
    require(make().certify({}, {}) == PathStatus::invalidRequest, "no partial cohort accepted");
    Fixture shifted;
    const auto translated = independent(shifted, {10, 30});
    StationaryContinuousCertificate shiftedClock(
        shifted.members, *shifted.fixed, shifted.margin, 10, 100000, shifted.control, source);
    require(shiftedClock.certify(translated, {}) == PathStatus::success,
            "positive absolute begin preserves all initial and terminal occupations");
    StationaryContinuousCertificate clipped(
        shifted.members, *shifted.fixed, shifted.margin, 11, 100000, shifted.control, source);
    require(clipped.certify(translated, {}) == PathStatus::invalidRequest,
            "a forecast before the declared common begin cannot be silently clipped");
}
void fixedBodiesOffsetsAndMargins() {
    Fixture fixture;
    for (auto& member : fixture.members)
        member.request.mover.centerOffset = {0, 0, .5F};
    Certificate oracle(fixture);
    StationarySerialPreparation preparation(
        fixture.members, fixture.forecast, fixture.margin, oracle, fixture.budget);
    std::array<std::size_t, 2> order{};
    require(
        coordination_detail::prepareSerialCohort(preparation, 2, 2, order, fixture.control).status
            == PathStatus::success,
        "offset centers produce coherent native forecasts");
    Source source;
    std::array<NavigationStationaryGroundBody, 2> fixed{
        NavigationStationaryGroundBody{{100, 100, 0}, {}, {}, {}, .5F},
        NavigationStationaryGroundBody{{102, 100, 0}, {}, {}, {}, .5F}};
    const auto check = [&](float margin) {
        StationaryContinuousCertificate certificate(
            fixture.members, fixed, margin, 0, 100000, fixture.control, source);
        return certificate.certify(preparation.candidates(), order);
    };
    require(check(fixture.margin) == PathStatus::success,
            "offset centers and separated fixed bodies certify");
    // Each altered fixture gets an independent certificate; previous borrowers
    // are destroyed before changing the read-set. Forecast owners stay immutable.
    fixed[1].position.x = 101;
    require(check(fixture.margin) == PathStatus::noPath,
            "closed tangency between fixed bodies is not ignored");
    fixed[1].position.x = 102;
    fixed[0].position = fixture.members[0].initial.position;
    fixed[0].centerOffset = fixture.members[0].request.mover.centerOffset;
    fixed[0].radius = 0;
    require(check(fixture.margin) == PathStatus::noPath,
            "fixed occupation covers the initial moving center");
    fixed[0].velocity = {1, 0, 0};
    require(check(fixture.margin) == PathStatus::invalidRequest,
            "moving observation cannot be declared fixed");
    StationaryContinuousCertificate expanded(
        fixture.members, *fixture.fixed, 100, 0, 100000, fixture.control, source);
    require(expanded.certify(preparation.candidates(), order) == PathStatus::noPath,
            "explicit wider tracking tubes preserve their refusal");
    auto invalidMembers = fixture.members;
    invalidMembers[0].request.mover.radius = -1;
    StationaryContinuousCertificate invalid(
        invalidMembers, *fixture.fixed, 100, 0, 100000, fixture.control, source);
    require(invalid.certify(preparation.candidates(), order) == PathStatus::invalidRequest,
            "padding cannot hide an invalid physical radius");
}
void sweepAgainstCartesianOracle() {
    std::uint32_t random = 19;
    const auto coordinate = [&] {
        random = random * 1664525U + 1013904223U;
        return static_cast<float>(static_cast<int>((random >> 16) % 17) - 8);
    };
    for (unsigned test = 0; test < 4096; ++test) {
        std::array<NavigationTimedPoint, 5> first;
        std::array<NavigationTimedPoint, 7> second;
        for (std::size_t p = 0; p < first.size(); ++p)
            first[p] = {{coordinate(), coordinate(), coordinate()}, static_cast<double>(p * 3)};
        for (std::size_t p = 0; p < second.size(); ++p)
            second[p] = {{coordinate(), coordinate(), coordinate()}, static_cast<double>(p * 2)};
        const framework_detail::LinearRadiusSum radius{.25, .75};
        std::optional<double> expected;
        for (std::size_t i = 0; i + 1 < first.size(); ++i)
            for (std::size_t j = 0; j + 1 < second.size(); ++j)
                if (const auto time = coordination_detail::firstConflict(
                        first[i], first[i + 1], second[j], second[j + 1], radius);
                    time && (!expected || *time < *expected))
                    expected = time;
        const auto scan = coordination_detail::firstTrajectoryConflict(
            first, second, radius, [] { return true; });
        require(scan.complete && scan.conflict == expected,
                "merge equals all-segment-pairs oracle");
        const auto stopped = coordination_detail::firstTrajectoryConflict(
            first, second, radius, [] { return false; });
        require(!stopped.complete && !stopped.conflict, "interrupted scan cannot prove separation");
    }
    std::cout << "cartesian sweep comparisons=4096\n";
}
} // namespace
int main() try {
    transformedCohorts(false);
    transformedCohorts(true);
    waitsAndTerminalHolds();
    cumulativeGrantAndNoAllocation();
    initialWitnessWithoutAllocation();
    controlsAndInvalidInputs();
    fixedBodiesOffsetsAndMargins();
    sweepAgainstCartesianOracle();
    std::cout << "Stationary continuous certificate contracts passed\n";
    return 0;
} catch (const std::exception& error) {
    static_cast<void>(allocation_failure::disarm());
    std::cerr << error.what() << '\n';
    return 1;
}
