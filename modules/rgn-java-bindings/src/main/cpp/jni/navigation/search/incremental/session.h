// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "factory.h"
#include "../detail/factory_state.h"
#include "../../../support/callback_dispatch.h"
#include <list>

namespace rgn_java::jni::navigation::incremental {
namespace values {
struct MethodIds;
}
struct Definition {
    Definition(JNIEnv&, jobject, Capabilities);
    ~Definition();
    CallbackDispatch dispatch;
    std::unique_ptr<values::MethodIds> methods;
    const Capabilities capabilities;
    static std::size_t controlBytes() noexcept;
};
class Session;
struct Scope {
    Scope(Session&,
          std::shared_ptr<const rgn::RevisableSearchGraph>,
          rgn::IncrementalSearchRequest,
          rgn::WorkBudget&,
          std::uint64_t,
          std::optional<Operation> = {},
          const rgn::SearchChangeSet* = nullptr,
          bool inheritCreation = false);
    explicit Scope(Scope&);
    ~Scope();
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    static Scope& find(std::uint64_t);
    static void conversionFailed(std::uint64_t) noexcept;
    bool visit(std::size_t) noexcept;
    bool ready(bool inCopy = false);
    void fail(rgn::SearchSourceStatus) noexcept;
    rgn::SearchSourceStatus status() const noexcept;
    std::uint64_t token() const noexcept;
    Session& owner;
    std::shared_ptr<const rgn::RevisableSearchGraph> graph;
    rgn::IncrementalSearchRequest request;
    rgn::WorkBudget& grant;
    rgn::QuotaResource scratch;
    factory::CallbackMemory localWire;
    factory::CallbackMemory& wire;
    rgn::WorkContext context;
    std::optional<SuspendedQueryScope> suspended;
    std::optional<QueryScope> borrow;
    Scope* previous;
    const rgn::SearchChangeSet* changes;
    const std::optional<Operation> operation;
    std::uint64_t localSteps, *steps, beforeWork, episode;
    std::uint64_t sourceCalls{}, expansions{}, generated{};
    rgn::SearchSourceStatus problem{rgn::SearchSourceStatus::ready};
    bool busy{}, copyOnly{}, canQuery{true}, irreversible{};
    std::span<rgn::SearchPathStep> output;
    std::size_t written{};
};
struct NativeCall {
    explicit NativeCall(Scope&, bool suspend = true);
    ~NativeCall();
    Scope& scope;
    std::optional<SuspendedQueryScope> suspended;
};
struct Creating {
    Creating(factory::Ledger&, std::uint64_t, std::uint64_t&);
    ~Creating();
    static thread_local Creating* current;
    factory::Ledger& ledger;
    std::uint64_t depth, &steps;
    Creating* previous;
};
class Session final : public rgn::IncrementalSearchSession {
public:
    Session(std::shared_ptr<factory::RegistryState>,
            std::shared_ptr<Definition>,
            std::shared_ptr<const rgn::RevisableSearchGraph>,
            rgn::IncrementalSearchRequest,
            rgn::IncrementalSearchLimits,
            rgn::WorkBudget&,
            std::pmr::memory_resource&);
    ~Session() override;
    rgn::IncrementalSearchReport report() const noexcept override;
    rgn::IncrementalSearchReport advance(std::uint64_t) override;
    rgn::IncrementalSearchUpdate update(std::shared_ptr<const rgn::RevisableSearchGraph>,
                                        const rgn::SearchChangeSet&,
                                        rgn::IncrementalSearchRequest,
                                        rgn::WorkBudget&) override;
    rgn::IncrementalSearchUpdate reanchor(rgn::IncrementalSearchRequest, rgn::WorkBudget&) override;
    rgn::IncrementalSearchUpdate refresh(rgn::IncrementalSearchRequest, rgn::WorkBudget&) override;
    void cancel() noexcept override;
    rgn::SearchCopyStatus copyPath(std::span<rgn::SearchPathStep>) noexcept override;
    rgn::SearchPresence presence(Scope&, rgn::SearchState);
    rgn::SearchBound estimate(Scope&, rgn::SearchState, rgn::SearchState);
    rgn::SearchSourceStatus
    arcs(Scope&, rgn::SearchState, rgn::SearchAdjacency, factory::CallbackInput);
    std::uintptr_t workspace(Scope&, std::size_t, std::size_t);
    DelegateReport createChild(Scope&, factory::TextInput, rgn::IncrementalSearchLimits);
    DelegateReport child(Scope&, std::uint64_t, std::optional<std::uint64_t>, bool cancel);
    DelegateMutation mutateChild(Scope&, std::uint64_t);
    factory::OperationStatus releaseChild(Scope&, std::uint64_t);
    factory::OperationStatus
    copyChild(Scope&, std::uint64_t, factory::CallbackInput, std::uint64_t);
    const Definition& definition() const noexcept {
        return *definition_;
    }
    const rgn::IncrementalSearchLimits& limits() const noexcept {
        return limits_;
    }
    std::size_t callbackBytes() const noexcept {
        return root_->limits.maximumCallbackBytes;
    }
    std::pmr::memory_resource& upstream() noexcept {
        return upstream_;
    }

private:
    struct Child {
        std::uint64_t id;
        rgn::IncrementalSearchLimits limits;
        rgn::WorkBudget* grant;
        std::uint64_t episode;
        std::unique_ptr<rgn::IncrementalSearchSession> value;
        rgn::IncrementalSearchReport cached{};
        std::size_t pendingTracked{};
        bool uncertain{};
    };
    using Children = std::pmr::list<Child>;
    Child* findChild(Scope&, std::uint64_t);
    Children::iterator eraseChild(Children::iterator) noexcept;
    void record(Scope&, Child&, const rgn::IncrementalSearchReport&) noexcept;
    void prune(std::uint64_t, bool) noexcept;
    bool accept(const AlgorithmSnapshot&, Scope&) noexcept;
    void account(Scope&, bool) noexcept;
    bool healthy(Scope&);
    void fail(rgn::SearchStatus) noexcept;
    rgn::IncrementalSearchUpdate mutate(std::shared_ptr<const rgn::RevisableSearchGraph>,
                                        const rgn::SearchChangeSet*,
                                        rgn::IncrementalSearchRequest,
                                        rgn::WorkBudget&,
                                        Operation);
    std::shared_ptr<factory::RegistryState> root_;
    std::shared_ptr<Definition> definition_;
    std::shared_ptr<const rgn::RevisableSearchGraph> graph_;
    rgn::IncrementalSearchRequest request_;
    const rgn::IncrementalSearchLimits limits_;
    rgn::WorkBudget* grant_;
    std::pmr::memory_resource& upstream_;
    rgn::QuotaResource memory_;
    std::pmr::monotonic_buffer_resource workspace_;
    factory::Ledger localLedger_;
    factory::Ledger& ledger_;
    const std::uint64_t depth_;
    Children children_;
    rgn::IncrementalSearchReport result_{};
    std::optional<GlobalReference> lease_;
    std::size_t reservedStates_{}, reservedQueued_{}, childStates_{}, childQueued_{},
        childControl_{}, childPending_{}, ownPending_{}, pendingLimit_{};
    std::uint64_t ownSteps_{}, ownExpansions_{}, nextChild_{1};
    bool retained_{};
};
AlgorithmSnapshot snapshot(const rgn::IncrementalSearchReport&) noexcept;
}
