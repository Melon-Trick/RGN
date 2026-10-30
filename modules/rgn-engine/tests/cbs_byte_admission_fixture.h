#pragma once
#include <rgn/motion/control/cbs/difference_bounds/bounded_int8.h>

#include "cbs_constraint_admission_fixture.h"
namespace cbs_test::byte_admission {
template <class Policy>
void suite(const Policy& policy) {
    constraint_admission::Campaign campaign;
    for (std::size_t count : {1U, 2U, 3U, 8U, 24U, 64U})
        for (std::size_t cap : {7U, 127U})
            constraint_admission::sample<constraint_admission::Bands>(
                rgn::coordination_detail::ReservationBoundedInt8DifferenceBoundsLayout{},
                policy,
                count,
                cap,
                campaign);
    if (campaign.cases != 504 || campaign.prefixes != 4032)
        throw std::runtime_error("byte admission boundary/prefix campaign incomplete");
    std::cout << "byte_constraint_admission_cases=" << campaign.cases
              << " paid_prefixes=" << campaign.prefixes << '\n';
}
inline void verify() {
    suite(rgn::coordination_detail::CbsDefaultDifferenceConstraintAdmission{});
    suite(constraint_admission::ForwardAdmission{});
}
} // namespace cbs_test::byte_admission
