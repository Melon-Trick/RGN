#pragma once

#include <rgn/motion/control/reservation_cbs_control.h>
#include <rgn/motion/control/reservation_cbs_search_admission.h>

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
        : control_(control), settings_(settings), host_(host), expanded_(expanded) {}

    void operator()() const {
        motion_detail::checkCbsExecution(control_, settings_);
        if (host_) {
            const auto status = host_();
            if (status != PathStatus::success)
                throw query_detail::QueryFailure(status);
        }
        if (expanded_ >= settings_.maximumExpansions)
            throw query_detail::QueryFailure(PathStatus::budgetExceeded);
        ++expanded_;
    }

private:
    const QueryControl& control_;
    const NavigationReservationCbsSettings& settings_;
    const std::function<PathStatus()>& host_;
    std::size_t& expanded_;
};
} // namespace rgn::coordination_detail
