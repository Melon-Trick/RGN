#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/ffi/motion/avoidance/native_api_avoidance_access.h>
#include <beyond_the_stars/ffi/motion/avoidance/native_api_avoidance_intent_shared.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <string_view>
#include <thread>
#include <utility>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsPreparedAvoidanceIntents {
    // Opaque C bookkeeping is excluded from the per-forecast payload quota, but
    // admitted on the shared ledger. The native work and member scratch remain capped.
    RetainedMemoryBudget::Reservation bookkeeping;
    std::unique_ptr<PreparedAvoidanceIntents> value;
    const std::thread::id owner{std::this_thread::get_id()};
    std::mutex mutex;
    bool executing{};
};
namespace {
bool owns(const BtsPreparedAvoidanceIntents* work) {
    return work && work->owner == std::this_thread::get_id();
}
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
template <class Capture>
AvoidanceIntentResult captureWork(const AvoidanceIntentSettings& policy,
                                  BtsPreparedAvoidanceIntents** output,
                                  Capture&& capture) {
    auto captured = capture();
    if (!captured.work)
        return captured.result;
    RetainedMemoryBudget::Reservation lease;
    if (policy.execution.memoryBudget) {
        auto reserved =
            policy.execution.memoryBudget->tryReserve(sizeof(BtsPreparedAvoidanceIntents));
        if (!reserved)
            throw foundation_detail::MemoryBudgetExceeded{};
        lease = std::move(*reserved);
    }
    auto handle = std::make_unique<BtsPreparedAvoidanceIntents>();
    handle->bookkeeping = std::move(lease);
    handle->value = std::move(captured.work);
    *output = handle.release();
    return captured.result;
}
class ExecutionBorrow {
    BtsPreparedAvoidanceIntents& work_;

public:
    explicit ExecutionBorrow(BtsPreparedAvoidanceIntents& work) : work_(work) {}
    ~ExecutionBorrow() {
        std::lock_guard lock(work_.mutex);
        work_.executing = false;
    }
    ExecutionBorrow(ExecutionBorrow&&) = delete;
    ExecutionBorrow& operator=(ExecutionBorrow&&) = delete;
    ExecutionBorrow(const ExecutionBorrow&) = delete;
    ExecutionBorrow& operator=(const ExecutionBorrow&) = delete;
};
#endif
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_capture_intents(BtsAvoidanceSystem* system,
                              const BtsAvoidanceMotionIntent* sources,
                              uint64_t count,
                              const BtsAvoidanceIntentSettings* settings,
                              uint32_t captureStart,
                              uint32_t executionThread,
                              BtsPreparedAvoidanceIntents** output,
                              BtsAvoidanceIntentInfo* info) {
    if (!output || !validStructure(info, sizeof(*info)) || captureStart > 1 || executionThread > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                    "invalid prepared intent capture output or mode");
    *output = nullptr;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) {
        auto* capability = queryPhysicalAvoidancePreparation(solver);
        return withAvoidanceIntentInput(
            sources,
            count,
            settings,
            info,
            capability != nullptr,
            [&](auto input, const auto& policy) {
                return captureWork(policy, output, [&] {
                    return capability->captureIntents(
                        input,
                        policy,
                        static_cast<AvoidanceIntentCaptureStart>(captureStart),
                        static_cast<AvoidanceIntentExecutionThread>(executionThread));
                });
            });
    });
