// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../journey.h"
#include <stdexcept>

namespace rgn::studio::navigation_detail {
class RegionalAnchorSource final : public MovementSource {
public:
    RegionalAnchorSource(SourceRevision revision, MovementState anchor) noexcept
        : revision_(revision), anchor_(anchor) {}
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    MovementNodeResult state(SearchState id, WorkContext&) override {
        return id.value == 0 ? MovementNodeResult{SearchSourceStatus::ready, anchor_}
                             : MovementNodeResult{SearchSourceStatus::invalid, {}};
    }
    SearchSourceStatus expand(SearchState, MovementTransitionSink&, WorkContext&) override {
        return SearchSourceStatus::ready;
    }
    MovementLookup describe(SearchAction, WorkContext&) override {
        return {SearchSourceStatus::invalid, {}};
    }

private:
    SourceRevision revision_;
    MovementState anchor_;
};

inline NavigationConfiguration regionalConfiguration(const JourneySettings& settings,
                                                     SourceRevision revision) {
    // The regional provider supplies its own models. Common settings and
    // quotas still pass through the same public navigation configuration.
    auto result = NavigationConfigurationBuilder()
                      .common({settings.strategy,
                               settings.searchLimits,
                               settings.checks,
                               settings.sequenceLimits,
                               settings.execution,
                               settings.maximumPathBytes},
                              revision)
                      .requestPolicy({})
                      .resolve(revision, settings.maximumStrategyKeyLength);
    if (!result.configuration)
        throw std::invalid_argument("Regional navigation configuration refused");
    return std::move(*result.configuration);
}
}
