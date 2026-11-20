// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/action.h>
#include <vector>

namespace rgn::mission_detail {
struct ActionSchema {
    MissionActionId id;
    MissionValueKind input, output;
    std::size_t firstClaim, lastClaim;
    bool resumable;
};

struct ActionClaim {
    MissionResourceId id;
    std::size_t slot{};
};

struct ActionPlanStorage {
    using Operation = MissionActionBuilder::Operation;
    struct Node {
        Operation operation;
        std::size_t parent, end;
        MissionActionId action;
        MissionValue input;
        std::size_t schema{}, leaves{};
    };

    explicit ActionPlanStorage(std::pmr::memory_resource& memory)
        : nodes(&memory), actions(&memory), claims(&memory) {}
    std::pmr::vector<Node> nodes;
    std::pmr::vector<ActionSchema> actions;
    std::pmr::vector<ActionClaim> claims;
    std::size_t resourceCount{};
};

enum class ActionLeafPhase {
    pending,
    issued,
    accepted,
    succeeded,
    interrupted,
    failed
};

struct ActionNodeState {
    std::size_t remaining{}, nextChild{};
    std::uint64_t attempt{};
    ActionLeafPhase phase{ActionLeafPhase::pending};
    bool stopSent{};
    std::optional<MissionValue> result;
};

struct ActionRunStorage {
    explicit ActionRunStorage(std::pmr::memory_resource& memory)
        : nodes(&memory), claimed(&memory) {}
    std::shared_ptr<const ActionPlanStorage> plan;
    std::pmr::vector<ActionNodeState> nodes;
    std::pmr::vector<std::uint8_t> claimed;
    const QuotaResource* memory{};
    MissionActionScope scope{};
    std::uint64_t sequence{};
    std::size_t active{}, maximumConcurrent{}, stopCursor{};
    // The first terminal intent controls the end of this run.
    std::optional<MissionActionPhase> stopOutcome;
    std::optional<MissionActionWait> cachedWait;
};

inline std::span<const ActionClaim> claimRange(const ActionPlanStorage& plan,
                                               const ActionSchema& schema) noexcept {
    return std::span(plan.claims).subspan(schema.firstClaim, schema.lastClaim - schema.firstClaim);
}

struct ReadyAction {
    std::optional<std::size_t> invocation;
    MissionActionWait wait;
};

ReadyAction chooseAction(const ActionRunStorage&, WorkBudget&) noexcept;
}
