// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>

namespace rgn {
struct SearchShortcutLookup {
    SearchSourceStatus status;
    std::optional<SearchTransition> transition;
};

// Optional capability of a SearchSpace. A ready empty result means there is
// no usable direct link. A returned action joins these exact ordered states
// and remains descriptive under the space revision. Uses the caller's credit.
class SearchShortcutSource {
public:
    virtual ~SearchShortcutSource() = default;
    virtual bool supportsShortcuts() const noexcept = 0;
    virtual SearchShortcutLookup shortcut(SearchState from, SearchState target, WorkContext&) = 0;
};
} // namespace rgn
