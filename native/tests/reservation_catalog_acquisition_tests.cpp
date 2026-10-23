#include <rgn/motion/control/reservation/catalog/acquisition.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::motion_detail;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Fixture {
    std::vector<std::size_t> owners;
    std::vector<CatalogMemberAcquisition> counts;
    CatalogAcquisitionResult receipt;
    std::vector<CatalogRouteRequest> visits;
    std::size_t members{}, routes{};
    Fixture(std::size_t n, std::size_t r)
        : owners(n * r, std::numeric_limits<std::size_t>::max()), counts(n), members(n), routes(r) {
        visits.reserve(n * r);
    }
    template <class Prepare, class Limit>
    CatalogAcquisitionResult
    run(std::size_t points, Prepare prepare, Limit limit, const QueryControl& control = {}) {
        visits.clear();
        auto callbacks = CatalogAcquisitionCallbacks{
            [&](CatalogRouteRequest request) {
                visits.push_back(request);
                return prepare(request);
            },
            [&](std::size_t member, std::size_t) { return limit(member); }};
        acquireReservationCatalog(
            callbacks, members, routes, points, owners, counts, receipt, control);
        return receipt;
    }
    template <class Prepare>
    CatalogAcquisitionResult
    run(std::size_t points, Prepare prepare, const QueryControl& control = {}) {
        return run(points, prepare, [&](std::size_t) { return routes; }, control);
    }
};
CatalogRoutePreparation admitted(CatalogRouteRequest) {
    return CatalogRoutePreparation::retained(2);
}
void completeCoverageAndMapping() {
    for (std::size_t n = 1; n <= 7; ++n)
        for (std::size_t r = 1; r <= 5; ++r) {
            Fixture fixture(n, r);
            const auto result = fixture.run(2 * n * r, [&](CatalogRouteRequest request) {
                if (request.option)
                    require(request.base == request.member, "Alternative lost its original owner");
                return admitted(request);
            });
            require(result.status == PathStatus::success && result.preparedMembers == n
                        && result.routes == n * r && result.points == 2 * n * r
                        && !result.pointLimited,
                    "Complete acquisition lost a member, route or point");
            for (std::size_t option = 0; option < r; ++option)
                for (std::size_t member = 0; member < n; ++member) {
                    const auto& visit = fixture.visits[option * n + member];
                    require(visit.member == member && visit.option == option,
                            "An alternative starved a later base/round");
                    require(fixture.owners[member * r + option] == option * n + member,
                            "Grouped view maps to the wrong stable owner");
                }
        }
}
void unavailableAndHeldMembers() {
    Fixture fixture(5, 4);
    std::vector<std::vector<std::size_t>> expected(5);
    std::size_t appended{};
    const auto result = fixture.run(
        100,
        [&](CatalogRouteRequest request) -> CatalogRoutePreparation {
            if (request.option == 1 && request.member % 2 != 0)
                return CatalogRoutePreparation::skipped();
            expected[request.member].push_back(appended++);
            return admitted(request);
        },
        [](std::size_t member) -> std::size_t { return member == 2 ? 1 : 4; });
    require(result.status == PathStatus::success && !result.pointLimited
                && result.preparedMembers == 5 && result.routes == appended,
            "Unavailable optional routes rejected the complete cohort");
    for (std::size_t member = 0; member < 5; ++member) {
        require(fixture.counts[member].routes == expected[member].size(), "Packed count is wrong");
        for (std::size_t slot = 0; slot < fixture.counts[member].routes; ++slot)
            require(fixture.owners[member * 4 + slot] == expected[member][slot],
                    "A skipped ordinal corrupted a packed selection");
    }
}
void mandatoryAndOptionalPointGrants() {
    Fixture fixture(4, 3);
    const auto shortBase = fixture.run(7, admitted);
    require(shortBase.status == PathStatus::budgetExceeded && shortBase.preparedMembers == 3
                && shortBase.failedMember == 3 && !shortBase.pointLimited,
            "A mandatory point refusal became optional");
    for (const std::size_t points : {8U, 9U, 10U, 11U}) {
        const auto result = fixture.run(points, admitted);
        require(result.status == PathStatus::success && result.preparedMembers == 4
                    && result.pointLimited && result.points <= points
                    && result.routes == points / 2,
                "Optional acquisition lost bases or exceeded its supplied-point grant");
    }
    const auto typed = fixture.run(100, [](CatalogRouteRequest request) {
        return request.option ? CatalogRoutePreparation::pointLimited() : admitted(request);
    });
    require(typed.status == PathStatus::success && typed.pointLimited && typed.routes == 4
                && fixture.visits.size() == 5,
            "Certified optional exhaustion retried/refunded acquisition");
    const auto mandatory = fixture.run(
        100, [](CatalogRouteRequest) { return CatalogRoutePreparation::pointLimited(); });
    require(mandatory.status == PathStatus::budgetExceeded && !mandatory.pointLimited
                && !mandatory.preparedMembers,
            "Typed exhaustion hid a missing mandatory base");
    for (const auto status : {PathStatus::budgetExceeded,
                              PathStatus::staleVolume,
                              PathStatus::invalidRequest,
                              PathStatus::cancelled,
                              PathStatus::timedOut}) {
        const auto failed = fixture.run(100, [&](CatalogRouteRequest request) {
            return request.option ? CatalogRoutePreparation::refused(status) : admitted(request);
        });
        require(failed.status == status && !failed.pointLimited && failed.routes == 4,
                "An untyped resource/source/control refusal became optional");
    }
}
void controlAndExceptions() {
    Fixture fixture(3, 3);
    QueryControl control;
    const auto signal = std::make_shared<std::atomic_bool>(true);
    control.cancellationFlag = signal;
    const auto cancelled = fixture.run(100, admitted, control);
    require(cancelled.status == PathStatus::cancelled && fixture.visits.empty(),
            "Cancelled acquisition called a producer");
    signal->store(false);
    const auto during = fixture.run(
        100,
        [&](CatalogRouteRequest request) {
            if (request.option)
                signal->store(true);
            return request.option ? CatalogRoutePreparation::pointLimited() : admitted(request);
        },
        control);
    require(during.status == PathStatus::cancelled && !during.pointLimited,
            "Point receipt masked cancellation during a callback");
    signal->store(false);
    control.deadline = std::chrono::steady_clock::now();
    require(fixture.run(100, admitted, control).status == PathStatus::timedOut,
            "Expired acquisition lost its deadline");
    bool caught{};
    try {
        (void)fixture.run(100, [](CatalogRouteRequest) -> CatalogRoutePreparation {
            throw std::runtime_error("producer failure");
        });
    } catch (const std::runtime_error&) {
        caught = true;
    }
    require(caught && fixture.run(100, admitted).status == PathStatus::success,
            "A producer exception was swallowed or poisoned reusable scratch");
    bool allocationCaught = false;
    try {
        (void)fixture.run(100, [](CatalogRouteRequest request) {
            if (request.member == 1)
                throw std::bad_alloc{};
            return admitted(request);
        });
    } catch (const std::bad_alloc&) {
        allocationCaught = true;
        require(fixture.receipt.preparedMembers == 1 && fixture.receipt.points == 2,
                "completed work receipt survives a later allocation failure");
    }
    require(allocationCaught, "allocation refusal must propagate");
}
void scratchAndInvalidContracts() {
    std::vector<std::size_t> slots(2, 71);
    std::vector<CatalogMemberAcquisition> counts(1, {73, false});
    CatalogAcquisitionResult shortStorage, overflow;
    std::size_t calls{};
    auto driver =
        CatalogAcquisitionCallbacks{[&](CatalogRouteRequest request) {
                                        ++calls;
                                        return admitted(request);
                                    },
                                    [](std::size_t, std::size_t) -> std::size_t { return 2; }};
    acquireReservationCatalog(driver, 2, 2, 20, slots, counts, shortStorage);
    require(shortStorage.status == PathStatus::budgetExceeded && !calls && slots[0] == 71
                && counts[0].routes == 73,
            "Unadmitted scratch was written or queried");
    acquireReservationCatalog(
        driver, std::numeric_limits<std::size_t>::max(), 2, 20, slots, counts, overflow);
    require(overflow.status == PathStatus::invalidRequest && !calls,
            "Overflowed owner shape reached a producer");
    Fixture fixture(2, 2);
    require(
        fixture.run(100, [](CatalogRouteRequest) { return CatalogRoutePreparation::retained(1); })
                .status
            == PathStatus::invalidRequest,
        "An incomplete forecast entered a catalog");
    require(fixture.run(100, admitted, [](std::size_t) -> std::size_t { return 0; }).status
                == PathStatus::invalidRequest,
            "An invalid route capability was silently skipped");
}
} // namespace
int main() try {
    completeCoverageAndMapping();
    unavailableAndHeldMembers();
    mandatoryAndOptionalPointGrants();
    controlAndExceptions();
    scratchAndInvalidContracts();
    std::cout << "Catalog acquisition: five categories passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
