// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <array>
#include <cstring>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>
namespace rgn_test::incremental {
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Graph {
    RgnRevision revision{501, 1};
    uint64_t stateCount{4};
    std::vector<RgnSearchArc> edges{
        {0, 1, 101, 3, 0, 0}, {0, 2, 102, 1, 0, 0}, {2, 1, 201, 1, 0, 0}, {1, 3, 103, 0, 0, 0}};
    uint64_t token{}, outgoing{}, incoming{};
    uint32_t exhaustion{rgnSearchSourceReady};
    bool workFail{}, memoryFail{}, invalidEmit{}, throwing{}, metadataThrow{};
    std::function<void()> callback;
    RgnRevisableGraph source() {
        return {
            this,
            [](void* user) -> RgnRevision {
                auto& self = *static_cast<Graph*>(user);
                if (self.metadataThrow)
                    throw std::runtime_error("metadata");
                return self.revision;
            },
            [](void* user, uint64_t token, uint64_t state, RgnSearchPresence* result) {
                auto& self = *static_cast<Graph*>(user);
                self.token = token;
                if (self.callback)
                    self.callback();
                if (self.workFail)
                    (void)rgnSearchConsume(token, UINT64_MAX);
                if (self.memoryFail) {
                    void* ignored{};
                    (void)rgnSearchScratchAllocate(token, UINT64_MAX, 8, &ignored);
                }
                *result = {rgnSearchSourceReady, state < self.stateCount ? 1U : 0U};
                return RgnStatus(rgnReady);
            },
            [](void* user, uint64_t token, uint64_t state, uint32_t direction, uint32_t* result) {
                auto& self = *static_cast<Graph*>(user);
                self.token = token;
                if (self.throwing)
                    throw std::runtime_error("arcs");
                if (direction == rgnSearchOutgoing)
                    ++self.outgoing;
                else
                    ++self.incoming;
                for (auto arc : self.edges) {
                    if ((direction == rgnSearchOutgoing ? arc.from : arc.target) != state)
                        continue;
                    if (self.invalidEmit)
                        arc.reserved = 1;
                    if (rgnSearchArcEmit(token, &arc) != rgnReady)
                        break;
                }
                *result = rgnSearchSourceReady;
                return RgnStatus(rgnReady);
            },
            [](void*, uint64_t, uint64_t, uint64_t, RgnSearchBound* result) {
                *result = {rgnSearchSourceReady, 0, 0};
                return RgnStatus(rgnReady);
            },
            [](void* user) { return static_cast<Graph*>(user)->exhaustion; }};
    }
};
inline RgnIncrementalOpenInput input(Graph& graph, std::string_view key, uint64_t work = 1000000) {
    return {{key.data(), key.size()},
            graph.source(),
            {0, 3, {502, 1}},
            {64, 128, 1 << 20, 65536, 16},
            work,
            128,
            65536};
}
struct Query {
    RgnIncrementalQuery* value{};
    RgnIncrementalReport report{};
    explicit Query(const RgnIncrementalOpenInput& data,
                   const RgnIncrementalRegistry* registry = nullptr) {
        require((registry ? rgnIncrementalOpenWithRegistry(registry, &data, &value, &report)
                          : rgnIncrementalOpen(&data, &value, &report))
                        == rgnReady
                    && value,
                "open native session");
    }
    Query(const Query&) = delete;
    ~Query() {
        if (value)
            (void)rgnIncrementalDestroy(value);
    }
    RgnIncrementalReport finish(uint32_t phase = rgnSearchFound) {
        for (unsigned step = 0; report.search.status == rgnSearchInProgress && step < 512; ++step)
            (void)rgnIncrementalAdvance(value, 1, &report);
        require(report.search.status == phase, "expected native terminal phase");
        return report;
    }
};
using Changes = std::unique_ptr<RgnSearchChanges, decltype(&rgnSearchChangesDestroy)>;
inline RgnSearchChangesInput changesInput(std::span<const uint64_t> states) {
    return {{501, 1}, {501, 2}, states.data(), states.size(), 16, 128, 65536, 100000};
}
inline Changes changes() {
    std::array<uint64_t, 3> states{2, 1, 1};
    auto data = changesInput(states);
    RgnSearchChanges* result{};
    RgnSearchChangesReport report{};
    require(rgnSearchChangesCreate(&data, &result, &report) == rgnReady
                && report.changedStates == 2,
            "canonical shared batch deduplicates original input");
    states.fill(99);
    return Changes(result, rgnSearchChangesDestroy);
}
inline std::vector<RgnSearchPathStep> copy(Query& query) {
    std::vector<RgnSearchPathStep> path(query.report.search.pathSize);
    uint64_t count{};
    require(rgnIncrementalCopyPath(query.value, path.data(), path.size(), &count, &query.report)
                    == rgnReady
                && count == path.size(),
            "whole native path");
    return path;
}
}
