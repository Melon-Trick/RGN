// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../factory.h"
#include "../../../support/callback_dispatch.h"
#include "../../../support/query_context.h"
#include <rgn/support/quota_resource.h>
#include <list>
#include <optional>

namespace rgn_java::jni::navigation::factory {
namespace values {
struct MethodIds;
}
struct RegistryState {
    RegistryState(JNIEnv&, RegistryLimits, DelegationLimits, jobject);
    ~RegistryState();
    void retire(jobject) noexcept;
    RegistryReport report(OperationStatus = OperationStatus::ready) const noexcept;
    const RegistryLimits limits;
    const DelegationLimits delegation;
    rgn::WorkBudget setup;
    GlobalReference life;
    jmethodID retireMethod{};
    rgn::SearchRegistry registry;
    rgn::IncrementalSearchRegistry repair;
    std::size_t strategies{}, keyBytes{}, liveQueries{}, definitionBytes{};
    std::uint64_t retirementFailures{};
};
struct Definition {
    Definition(JNIEnv&, jobject);
    ~Definition();
    CallbackDispatch dispatch;
    std::unique_ptr<values::MethodIds> methods;
    static std::size_t controlBytes() noexcept;
};
class CallbackMemory final : public std::pmr::memory_resource {
public:
    CallbackMemory(std::size_t maximum, std::pmr::memory_resource& upstream)
        : maximum_(maximum), upstream_(upstream) {}
    bool visit(std::size_t) noexcept;
    ResourceFailure failure() const noexcept {
        return failure_;
    }

private:
    void* do_allocate(std::size_t, std::size_t) override;
    void do_deallocate(void*, std::size_t, std::size_t) override;
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    const std::size_t maximum_;
    std::pmr::memory_resource& upstream_;
    std::size_t visited_{}, resident_{};
    ResourceFailure failure_{};
};
class Query;
struct Scope {
    Scope(Query&, std::uint64_t maximumExpansions, std::size_t payload);
    explicit Scope(Scope& parent);
    ~Scope();
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    static Scope* find(std::uint64_t);
    static void conversionFailed(std::uint64_t) noexcept;
    std::uint64_t token() const noexcept;
    bool visit(std::size_t) noexcept;
    rgn::SearchSourceStatus status() const noexcept;
    void fail(rgn::SearchSourceStatus) noexcept;
    Query& owner;
    CallbackMemory memory;
    CallbackMemory& callbackMemory;
    rgn::WorkContext context;
    std::optional<SuspendedQueryScope> suspended;
    std::optional<QueryScope> borrow;
    Scope* previous;
    rgn::SearchSourceStatus problem{rgn::SearchSourceStatus::ready};
    bool busy{}, canQuery{true}, canCreate{true}, stopped{};
    std::uint64_t sourceCalls{}, expansions{}, generated{}, maximumExpansions;
    std::span<rgn::SearchPathStep> output;
    std::size_t written{};
};
struct Ledger {
    DelegationLimits limits;
    std::uint64_t created{};
};
struct Delegating {
    Delegating(Ledger&, std::uint64_t depth, std::uint64_t remaining);
    ~Delegating();
    static thread_local Delegating* current;
    Ledger& ledger;
    const std::uint64_t depth, remaining;
    Delegating* previous;
};
class Query final : public rgn::SearchQuery {
public:
    Query(std::shared_ptr<RegistryState>,
          std::shared_ptr<Definition>,
          rgn::SearchSpace&,
          rgn::SearchState,
          rgn::WorkBudget&,
          rgn::SearchLimits,
          std::pmr::memory_resource&);
    ~Query() override;
    rgn::SearchReport report() const noexcept override;
    rgn::SearchReport advance(std::uint64_t) override;
    void cancel() noexcept override;
    rgn::SearchCopyStatus copyPath(std::span<rgn::SearchPathStep>) noexcept override;
    DelegateBuild createChild(Scope&, TextInput, rgn::SearchLimits);
    AlgorithmSnapshot child(Scope&, std::uint64_t, std::optional<std::uint64_t>, bool cancel);
    OperationStatus copyChild(Scope&, std::uint64_t, CallbackInput, std::uint64_t);
    rgn::SearchEvaluation evaluate(Scope&, rgn::SearchState);
    rgn::SearchSourceStatus expand(Scope&, rgn::SearchState, CallbackInput);
    rgn::SearchSourceStatus exhaustion(Scope&);
    std::uintptr_t workspace(Scope&, std::size_t, std::size_t);
    rgn::WorkBudget& work() noexcept {
        return work_;
    }
    std::pmr::memory_resource& memory() noexcept {
        return memory_;
    }
    std::size_t callbackBytes() const noexcept {
        return root_->limits.maximumCallbackBytes;
    }
    const Definition& definition() const noexcept {
        return *definition_;
    }
    jobject lease() const noexcept {
        return lease_ ? lease_->get() : nullptr;
    }

private:
    struct Child {
        std::uint64_t id;
        std::unique_ptr<rgn::SearchQuery> query;
    };
    Child* findChild(Scope&, std::uint64_t);
    void account(Scope&, const rgn::SearchReport&, const rgn::SearchReport&);
    void accept(const AlgorithmSnapshot&) noexcept;
    void fail(rgn::SearchStatus) noexcept;
    bool healthy() noexcept;
    void settle(const Scope&) noexcept;
    rgn::SearchCopyStatus copyFailure() const noexcept;
    std::shared_ptr<RegistryState> root_;
    std::shared_ptr<Definition> definition_;
    rgn::SearchSpace& source_;
    const rgn::SearchState initial_;
    rgn::WorkBudget& work_;
    const rgn::SearchLimits limits_;
    rgn::QuotaResource memory_;
    std::pmr::monotonic_buffer_resource workspace_;
    Ledger localLedger_;
    Ledger& ledger_;
    const std::uint64_t depth_, creationExpansions_;
    std::pmr::list<Child> children_;
    std::optional<GlobalReference> lease_;
    rgn::SearchReport result_;
    std::size_t reservedStates_{}, reservedQueued_{}, childStates_{}, childQueued_{},
        childControl_{};
    std::uint64_t nextChild_{1};
    bool retained_{};
};
AlgorithmSnapshot snapshot(const rgn::SearchReport&) noexcept;
rgn::SearchStatus queryStatus(rgn::SearchSourceStatus) noexcept;
OperationStatus operationStatus(rgn::SearchStatus) noexcept;
}
