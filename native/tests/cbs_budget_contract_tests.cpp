#include "cbs_domain_contract_tests.h"

#include <rgn/framework/execution/relative_deadline.h>
#include <rgn/motion/control/cbs/budget/contract.h>
#include <rgn/motion/control/cbs/execution_admission.h>
#include <rgn/motion/control/navigation_reservation_cbs_budget.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>
#include <rgn/planning/core/query_options.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>

namespace cbs_test {
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class Operation>
void refused(const Operation& operation, rgn::PathStatus expected) {
    try {
        operation();
    } catch (const rgn::query_detail::QueryFailure& failure) {
        require(failure.status == expected, "CBS budget refusal changed status");
        return;
    }
    throw std::runtime_error("CBS budget accepted a refused operation");
}
void deadlineConversion() {
    using Clock = std::chrono::steady_clock;
    using rgn::execution_detail::relativeDeadline;
    for (const auto origin :
         {Clock::time_point::min(), Clock::time_point{}, Clock::time_point(Clock::duration(32))}) {
        const auto deadline = relativeDeadline(1., origin);
        require(deadline && *deadline == origin + std::chrono::seconds(1),
                "relative deadline preserves supplied clock origin");
        require(relativeDeadline(1e-200, origin) == origin,
                "sub-tick duration expires at its origin");
    }
    for (const double seconds : {0.,
                                 -1.,
                                 std::numeric_limits<double>::infinity(),
                                 std::numeric_limits<double>::quiet_NaN(),
                                 std::numeric_limits<double>::max()})
        require(!relativeDeadline(seconds, Clock::time_point{}),
                "invalid and overflowing intervals are rejected");
    require(!relativeDeadline(1., Clock::time_point::max()),
            "disabled sentinel cannot be a deadline");
    const auto nearMaximum = Clock::time_point::max() - Clock::duration(1000);
    const auto overflowSeconds = std::chrono::duration<double>(Clock::duration(1023)).count();
    require(!relativeDeadline(overflowSeconds, nearMaximum),
            "large epochs use exact integer overflow checks");
}
void policyLimits() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    NavigationReservationCbsSettings settings;
    settings.nodes(2).expansions(3);
    const auto fixed = composeCbsBudget(settings);
    require(fixed.maximumNodes == 2 && fixed.maximumExpansions == 3
                && fixed.deadline == std::chrono::steady_clock::time_point::max(),
            "fixed policy preserves original quotas and disables its own clock");
    require(composeCbsCacheCapacity(settings, {4, 3, 7}) == 2,
            "fixed memoization capacity unchanged");
    settings.budget(NavigationReservationCbsBudgetMode::timeAndMemory)
        .nodes(0)
        .expansions(0)
        .seconds(2);
    require(settings.valid(), "automatic accepts absent count caps");
    const auto automatic = composeCbsBudget(settings);
    require(automatic.maximumNodes == CbsBudgetPlan::unlimitedCount
                && automatic.maximumExpansions == CbsBudgetPlan::unlimitedCount
                && automatic.deadline != std::chrono::steady_clock::time_point::max(),
            "automatic protects counters while imposing a finite deadline");
    for (const auto count : {std::size_t{1}, std::size_t{4}, std::size_t{31}})
        require(composeCbsCacheCapacity(settings, {count, 3, 7}) == count * 3 * 8,
                "automatic cache capacity follows supplied option domain");
    require(composeCbsCacheCapacity(settings, {0, 3, 7}) == 0, "empty domain allocates no cache");
    require(composeCbsCacheCapacity(settings, {2, 3, CbsBudgetPlan::unlimitedCount})
                == CbsBudgetPlan::unlimitedCount,
            "cache domain extent saturates without wrapping");
    settings.seconds(0);
    require(!settings.valid(), "automatic requires finite positive duration");
    settings.seconds(2).budget(static_cast<NavigationReservationCbsBudgetMode>(99));
    require(!settings.valid(), "unknown budget policy rejected");
}
void executionLimits() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    QueryControl control;
    NavigationReservationCbsSettings settings;
    settings.budget(NavigationReservationCbsBudgetMode::timeAndMemory)
        .nodes(1)
        .expansions(1)
        .seconds(5);
    std::size_t work{}, hosts{};
    const std::function<PathStatus()> host = [&] {
        ++hosts;
        return PathStatus::success;
    };
    const CbsExecutionAdmission admission(control, settings, host, work);
    for (int i = 0; i < 100; ++i)
        admission();
    require(work == 100 && hosts == 100, "automatic does not restart or spend fixed-count quotas");
    work = CbsBudgetPlan::unlimitedCount;
    refused(admission, PathStatus::budgetExceeded);
    require(work == CbsBudgetPlan::unlimitedCount, "automatic count cannot wrap");
    settings.seconds(1e-200);
    work = hosts = 0;
    const CbsExecutionAdmission expired(control, settings, host, work);
    refused(expired, PathStatus::timedOut);
    require(!work && !hosts, "expired automatic time charges no work or host probe");
    const auto signal = std::make_shared<std::atomic_bool>(true);
    settings.execution.cancellationFlag = signal;
    refused(expired, PathStatus::cancelled);
    require(!work && !hosts, "outer cancellation preserves precedence");
}
} // namespace
void budgetContracts() {
    deadlineConversion();
    policyLimits();
    executionLimits();
}
} // namespace cbs_test
