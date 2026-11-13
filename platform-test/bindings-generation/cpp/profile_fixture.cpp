// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile_fixture.h"
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <stdexcept>

namespace rgn_probe {
rgn::NavigationConfigurationInput profileFixtureInput(rgn::NavigationCaptureLimits limits,
                                                      rgn::NavigationOverridePolicy policy,
                                                      rgn::WorkBudget& work,
                                                      std::pmr::memory_resource& memory) {
    // Deliberate host fixture values, isolated from all product source sets.
    rgn::NavigationSettings common{std::string(rgn::searchAlgorithms::aStar),
                                   {1024, 4096, 1 << 20},
                                   {1024, .001, .001},
                                   {32, 1 << 20, 1 << 20},
                                   {.001, .001, .001, .125, 1024},
                                   1 << 20};
    auto captured = rgn::NavigationConfigurationBuilder()
                        .common(common, {1, 1})
                        .requestPolicy(policy)
                        .capture(limits, work, memory);
    if (!captured.input)
        throw std::runtime_error("Native host fixture input capture refused");
    return std::move(*captured.input);
}
namespace {
class Graph final : public rgn::SearchSpace {
public:
    rgn::SourceRevision revision() const noexcept override {
        return {71, 1};
    }
    rgn::SearchEvaluation evaluate(rgn::SearchState state, rgn::WorkContext& context) override {
        if (!context.work.consume(1))
            return {rgn::SearchSourceStatus::workLimit, false, 0};
        return {rgn::SearchSourceStatus::ready, state.value == 2, state.value == 2 ? 0. : 1.};
    }
    rgn::SearchSourceStatus
    expand(rgn::SearchState state, rgn::SearchTransitionSink& sink, rgn::WorkContext&) override {
        if (state.value == 0) {
            if (!sink.offer({{2}, {2}, 3, 0}) || !sink.offer({{1}, {1}, 1, 0}))
                return rgn::SearchSourceStatus::workLimit;
        } else if (state.value == 1 && !sink.offer({{2}, {2}, 1, 0}))
            return rgn::SearchSourceStatus::workLimit;
        return rgn::SearchSourceStatus::ready;
    }
};
}
rgn::SearchReport profileFixtureSearch(const rgn::NavigationProfile& profile,
                                       std::uint64_t credits,
                                       std::size_t scratchBytes,
                                       std::uint64_t maximumExpansions) {
    Graph graph;
    rgn::WorkBudget work(credits);
    rgn::QuotaResource memory(scratchBytes, *std::pmr::new_delete_resource());
    rgn::SearchRegistry registry;
    auto query = registry.create(profile.configuration.values().strategy,
                                 graph,
                                 {0},
                                 work,
                                 profile.configuration.values().search,
                                 memory);
    if (!query.query)
        throw std::runtime_error("Native profile search creation refused");
    return query.query->advance(maximumExpansions);
}
}
