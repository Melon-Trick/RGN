#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/search/navigation_query_filter.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/search_context.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::pathfinding_detail;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << "FAILED: " << message << '\n';
    return condition;
}

class TraceFilter final : public NavigationQueryFilter {
public:
    mutable std::vector<std::pair<Int3, Int3>> calls;
    bool allow(const Volume&, Int3 from, Int3 to) const noexcept override {
        calls.emplace_back(from, to);
        return (from.x + to.y + to.z) % 3 != 0;
    }
};

bool equivalence() {
    bool ok = true;
    std::size_t checks{};
    auto filter = std::make_shared<TraceFilter>();
    for (const float scale : {0.5F, 1.0F, 2.0F}) {
        const Vec3 origin{-7.0F * scale, 11.0F * scale, -3.0F * scale};
        const auto built = Volume::empty({origin, origin + Vec3{8, 8, 8} * scale}, {scale, 0, 512});
        if (!built)
            return false;
        auto& volume = *built.volume;
        std::uint32_t state{1234567};
        for (unsigned world = 0; world < 16; ++world) {
            for (std::int32_t z = 0; z < 8; ++z)
                for (std::int32_t y = 0; y < 8; ++y)
                    for (std::int32_t x = 0; x < 8; ++x) {
                        state = state * 1664525U + 1013904223U;
                        static_cast<void>(volume.setOccupied(Int3{x, y, z}, (state >> 28U) == 0));
                    }
            for (const auto connectivity : {6, 18, 26})
                for (const auto radius : {0.0F, 0.25F * scale, 0.75F * scale})
                    for (const Int3 from : {Int3{0, 0, 0}, Int3{3, 3, 3}, Int3{7, 6, 7}})
                        for (const bool policy : {false, true}) {
                            QueryOptions options;
                            options.search.connectivity = connectivity;
                            options.traversal.agentRadius = radius;
                            if (policy)
                                options.policies.queryFilter = filter;
                            const PreparedPathQuery query{
                                volume, {}, {}, options, from, {}, volume.revision()};
                            std::array<Int3, 26> storage;
                            const auto neighbours =
                                volume.freeNeighbours(from, storage, connectivity, radius);
                            const GridNeighbourSupport support(from, neighbours);
                            for (const auto to : neighbours) {
                                filter->calls.clear();
                                SearchContext direct(nullptr);
                                const auto expected =
                                    diagonalTransitionAllowed(query, direct, from, to);
                                const auto calls = filter->calls;
                                filter->calls.clear();
                                SearchContext reused(nullptr);
                                const auto actual =
                                    diagonalTransitionAllowed(query, reused, from, to, support);
                                ok &= require(actual == expected,
                                              "support changed diagonal admission");
                                ok &= require(filter->calls == calls,
                                              "support changed policy call order");
                                ok &= require(direct.lineOfSightChecks == reused.lineOfSightChecks,
                                              "support changed search telemetry");
                                ++checks;
                            }
                        }
        }
    }
    std::cout << "equivalence_checks=" << checks << '\n';
    return checks > 10'000 && ok;
}

bool localAdmission() {
    const auto built = Volume::empty({{0, 0, 0}, {5, 5, 5}}, {1, 0, 512});
    if (!built)
        return false;
    auto& volume = *built.volume;
    const Int3 from{2, 2, 2};
    QueryOptions options;
    options.traversal.agentRadius = 0.25F;
    const PreparedPathQuery query{volume, {}, {}, options, from, {}, volume.revision()};
    std::array<Int3, 26> storage;
    const auto neighbours = volume.freeNeighbours(from, storage, 26, options.traversal.agentRadius);
    const GridNeighbourSupport support(from, neighbours);
    const auto before = volume.clearanceFieldStats();
    SearchContext direct(nullptr);
    for (const auto to : neighbours)
        if (!diagonalTransitionAllowed(query, direct, from, to))
            return false;
    const auto baseline = volume.clearanceFieldStats();
    SearchContext reused(nullptr);
    for (const auto to : neighbours)
        if (!diagonalTransitionAllowed(query, reused, from, to, support))
            return false;
    const auto after = volume.clearanceFieldStats();
    bool ok = require(baseline.queryCount > before.queryCount,
                      "reference must exercise repeated positive-radius clearance queries");
    ok &= require(after.queryCount == baseline.queryCount,
                  "expansion support must not repeat clearance queries");
    ok &= require(after.cachedSampleCount == baseline.cachedSampleCount
                      && after.cachedTileCount == baseline.cachedTileCount,
                  "support must not add retained clearance storage");
    ok &= require(sizeof(GridNeighbourSupport) == sizeof(std::uint32_t),
                  "support must remain one stack-local word");
    ok &= require(!support.containsOffset({}) && !support.containsOffset({2, 0, 0})
                      && !support.containsOffset({0, -2, 0}) && !support.containsOffset({0, 0, 2}),
                  "support must reject self and non-neighbour offsets");
    std::cout << "reference_clearance_queries=" << baseline.queryCount - before.queryCount
              << "\nreused_clearance_queries=" << after.queryCount - baseline.queryCount << '\n';
    return ok;
}

bool refreshedWorld() {
    const auto built = Volume::empty({{0, 0, 0}, {5, 5, 5}}, {1, 0, 512});
    if (!built)
        return false;
    auto& volume = *built.volume;
    const Int3 from{2, 2, 2}, to{3, 3, 3}, intermediate{3, 2, 2};
    QueryOptions options;
    std::array<Int3, 26> storage;
    bool ok = true;
    for (const bool blocked : {false, true, false, true}) {
        static_cast<void>(volume.setOccupied(intermediate, blocked));
        const PreparedPathQuery query{volume, {}, {}, options, from, to, volume.revision()};
        const GridNeighbourSupport support(from, volume.freeNeighbours(from, storage));
        SearchContext context(nullptr);
        ok &= require(diagonalTransitionAllowed(query, context, from, to, support) == !blocked,
                      "a fresh expansion must reflect obstacle insertion/removal");
    }
    return ok;
}

class MutatingFilter final : public NavigationQueryFilter {
public:
    explicit MutatingFilter(Volume& volume) : volume_(volume) {}
    bool allow(const Volume&, Int3, Int3) const noexcept override {
        if (!changed_) {
            changed_ = true;
            static_cast<void>(volume_.setOccupied(Int3{3, 2, 2}, true));
        }
        return true;
    }

private:
    Volume& volume_;
    mutable bool changed_{};
};

bool staleAdmission() {
    const auto built = Volume::empty({{0, 0, 0}, {5, 5, 5}}, {1, 0, 512});
    if (!built)
        return false;
    QueryOptions options;
    options.hierarchy.enabled = false;
    options.policies.queryFilter = std::make_shared<MutatingFilter>(*built.volume);
    const auto result =
        NavigationPlanner::findPath(*built.volume, {2.5F, 2.5F, 2.5F}, {4.5F, 4.5F, 4.5F}, options);
    return require(result.status == PathStatus::staleVolume && result.path.empty(),
                   "policy mutation after neighbour capture must reject mixed-generation support");
}
} // namespace

int main() {
    const bool equivalent = equivalence();
    const bool admission = localAdmission();
    const bool refreshed = refreshedWorld();
    const bool stale = staleAdmission();
    return equivalent && admission && refreshed && stale ? EXIT_SUCCESS : EXIT_FAILURE;
}
