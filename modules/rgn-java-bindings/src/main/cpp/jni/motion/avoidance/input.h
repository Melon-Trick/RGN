// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "population.h"
#include "contingency.h"
#include <rgn/movement/engagement.h>
#include <list>
#include <vector>

namespace rgn_java::jni::avoidance {
struct InputMetrics {
    std::uint64_t work{};
    std::size_t peakBytes{};
};
struct PublicProposal {
    jobject owner;
    const rgn::MovementObservation& observation;
};
// One synchronous borrow. Stable native facts/adapters, never an authority,
// renewed grant, root registry or copy of the population's spatial index.
class Input {
public:
    Input(JNIEnv&,
          jobject,
          bool coordinated,
          rgn::WorkBudget&,
          std::pmr::memory_resource&,
          jobject conversion = nullptr,
          InputMetrics* = nullptr,
          const PublicProposal* = nullptr);
    Input(const Input&) = delete;
    const rgn::AvoidancePhaseInput* get() const {
        return value_ ? &*value_ : nullptr;
    }

private:
    struct Meter {
        const rgn::WorkBudget& work;
        const rgn::QuotaResource& memory;
        InputMetrics* output;
        std::uint64_t begin;
        void finish() noexcept {
            if (output) {
                output->work = work.used() - begin;
                output->peakBytes = memory.peak();
                output = nullptr;
            }
        }
        ~Meter() {
            finish();
        }
    };
    const Branch& branch(JNIEnv&, jobject, rgn::WorkBudget&);
    const Window& window(JNIEnv&, jobject, rgn::WorkBudget&);
    void admitWire(std::size_t bytes);
    std::optional<rgn::SourceRevision>
    publicAlternative(JNIEnv&, Record&, rgn::AvoidanceCommitment&);
    void commitments(JNIEnv&, jobject, rgn::WorkBudget&);
    void permit(JNIEnv&, jobject, rgn::WorkBudget&);
    void publicPermit(
        JNIEnv&, jobject, jobject conversion, std::size_t selfIndex, const PublicProposal&);
    void permitFields(JNIEnv&, Record&);
    std::optional<rgn::AvoidancePopulation> population_;
    std::optional<rgn::WorkBudget> conversionWork_;
    const bool publicPermit_;
    rgn::QuotaResource memory_;
    Meter meter_;
    std::size_t maximumPeers_{}, maximumBranches_{}, maximumCallbackBytes_{};
    std::optional<std::size_t> wireRemaining_;
    std::pmr::vector<rgn::MovementEngagement> engagements_;
    std::pmr::list<Branch> branches_;
    std::pmr::list<Window> windows_;
    std::pmr::vector<rgn::AvoidanceCommitment> commitments_;
    std::pmr::vector<rgn::MovementPhasePeer> peers_;
    std::optional<rgn::MovementPhasePermit> permit_;
    std::optional<rgn::AvoidancePhaseInput> value_;
};
}
