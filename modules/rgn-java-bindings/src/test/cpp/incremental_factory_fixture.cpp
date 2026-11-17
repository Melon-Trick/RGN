// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "incremental_factory_fixture.h"
#include <memory>
#include <new>

struct RgnTestIncrementalFactory {
    RgnIncrementalRegistry* registry{};
    RgnTestIncrementalCounts counts{};
    RgnSteeringKey backend{};
};
namespace {
struct Query {
    RgnTestIncrementalFactory& factory;
    uint64_t child{};
};
RgnIncrementalAlgorithmSnapshot snapshot(const RgnIncrementalReport& report) noexcept {
    return {report.search, 0, 0, 0};
}
}
extern "C" RgnTestIncrementalFactory* rgnTestIncrementalCreate(uint32_t strategy) {
    auto owner = std::make_unique<RgnTestIncrementalFactory>();
    if (rgnNavigationBuiltinKey(rgnAlgorithmIncremental, strategy, &owner->backend) != rgnReady)
        return nullptr;
    const RgnSearchRegistryInput limits{1, 128, 8192};
    const RgnSearchDelegationLimits delegation{8, 2, 128};
    RgnSearchRegistryReport report{};
    if (rgnIncrementalRegistryCreate(&limits, &delegation, &owner->registry, &report) != rgnReady)
        return nullptr;
    const RgnIncrementalAlgorithmDefinition definition{
        owner.get(),
        [](void* user,
           uint64_t token,
           const RgnIncrementalFactoryInput* input,
           void** output,
           RgnIncrementalAlgorithmSnapshot* result) {
            auto& factory = *static_cast<RgnTestIncrementalFactory*>(user);
            void* memory{};
            const auto allocated =
                rgnSearchWorkspaceAllocate(token, sizeof(Query), alignof(Query), &memory);
            if (allocated != rgnReady)
                return allocated;
            auto* query = new (memory) Query{factory};
            *output = query;
            ++factory.counts.created;
            RgnIncrementalReport child{};
            const auto code =
                rgnIncrementalDelegateCreate(token,
                                             {factory.backend.data, factory.backend.bytes},
                                             &input->limits,
                                             &query->child,
                                             &child);
            *result = snapshot(child);
            return code;
        },
        [](void* state, uint64_t token, uint64_t steps, RgnIncrementalAlgorithmSnapshot* result) {
            auto& query = *static_cast<Query*>(state);
            ++query.factory.counts.advanced;
            RgnIncrementalReport child{};
            const auto code = rgnIncrementalDelegateAdvance(token, query.child, steps, &child);
            *result = snapshot(child);
            return code;
        },
        [](void* state,
           uint64_t token,
           const RgnIncrementalMutationInput*,
           RgnIncrementalAlgorithmUpdate* result) {
            auto& query = *static_cast<Query*>(state);
            ++query.factory.counts.mutated;
            RgnIncrementalUpdateReport child{};
            const auto code = rgnIncrementalDelegateMutate(token, query.child, &child);
            *result = {child.status, child.problem, snapshot(child.current)};
            return code;
        },
        [](void* state, uint64_t token, RgnSearchPathStep* output, uint64_t capacity) {
            auto& query = *static_cast<Query*>(state);
            ++query.factory.counts.copied;
            RgnIncrementalReport child{};
            uint64_t count{};
            return rgnIncrementalDelegateCopy(token, query.child, output, capacity, &count, &child);
        },
        [](void*) { return RgnStatus{rgnReady}; },
        [](void* state) {
            auto& query = *static_cast<Query*>(state);
            ++query.factory.counts.destroyed;
            query.~Query();
            return RgnStatus{rgnReady};
        },
        rgnIncrementalMovingStart | rgnIncrementalCanRefresh,
        0};
    const RgnSearchKey key{"test.repair", 11};
    if (rgnIncrementalRegistryAdd(owner->registry, key, &definition, &report) != rgnReady) {
        (void)rgnIncrementalRegistryDestroy(owner->registry);
        return nullptr;
    }
    return owner.release();
}
extern "C" RgnIncrementalRegistry* rgnTestIncrementalRegistry(RgnTestIncrementalFactory* owner) {
    return owner->registry;
}
extern "C" RgnTestIncrementalCounts
rgnTestIncrementalCounts(const RgnTestIncrementalFactory* owner) {
    return owner->counts;
}
extern "C" RgnStatus rgnTestIncrementalCloseRegistry(RgnTestIncrementalFactory* owner) {
    if (!owner->registry)
        return rgnReady;
    const auto code = rgnIncrementalRegistryDestroy(owner->registry);
    if (code == rgnReady)
        owner->registry = nullptr;
    return code;
}
extern "C" RgnStatus rgnTestIncrementalDestroy(RgnTestIncrementalFactory* owner) {
    if (!owner)
        return rgnInvalid;
    const auto code = rgnTestIncrementalCloseRegistry(owner);
    if (code == rgnReady)
        delete owner;
    return code;
}
