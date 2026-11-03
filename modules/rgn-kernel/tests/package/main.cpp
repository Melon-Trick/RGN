// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/version.h>
#include <rgn/world/geometry.h>
#include <rgn/planning/search_registry.h>

#include <cstdio>
#include <span>

// Compile-only assertions verify transitive C++20 and self-contained public
// metadata through both the build-tree and independently installed package.
constexpr auto versionText = std::span{rgn::version::text};
static_assert(!versionText.empty());
static_assert(versionText.back() == '\0');

namespace {
struct InitialGoal final : rgn::SearchSpace {
    rgn::SearchRevision revision() const noexcept override { return {1, 1}; }
    rgn::SearchEvaluation evaluate(rgn::SearchState, rgn::SearchContext&) override {
        return {rgn::SearchSourceStatus::ready, true, 0};
    }
    rgn::SearchSourceStatus expand(rgn::SearchState, rgn::SearchTransitionSink&, rgn::SearchContext&) override {
        return rgn::SearchSourceStatus::ready;
    }
};
}

int main() {
    const auto bounds = rgn::Aabb::fromCorners({-1, -2, -3}, {1, 2, 3});
    if (!bounds || bounds->center() != rgn::Vec3{}
        || rgn::Vec3{3, 4, 0}.length() != 5) return 2;
    InitialGoal source;
    rgn::WorkBudget work(32);
    rgn::SearchRegistry registry;
    auto created = registry.create(rgn::searchAlgorithms::aStar, source, {0}, work,
        {1, 1, 4096}, *std::pmr::new_delete_resource());
    if (!created.query || created.query->advance(1).status != rgn::SearchStatus::found) return 3;
    return std::puts(rgn::version::text) < 0 ? 1 : 0;
}
