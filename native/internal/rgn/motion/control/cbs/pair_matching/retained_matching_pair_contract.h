#pragma once
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>

#include <cstdint>
namespace rgn::coordination_detail {
// Same synchronous pair port plus a paid retained-only query. Outer absence is
// unknown/incomplete/evicted; an inner absent lowerBound is COMPLETE noPath.
// Only exact whole-mask or exact same-route estimates may escape. No geometry,
// normalization, callback retention, inferred completeness or new cost solve.
template <class Oracle>
concept CbsRetainedMatchingPairOracle =
    CbsMatchingPairOracle<Oracle>
    && requires(const Oracle& oracle, std::size_t a, std::size_t b, double current) {
           { oracle.triangleCandidates(a, b) } -> std::same_as<std::uint64_t>;
           { oracle.trianglePossible(a, b) } -> std::same_as<bool>;
           {
               oracle.retained(a, b, current)
           } -> std::same_as<std::optional<CbsMatchingPairCertificate>>;
       };
template <class Oracle, class Retained, class Hint>
class CbsRetainedMatchingPairAdapter {
public:
    CbsRetainedMatchingPairAdapter(const Oracle& oracle, const Retained& retained, const Hint& hint)
        : hint_(hint), oracle_(oracle), retained_(retained) {}
    CbsMatchingPairCertificate operator()(std::size_t a, std::size_t b, double current) const {
        return oracle_(a, b, current);
    }
    std::optional<CbsMatchingPairCertificate>
    retained(std::size_t a, std::size_t b, double current) const {
        return retained_(a, b, current);
    }
    std::uint64_t triangleCandidates(std::size_t a, std::size_t b) const {
        return hint_(a, b);
    }
    bool trianglePossible(std::size_t a, std::size_t b) const {
        return triangleCandidates(a, b) != 0;
    }

private:
    const Hint& hint_;
    const Oracle& oracle_;
    const Retained& retained_;
};
} // namespace rgn::coordination_detail
