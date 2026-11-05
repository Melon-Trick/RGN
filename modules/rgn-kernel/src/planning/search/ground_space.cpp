// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/ground_search.h>

namespace rgn {
SearchEvaluation GroundSearchSpace::evaluate(SearchState state, WorkContext&) {
    const bool valid = state.value < mesh_.polygons().size() && goal_ < mesh_.polygons().size();
    return {
        valid ? SearchSourceStatus::ready : SearchSourceStatus::invalid, state.value == goal_, 0};
}
SearchSourceStatus
GroundSearchSpace::expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) {
    const auto polygons = mesh_.polygons();
    const auto corners = mesh_.corners();
    if (state.value >= polygons.size() || goal_ >= polygons.size())
        return SearchSourceStatus::invalid;
    const auto& polygon = polygons[state.value];
    if (polygon.firstCorner > corners.size()
        || polygon.cornerCount > corners.size() - polygon.firstCorner)
        return SearchSourceStatus::invalid;
    // For D corners, O(D) time and O(1) auxiliary/retained space. No geometry
    // copied per query; sink/allocator/search costs are outside this adapter.
    // Every inspected boundary consumes work, including absent neighbors.
    for (std::size_t index = polygon.firstCorner; index < polygon.firstCorner + polygon.cornerCount;
         ++index) {
        if (!context.work.consume(1))
            return SearchSourceStatus::invalid;
        const auto neighbor = corners[index].neighbor;
        if (!neighbor)
            continue;
        if (*neighbor >= polygons.size())
            return SearchSourceStatus::invalid;
        const auto cost = (polygons[*neighbor].center - polygon.center).length();
        if (!sink.offer({{*neighbor}, {index}, cost, 0}))
            return SearchSourceStatus::invalid;
    }
    return SearchSourceStatus::ready;
}
} // namespace rgn
