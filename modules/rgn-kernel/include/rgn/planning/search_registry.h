// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace rgn {
namespace searchAlgorithms {
inline constexpr std::string_view aStar = "rgn.astar";
inline constexpr std::string_view dijkstra = "rgn.dijkstra";
inline constexpr std::string_view thetaStar = "rgn.thetastar";
inline constexpr std::string_view lazyThetaStar = "rgn.lazythetastar";
inline constexpr std::string_view lpaStar = "rgn.lpastar";
inline constexpr std::string_view dStarLite = "rgn.dstarlite";
inline constexpr std::string_view dStar = "rgn.dstar";
}
using SearchFactory = std::function<std::unique_ptr<SearchQuery>(
    SearchSpace&, SearchState, WorkBudget&, SearchLimits, std::pmr::memory_resource&)>;
enum class SearchCreationStatus {
    ready,
    unknownStrategy,
    invalidFactory,
    allocationFailure,
    callbackFailure
};
struct SearchCreation {
    SearchCreationStatus status;
    std::unique_ptr<SearchQuery> query;
};
// Host-owned composition, no global registry. Keys/factories are retained until
// registry destruction, outside per-query quotas. Queries own their algorithm;
// an extension factory must transfer/own any context its query needs afterwards.
// Registration and creation are serialized. No replacement of an existing key.
class SearchRegistry {
public:
    SearchRegistry();
    [[nodiscard]] bool add(std::string key, SearchFactory factory);
    [[nodiscard]] bool contains(std::string_view key) const noexcept;
    [[nodiscard]] SearchCreation create(std::string_view key,
                                        SearchSpace& source,
                                        SearchState start,
                                        WorkBudget& work,
                                        SearchLimits limits,
                                        std::pmr::memory_resource& upstream) const noexcept;

private:
    struct KeyHash {
        using is_transparent = void;
        std::size_t operator()(std::string_view key) const noexcept {
            return std::hash<std::string_view>{}(key);
        }
    };
    std::unordered_map<std::string, SearchFactory, KeyHash, std::equal_to<>> factories_;
};
} // namespace rgn
