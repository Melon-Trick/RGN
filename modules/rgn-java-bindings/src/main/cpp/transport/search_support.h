// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/planning/search_registry.h>
#include <memory_resource>

namespace rgn_java::incremental_wire {
struct CallbackContext;
}
namespace rgn_java::search_wire {
class SearchDelegation;
RgnStatus queryStatus(rgn::SearchStatus) noexcept;
void writeReport(const rgn::SearchReport&, RgnSearchReport&) noexcept;
rgn::SearchSourceStatus callbackCode(RgnStatus) noexcept;
// Borrowed view of a search callback. Any retained workspace belongs to the algorithm.
struct SourceScope {
    rgn::WorkContext& context;
    const uint64_t token;
    SourceScope* previous;
    rgn::SearchSourceStatus failure{rgn::SearchSourceStatus::ready};
    bool sourceBusy{}, callbackActive{true}, mayDelegateCreate{true};
    rgn::SearchSpace* source{};
    std::pmr::memory_resource* workspace{};
    // Private AlgorithmQuery component; absent on source/consumer callbacks.
    SearchDelegation* delegation{};
    incremental_wire::CallbackContext* incremental{};
    uint64_t sourceCalls{}, expansions{}, generated{}, maximumExpansions{UINT64_MAX};
    SourceScope(rgn::WorkContext&,
                rgn::SearchSpace* = nullptr,
                std::pmr::memory_resource* = nullptr);
    ~SourceScope();
    void endCallback() noexcept;
    SourceScope(const SourceScope&) = delete;
    SourceScope& operator=(const SourceScope&) = delete;
    rgn::SearchSourceStatus status(rgn::SearchSourceStatus) const noexcept;
};
SourceScope* sourceScope(uint64_t) noexcept;
class SourceSuspension {
public:
    SourceSuspension() noexcept;
    ~SourceSuspension();
    SourceSuspension(const SourceSuspension&) = delete;
    SourceSuspension& operator=(const SourceSuspension&) = delete;

private:
    SourceScope* previous_;
};
RgnStatus shareRegistry(const RgnSearchRegistry*,
                        std::shared_ptr<const rgn::SearchRegistry>&) noexcept;
}
