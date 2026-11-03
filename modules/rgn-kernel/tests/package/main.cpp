// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/version.h>
#include <rgn/world/geometry.h>
#include <rgn/planning/search_registry.h>
#include <rgn/planning/ground_search.h>

#include <cstdio>
#include <array>
#include <span>

// Compile-only assertions verify transitive C++20 and self-contained public
// metadata through both the build-tree and independently installed package.
constexpr auto versionText = std::span{rgn::version::text};
static_assert(!versionText.empty());
static_assert(versionText.back() == '\0');

namespace {
struct InitialGoal final : rgn::SearchSpace {
    rgn::SourceRevision revision() const noexcept override { return {1, 1}; }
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
    // Installed-package regression: force linkage of the Ground implementation
    // and its locally integrated backend through the public SDK only.
    const std::array<rgn::Triangle,2> floor{{{{0,0,0},{0,0,10},{10,0,10}},{{0,0,0},{10,0,10},{10,0,0}}}};
    rgn::WorkBudget groundWork(2000000);
    rgn::RecastGroundBuilder builder;
    auto ground = builder.build({floor,{{0,0,0},rgn::GroundUpAxis::positiveY},
        *rgn::Aabb::fromCorners({-1,-1,-1},{11,5,11}),{7,1}},
        {.5,.25,2,.5,.5,45,1.3F,12,0,0,6,.0001},{1<<24,1<<20,1<<16},groundWork,*std::pmr::new_delete_resource());
    if (ground.status != rgn::GroundBuildStatus::built || !ground.mesh) return 4;
    rgn::GroundSearchSpace topology(*ground.mesh,0,{7,2});
    auto linked = registry.create(rgn::searchAlgorithms::aStar,topology,{0},groundWork,
        {1,1,4096},*std::pmr::new_delete_resource());
    if (!linked.query || linked.query->advance(1).status != rgn::SearchStatus::found) return 5;
    return std::puts(rgn::version::text) < 0 ? 1 : 0;
}
