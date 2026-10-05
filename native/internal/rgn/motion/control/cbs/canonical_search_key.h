#pragma once
#include <rgn/motion/control/reservation_cbs_retention_contract.h>

#include <memory_resource>
#include <vector>
namespace rgn::coordination_detail {
template <class DomainState, class OptionType>
struct CbsCanonicalSearchKey {
    using State = DomainState;
    using Option = OptionType;
    explicit CbsCanonicalSearchKey(std::pmr::memory_resource* memory)
        : options(memory), constraints(memory) {}
    std::pmr::vector<OptionType> options;
    DomainState constraints;
};
} // namespace rgn::coordination_detail
