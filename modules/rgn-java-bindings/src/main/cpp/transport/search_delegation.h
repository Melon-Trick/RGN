// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <list>

namespace rgn_java::search_wire {
struct SourceScope;
// Private component of AlgorithmQuery: no independent handle or lifetime.
class SearchDelegation {
public:
    SearchDelegation(const rgn::SearchRegistry&,
                     RgnSearchDelegationLimits,
                     rgn::SearchSpace&,
                     rgn::SearchState,
                     rgn::WorkBudget&,
                     rgn::SearchLimits,
                     rgn::QuotaResource&);
    void clear() noexcept {
        children_.clear();
    }
    uint64_t controlBytes() const noexcept {
        return controlBytes_;
    }
    uint64_t states() const noexcept {
        return states_;
    }
    uint64_t queued() const noexcept {
        return queued_;
    }
    uint64_t creationExpansions() const noexcept {
        return creationExpansions_;
    }
    enum class Operation {
        read,
        advance,
        cancel,
        copy
    };
    RgnStatus
    create(SourceScope&, RgnSearchKey, const RgnSearchLimits*, uint64_t*, RgnSearchReport*);
    RgnStatus operate(SourceScope&,
                      uint64_t,
                      Operation,
                      uint64_t,
                      RgnSearchPathStep*,
                      uint64_t*,
                      RgnSearchReport*);

private:
    struct Ledger {
        RgnSearchDelegationLimits limits;
        uint64_t created{};
    };
    struct Frame;
    static thread_local Frame* active;
    struct Child {
        uint64_t id;
        std::unique_ptr<rgn::SearchQuery> query;
    };
    void record(const rgn::SearchReport&, const rgn::SearchReport&) noexcept;
    const rgn::SearchRegistry& registry_;
    rgn::SearchSpace& source_;
    rgn::SearchState initial_;
    rgn::WorkBudget& work_;
    rgn::SearchLimits limits_;
    rgn::QuotaResource& memory_;
    Ledger local_;
    Ledger* ledger_;
    uint64_t depth_{}, reservedStates_{}, reservedQueued_{};
    uint64_t creationExpansions_;
    uint64_t states_{}, queued_{}, controlBytes_{};
    std::pmr::list<Child> children_;
};
}
