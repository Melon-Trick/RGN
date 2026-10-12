#pragma once

#include <rgn/motion/control/cbs/budget/contract.h>
#include <rgn/motion/control/cbs/execution_control.h>
#include <rgn/motion/control/cbs/search/contract.h>

#include <functional>

namespace rgn::coordination_detail {
// Implements CbsWorkAdmission. Preserve precedence: configured execution,
// incoming execution, host admission, quota, then one retained work increment.
// Controls, host callback, settings and counter are borrowed for this preview.
// A callback may throw; no refused unit or additional allocation is recorded.
class CbsExecutionAdmission {
public:
    CbsExecutionAdmission(const QueryControl& control,
                          const NavigationReservationCbsSettings& settings,
                          const std::function<PathStatus()>& host,
                          std::size_t& expanded)
        : CbsExecutionAdmission(control, settings, host, expanded, composeCbsBudget(settings)) {}
    CbsExecutionAdmission(const QueryControl& control,
                          const NavigationReservationCbsSettings& settings,
                          const std::function<PathStatus()>& host,
                          std::size_t& expanded,
                          CbsBudgetPlan budget)
        : control_(control), settings_(settings), host_(host), expanded_(expanded),
          budget_(budget) {}

    [[nodiscard]] const CbsBudgetPlan& budget() const noexcept {
        return budget_;
    }

    /// Boundary check without a host call or work charge, also used before output.
    void check() const {
        motion_detail::checkCbsExecution(control_, settings_);
        if (execution_detail::interruption({}, budget_.deadline)
            == execution_detail::Interruption::timedOut)
            throw query_detail::QueryFailure(PathStatus::timedOut);
    }
    void operator()() const {
        check();
        if (host_) {
            const auto status = host_();
            if (status != PathStatus::success)
                throw query_detail::QueryFailure(status);
        }
        if (expanded_ >= budget_.maximumExpansions)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        ++expanded_;
    }

private:
    const QueryControl& control_;
    const NavigationReservationCbsSettings& settings_;
    const std::function<PathStatus()>& host_;
    std::size_t& expanded_;
    const CbsBudgetPlan budget_;
};
} // namespace rgn::coordination_detail
