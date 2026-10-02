#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/ffi/motion/avoidance/native_api_avoidance_access.h>
#include <rgn/ffi/motion/avoidance/native_api_avoidance_intent_shared.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/avoidance/prepared_avoidance_intents.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>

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
using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnPreparedAvoidanceIntents {
    // Opaque C bookkeeping is excluded from the per-forecast payload quota, but
    // admitted on the shared ledger. The native work and member scratch remain capped.
    RetainedMemoryBudget::Reservation bookkeeping;
    std::unique_ptr<PreparedAvoidanceIntents> value;
    const std::thread::id owner{std::this_thread::get_id()};
    std::mutex mutex;
    bool executing{};
};
namespace {
bool owns(const RgnPreparedAvoidanceIntents* work) {
    return work && work->owner == std::this_thread::get_id();
}
#if defined(RGN_HAS_AVOIDANCE)
template <class Capture>
AvoidanceIntentResult captureWork(const AvoidanceIntentSettings& policy,
                                  RgnPreparedAvoidanceIntents** output,
                                  Capture&& capture) {
    auto captured = capture();
    if (!captured.work)
        return captured.result;
    RetainedMemoryBudget::Reservation lease;
    if (policy.execution.memoryBudget) {
        auto reserved =
            policy.execution.memoryBudget->tryReserve(sizeof(RgnPreparedAvoidanceIntents));
        if (!reserved)
            throw foundation_detail::MemoryBudgetExceeded{};
        lease = std::move(*reserved);
    }
    auto handle = std::make_unique<RgnPreparedAvoidanceIntents>();
    handle->bookkeeping = std::move(lease);
    handle->value = std::move(captured.work);
    *output = handle.release();
    return captured.result;
}
class ExecutionBorrow {
    RgnPreparedAvoidanceIntents& work_;

public:
    explicit ExecutionBorrow(RgnPreparedAvoidanceIntents& work) : work_(work) {}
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
RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_capture_intents(RgnAvoidanceSystem* system,
                              const RgnAvoidanceMotionIntent* sources,
                              uint64_t count,
                              const RgnAvoidanceIntentSettings* settings,
                              uint32_t captureStart,
                              uint32_t executionThread,
                              RgnPreparedAvoidanceIntents** output,
                              RgnAvoidanceIntentInfo* info) {
    if (!output || !validStructure(info, sizeof(*info)) || captureStart > 1 || executionThread > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                    "invalid prepared intent capture output or mode");
    *output = nullptr;
#if defined(RGN_HAS_AVOIDANCE)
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
RgnNavigationStatus RGN_NATIVE_CALL
rgn_prepared_avoidance_intents_execute(RgnPreparedAvoidanceIntents* work) {
    if (!work || !work->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "missing prepared intents");
#if defined(RGN_HAS_AVOIDANCE)
    return protect([&]() -> RgnNavigationStatus {
        {
            std::lock_guard lock(work->mutex);
            if (work->executing)
                return fail(RGN_NAVIGATION_NOT_READY, "prepared intents already executing");
            work->executing = true;
        }
        ExecutionBorrow borrow(*work);
        work->value->execute();
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_prepared_avoidance_intents_info(
    const RgnPreparedAvoidanceIntents* work, uint32_t* ready, RgnAvoidanceIntentInfo* info) {
    if (!work || !work->value || !ready || !validStructure(info, sizeof(*info)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid prepared intent diagnostic output");
#if defined(RGN_HAS_AVOIDANCE)
    const auto diagnostic = work->value->diagnostic();
    *ready = diagnostic ? 1U : 0U;
    if (diagnostic)
        copyAvoidanceIntentInfo(*diagnostic, *info);
    return RGN_NAVIGATION_SUCCESS;
#else
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_prepared_avoidance_intents_destroy(RgnPreparedAvoidanceIntents* work) {
    if (!work)
        return RGN_NAVIGATION_SUCCESS;
    if (!owns(work))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                    "prepared intents require owner-thread destruction");
#if defined(RGN_HAS_AVOIDANCE)
    return protect([&]() -> RgnNavigationStatus {
        {
            std::lock_guard lock(work->mutex);
            if (work->executing || !work->value->canRelease())
                return fail(RGN_NAVIGATION_NOT_READY, "prepared intents still executing");
        }
        // The host excludes a new/queued borrow during destruction. Host cleanup
        // happens after releasing our mutex, and rejection never consumes the handle.
        delete work;
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "avoidance module disabled");
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_avoidance_retain_prepared_intents(
    RgnAvoidanceSystem* system, RgnPreparedAvoidanceIntents* work, uint32_t* retained) {
    if (!owns(work) || !work->value || !retained)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                    "invalid prepared intent retain owner or output");
#if defined(RGN_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) -> RgnNavigationStatus {
        auto* capability = queryPhysicalAvoidancePreparation(solver);
        if (!capability)
            return fail(RGN_NAVIGATION_NOT_SUPPORTED,
                        "solver has no intent preparation capability");
        *retained = capability->retainPreparedIntents(*work->value) ? 1U : 0U;
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    return avoidanceAccess(system, [] {});
#endif
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_admit_prepared_intents(RgnAvoidanceSystem* system,
                                     RgnPreparedAvoidanceIntents* work,
                                     const RgnAvoidanceMotionIntent* sources,
                                     uint64_t count,
                                     const RgnAvoidanceIntentSettings* settings,
                                     uint64_t elapsed,
                                     RgnAvoidanceIntentInfo* info) {
    if (!owns(work) || !work->value || elapsed > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                    "invalid prepared intent admission owner or index");
#if defined(RGN_HAS_AVOIDANCE)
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
RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_begin_intent_step(RgnAvoidanceSystem* system,
                                const RgnAvoidanceMotionIntent* sources,
                                uint64_t count,
                                const RgnAvoidanceIntentSettings* settings,
                                uint32_t executionThread,
                                RgnPreparedAvoidanceIntents** output,
                                RgnAvoidanceIntentInfo* info) {
    if (!output || !validStructure(info, sizeof(*info)) || executionThread > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid deferred intent output or mode");
    *output = nullptr;
#if defined(RGN_HAS_AVOIDANCE)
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
RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_finish_intent_step(RgnAvoidanceSystem* system,
                                 RgnPreparedAvoidanceIntents* work,
                                 const RgnAvoidanceMotionIntent* sources,
                                 uint64_t count,
                                 const RgnAvoidanceIntentSettings* settings,
                                 RgnAvoidanceIntentInfo* info) {
    if (!owns(work) || !work->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid deferred intent owner");
#if defined(RGN_HAS_AVOIDANCE)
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
