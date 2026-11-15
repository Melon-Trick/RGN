// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../factory.h"
#include "../../../support/global_reference.h"
#include "../../../support/query_context.h"
#include <rgn/support/quota_resource.h>

namespace rgn_java::jni::navigation::factory {
struct RegistryState {
    enum class Retirement {
        search,
        repair
    };
    RegistryState(JNIEnv&, RegistryLimits, DelegationLimits, jobject);
    ~RegistryState();
    void retire(jobject, Retirement) noexcept;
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
    std::size_t wireBytes{};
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
struct Ledger {
    DelegationLimits limits;
    std::uint64_t created{};
};
AlgorithmSnapshot snapshot(const rgn::SearchReport&) noexcept;
rgn::SearchStatus queryStatus(rgn::SearchSourceStatus) noexcept;
rgn::SearchStatus queryStatus(OperationStatus) noexcept;
OperationStatus operationStatus(rgn::SearchStatus) noexcept;
[[noreturn]] void raiseScopeRefusal();
}
