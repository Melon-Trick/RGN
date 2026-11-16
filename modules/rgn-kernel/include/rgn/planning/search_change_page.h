// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>

namespace rgn {
enum class SearchChangePageStatus {
    ready,
    invalidRange,
    memoryLimit,
    workLimit
};
struct SearchChangePage {
    SearchChangePageStatus status;
    std::uint64_t work;
    std::span<const SearchState> states;
};

// The view borrows the immutable directory until its last owner releases it.
// maximumOutputBytes caps logical uint64 IDs. Each selected ID costs one credit.
[[nodiscard]] SearchChangePage readSearchChangePage(const SearchChangeSet&,
                                                    std::size_t begin,
                                                    std::size_t count,
                                                    WorkBudget&,
                                                    std::size_t maximumOutputBytes) noexcept;
SearchChangePage readSearchChangePage(
    const SearchChangeSet&&, std::size_t, std::size_t, WorkBudget&, std::size_t) = delete;
} // namespace rgn
