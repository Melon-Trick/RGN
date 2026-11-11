// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "incremental_factory_fixture.h"
#include <memory>
#include <new>
#include <array>
#include <string_view>

struct RgnTestIncrementalFactory {
    RgnIncrementalRegistry* registry{};
    RgnTestIncrementalCounts counts{};
    struct Entry {
        RgnTestIncrementalFactory* owner{};
        RgnSteeringKey backend{};
        unsigned role{};
    };
    std::array<Entry, 4> entries;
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
    const std::array<uint32_t, 4> algorithms{strategy, rgnLpaStar, rgnDStarLite, rgnDStar};
    for (unsigned i = 0; i < owner->entries.size(); ++i) {
        auto& entry = owner->entries[i];
        entry.owner = owner.get();
        entry.role = i;
        if (rgnNavigationBuiltinKey(rgnAlgorithmIncremental, algorithms[i], &entry.backend)
            != rgnReady)
            return nullptr;
    }
    const RgnSearchRegistryInput limits{4, 128, 8192};
    const RgnSearchDelegationLimits delegation{8, 2, 128};
    RgnSearchRegistryReport report{};
    if (rgnIncrementalRegistryCreate(&limits, &delegation, &owner->registry, &report) != rgnReady)
        return nullptr;
    RgnIncrementalAlgorithmDefinition definition{
        nullptr,
        [](void* user,
           uint64_t token,
           const RgnIncrementalFactoryInput* input,
           void** output,
           RgnIncrementalAlgorithmSnapshot* result) {
            auto& entry = *static_cast<RgnTestIncrementalFactory::Entry*>(user);
            auto& factory = *entry.owner;
            void* memory{};
            const auto allocated =
                rgnSearchWorkspaceAllocate(token, sizeof(Query), alignof(Query), &memory);
            if (allocated != rgnReady)
                return allocated;
            auto* query = new (memory) Query{factory};
            *output = query;
            ++factory.counts.created;
            if (entry.role == 1)
                ++factory.counts.common;
            if (entry.role == 2)
                ++factory.counts.profile;
            if (entry.role == 3)
                ++factory.counts.request;
            RgnIncrementalReport child{};
            const auto code =
                rgnIncrementalDelegateCreate(token,
                                             {entry.backend.data, entry.backend.bytes},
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
    const std::array<std::string_view, 4> keys{
        "test.repair", "test.common", "test.profile", "test.request"};
    for (unsigned i = 0; i < keys.size(); ++i) {
        definition.user = &owner->entries[i];
        if (rgnIncrementalRegistryAdd(
                owner->registry, {keys[i].data(), keys[i].size()}, &definition, &report)
            != rgnReady) {
            (void)rgnIncrementalRegistryDestroy(owner->registry);
            return nullptr;
        }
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

extern "C" RgnStatus rgnTestRepairLayersAssemble(const RgnNavigationProfileAssembly* input,
                                                 const RgnProfileMovementExtensions* extensions,
                                                 const RgnNavigationProfilePolicies* policies,
                                                 const RgnNavigationProfileSearchKeys* search,
                                                 uint32_t role,
                                                 uint64_t scratchBytes,
                                                 uint64_t changedStates,
                                                 RgnNavigationProfile** output,
                                                 RgnNavigationCompositionReport* report) {
    if (role > 2 || !input || !input->options || input->options->repair
        || (input->composition && input->composition->repair))
        return rgnInvalid;
    const RgnNavigationRepairSelection common{
        {"test.common", 11}, {202, 1}, scratchBytes, changedStates};
    const RgnNavigationRepairSelection profile{
        {"test.profile", 12}, {203, 1}, scratchBytes, changedStates};
    const RgnNavigationRepairLayers layers{&common, role ? &profile : nullptr, 128};
    auto status = rgnNavigationProfileAssembleWithRepairLayers(
        input, extensions, policies, search, &layers, output, report);
    if (status != rgnReady || role != 2)
        return status;
    auto* parent = *output;
    *output = nullptr;
    const RgnNavigationRequest request{{300, 1}, {301, 1}};
    const RgnNavigationSections empty{};
    RgnNavigationSectionLimits limits{};
    limits.movement.navigation = {input->input->work, 128, 8, 128, 16, 0};
    limits.movement.inputBytes = 8192;
    limits.movement.movementBytes = 65536;
    const RgnNavigationRepairOverride choice{{"test.request", 12}, scratchBytes, changedStates};
    RgnNavigationSectionReport resolved{};
    status = rgnNavigationProfileResolveSectionsWithStrategies(parent,
                                                               &request,
                                                               &empty,
                                                               nullptr,
                                                               &limits,
                                                               nullptr,
                                                               0,
                                                               nullptr,
                                                               &choice,
                                                               output,
                                                               &resolved);
    const auto retired = rgnNavigationProfileDestroy(parent);
    return status == rgnReady ? retired : status;
}
