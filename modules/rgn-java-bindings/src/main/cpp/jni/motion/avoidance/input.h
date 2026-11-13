// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "population.h"
#include "contingency.h"
#include <rgn/movement/engagement.h>
#include <list>
#include <vector>

namespace rgn_java::jni::avoidance {
// One synchronous borrow. Stable native facts/adapters, never an authority,
// renewed grant, root registry or copy of the population's spatial index.
class Input {
public:
    Input(JNIEnv&, jobject, bool coordinated, rgn::WorkBudget&, std::pmr::memory_resource&);
    Input(const Input&) = delete;
    const rgn::AvoidancePhaseInput* get() const {
        return value_ ? &*value_ : nullptr;
    }

private:
    const Branch& branch(JNIEnv&, jobject, rgn::WorkBudget&);
    const Window& window(JNIEnv&, jobject, rgn::WorkBudget&);
    void commitments(JNIEnv&, jobject, rgn::WorkBudget&);
    void permit(JNIEnv&, jobject, rgn::WorkBudget&);
    std::optional<rgn::AvoidancePopulation> population_;
    rgn::QuotaResource memory_;
    std::size_t maximumPeers_{}, maximumBranches_{}, maximumCallbackBytes_{};
    std::pmr::vector<rgn::MovementEngagement> engagements_;
    std::pmr::list<Branch> branches_;
    std::pmr::list<Window> windows_;
    std::pmr::vector<rgn::AvoidanceCommitment> commitments_;
    std::pmr::vector<rgn::MovementPhasePeer> peers_;
    std::optional<rgn::MovementPhasePermit> permit_;
    std::optional<rgn::AvoidancePhaseInput> value_;
};
}
