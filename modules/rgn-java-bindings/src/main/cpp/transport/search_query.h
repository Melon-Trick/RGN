// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/planning/search_registry.h>
#include <rgn/planning/search_graph.h>
#include <memory_resource>

namespace rgn_java::incremental_wire {
struct CallbackContext;
}
namespace rgn_java::search_wire {
class SearchDelegation;
RgnStatus queryStatus(rgn::SearchStatus) noexcept;
void writeReport(const rgn::SearchReport&, RgnSearchReport&) noexcept;
RgnSearchStatistics statistics(const rgn::SearchStatistics&) noexcept;
rgn::SearchSourceStatus sourceCode(uint32_t) noexcept;
rgn::SearchSourceStatus callbackCode(RgnStatus) noexcept;
// One scoped bridge for host sources and algorithm source views. Scratch is
// local; an optional algorithm workspace outlives this callback only by ownership.
struct SourceScope {
    rgn::WorkContext& context;
    rgn::SearchTransitionSink* sink;
    rgn::SearchArcSink* arcSink{};
    const uint64_t token;
    SourceScope* previous;
    rgn::SearchSourceStatus failure{rgn::SearchSourceStatus::ready};
    bool stopped{}, sourceBusy{}, callbackActive{true}, mayDelegateCreate{true};
    rgn::SearchSpace* source{};
    std::pmr::memory_resource* workspace{};
    // Private AlgorithmQuery component; absent on source/consumer callbacks.
    SearchDelegation* delegation{};
    incremental_wire::CallbackContext* incremental{};
    uint64_t sourceCalls{}, expansions{}, generated{}, maximumExpansions{UINT64_MAX};
    std::pmr::monotonic_buffer_resource scratch;
    SourceScope(rgn::WorkContext&,
                rgn::SearchTransitionSink* = nullptr,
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