#else
    (void)sources;
    (void)count;
    (void)settings;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_prepared_avoidance_intents_execute(BtsPreparedAvoidanceIntents* work) {
    if (!work || !work->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing prepared intents");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return protect([&]() -> BtsNavigationStatus {
        {
            std::lock_guard lock(work->mutex);
            if (work->executing)
                return fail(BTS_NAVIGATION_NOT_READY, "prepared intents already executing");
            work->executing = true;
        }
        ExecutionBorrow borrow(*work);
        work->value->execute();
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_prepared_avoidance_intents_info(
    const BtsPreparedAvoidanceIntents* work, uint32_t* ready, BtsAvoidanceIntentInfo* info) {
    if (!work || !work->value || !ready || !validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid prepared intent diagnostic output");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    const auto diagnostic = work->value->diagnostic();
    *ready = diagnostic ? 1U : 0U;
    if (diagnostic)
        copyAvoidanceIntentInfo(*diagnostic, *info);
    return BTS_NAVIGATION_SUCCESS;
#else
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_prepared_avoidance_intents_destroy(BtsPreparedAvoidanceIntents* work) {
    if (!work)
        return BTS_NAVIGATION_SUCCESS;
    if (!owns(work))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                    "prepared intents require owner-thread destruction");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return protect([&]() -> BtsNavigationStatus {
        {
            std::lock_guard lock(work->mutex);
            if (work->executing || !work->value->canRelease())
                return fail(BTS_NAVIGATION_NOT_READY, "prepared intents still executing");
        }
        // The host excludes a new/queued borrow during destruction. Host cleanup
        // happens after releasing our mutex, and rejection never consumes the handle.
        delete work;
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL bts_avoidance_retain_prepared_intents(
    BtsAvoidanceSystem* system, BtsPreparedAvoidanceIntents* work, uint32_t* retained) {
    if (!owns(work) || !work->value || !retained)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                    "invalid prepared intent retain owner or output");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) -> BtsNavigationStatus {
        auto* capability = queryPhysicalAvoidancePreparation(solver);
        if (!capability)
            return fail(BTS_NAVIGATION_NOT_SUPPORTED,
                        "solver has no intent preparation capability");
        *retained = capability->retainPreparedIntents(*work->value) ? 1U : 0U;
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_admit_prepared_intents(BtsAvoidanceSystem* system,
                                     BtsPreparedAvoidanceIntents* work,
                                     const BtsAvoidanceMotionIntent* sources,
                                     uint64_t count,
                                     const BtsAvoidanceIntentSettings* settings,
                                     uint64_t elapsed,
                                     BtsAvoidanceIntentInfo* info) {
    if (!owns(work) || !work->value || elapsed > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                    "invalid prepared intent admission owner or index");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) {
        auto* capability = queryPhysicalAvoidancePreparation(solver);
        return withAvoidanceIntentInput(
            sources,
            count,
            settings,
            info,
            capability != nullptr,
            [&](auto input, const auto& policy) {
                return capability->admitPreparedIntents(
                    *work->value, input, policy, static_cast<std::size_t>(elapsed));
            });
    });
#else
    (void)sources;
    (void)count;
    (void)settings;
    (void)info;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_begin_intent_step(BtsAvoidanceSystem* system,
                                const BtsAvoidanceMotionIntent* sources,
                                uint64_t count,
                                const BtsAvoidanceIntentSettings* settings,
                                uint32_t executionThread,
                                BtsPreparedAvoidanceIntents** output,
                                BtsAvoidanceIntentInfo* info) {
    if (!output || !validStructure(info, sizeof(*info)) || executionThread > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid deferred intent output or mode");
    *output = nullptr;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) {
        auto* capability = queryPhysicalAvoidanceStep(solver);
        return withAvoidanceIntentInput(
            sources,
            count,
            settings,
            info,
            capability != nullptr,
            [&](auto input, const auto& policy) {
                return captureWork(policy, output, [&] {
                    return capability->beginIntentStep(
                        input,
                        policy,
                        static_cast<AvoidanceIntentExecutionThread>(executionThread));
                });
            });
    });
#else
    (void)sources;
    (void)count;
    (void)settings;
    return avoidanceAccess(system, [] {});
#endif
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_finish_intent_step(BtsAvoidanceSystem* system,
                                 BtsPreparedAvoidanceIntents* work,
                                 const BtsAvoidanceMotionIntent* sources,
                                 uint64_t count,
                                 const BtsAvoidanceIntentSettings* settings,
                                 BtsAvoidanceIntentInfo* info) {
    if (!owns(work) || !work->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid deferred intent owner");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) {
        auto* capability = queryPhysicalAvoidanceStep(solver);
        return withAvoidanceIntentInput(sources,
                                        count,
                                        settings,
                                        info,
                                        capability != nullptr,
                                        [&](auto input, const auto& policy) {
                                            return capability->finishIntentStep(
                                                *work->value, input, policy);
                                        });
    });
#else
    (void)sources;
    (void)count;
    (void)settings;
    (void)info;
    return avoidanceAccess(system, [] {});
#endif
}
}
