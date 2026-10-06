#pragma once
#include <rgn/framework/assignment/linear_assignment_contract.h>

#include <cstddef>
#include <cstdint>
#include <span>
namespace rgn::coordination_detail {
// Readonly admitted integer weights on the same snapshot. Global max minus
// weight converts maximization into nonnegative minimization. All inputs<2^53,
// so conversion is exact; final certificate uses original integer weights,
// independently of floating solver potentials or optimality. Borrow only.
template <class Context>
class CbsIntegerWeightAssignmentDomain {
    Context& context_;
    std::span<const std::uint64_t> weights_;
    std::size_t count_;
    std::uint64_t maximum_;

public:
    CbsIntegerWeightAssignmentDomain(Context& context,
                                     std::span<const std::uint64_t> weights,
                                     std::size_t count,
                                     std::uint64_t maximum) noexcept
        : context_(context), weights_(weights), count_(count), maximum_(maximum) {}
    void check() {
        context_.expand();
    }
    // Matrix is already admitted and certified: this pure integer read is not
    // another pair probe. Augmentation/potential steps still call check(), with
    // at most64 reduced-cost reads between checks; physical/cached probes were
    // separately paid during matrix collection. No work credit from metadata.
    double cost(std::size_t a, std::size_t b) {
        return static_cast<double>(maximum_ - weights_[a * count_ + b]);
    }
};
} // namespace rgn::coordination_detail
