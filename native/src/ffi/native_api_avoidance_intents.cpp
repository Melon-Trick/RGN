
#include <beyond_the_stars/ffi/copy_range.h>
#include <beyond_the_stars/ffi/native_api_avoidance_access.h>
#include <beyond_the_stars/ffi/native_api_execution_control.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/owned_budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cstddef>
#include <limits>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <stdint.h>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
namespace {
void copyInfo(const AvoidanceIntentResult& value, BtsAvoidanceIntentInfo& out) {
    out = {sizeof(out),
           BTS_NATIVE_STRUCT_VERSION_1,
           static_cast<uint32_t>(value.admission),
           static_cast<uint32_t>(value.status),
           static_cast<uint32_t>(value.forecastStatus),
           static_cast<uint32_t>(value.reactive.status),
           value.agent,
           value.otherAgent,
           value.reactive.agent,
           value.forecastSteps,
           value.pairChecks,
           value.retainedBytes,
           value.conflictSeconds,
           value.reactive.iterations,
           value.reusedRefusal ? 1U : 0U,
           0};
}
std::optional<AvoidanceIntentSettings> settingsOf(const BtsAvoidanceIntentSettings* source) {
    AvoidanceIntentSettings result;
    if (!source)
        return result;
    if (!validStructure(source, sizeof(*source)) || !source->maximum_agents
        || !source->maximum_forecast_steps || !source->maximum_pair_checks || !source->maximum_bytes
        || source->maximum_agents > std::numeric_limits<std::size_t>::max()
        || source->maximum_forecast_steps > std::numeric_limits<std::size_t>::max()
        || source->maximum_pair_checks > std::numeric_limits<std::size_t>::max()
        || source->maximum_bytes > std::numeric_limits<std::size_t>::max()
        || source->retry_steps > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    const auto execution = executionControl(source->execution);
    if (!execution)
        return std::nullopt;
    result.agents(static_cast<std::size_t>(source->maximum_agents))
        .steps(static_cast<std::size_t>(source->maximum_forecast_steps))
        .checks(static_cast<std::size_t>(source->maximum_pair_checks))
        .memory(static_cast<std::size_t>(source->maximum_bytes))
        .retry(static_cast<std::size_t>(source->retry_steps))
        .control(*execution);
    return result;
}
} // namespace
#endif
extern "C" BtsNavigationStatus
    BTS_NATIVE_CALL bts_avoidance_step_intents(BtsAvoidanceSystem* system,
                                               const BtsAvoidanceMotionIntent* sources,
                                               uint64_t count,
                                               const BtsAvoidanceIntentSettings* settings,
                                               BtsAvoidanceIntentInfo* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid intent diagnostic output");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) -> BtsNavigationStatus {
        const auto* sourcePolicy = settings;
        auto policy = settingsOf(sourcePolicy);
        if (!policy || !count)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid intent settings or count");
        AvoidanceIntentResult result;
        auto* capability = queryPhysicalAvoidanceIntents(solver);
        if (!capability) {
            result.status = AvoidanceIntentStatus::unsupportedCapability;
            copyInfo(result, *output);
            return BTS_NAVIGATION_SUCCESS;
        }
        const auto interrupted = [&] {
            result.forecastStatus = query_detail::interruptionStatus(policy->execution);
            if (result.forecastStatus == PathStatus::success)
                return false;
            result.status = AvoidanceIntentStatus::interrupted;
            copyInfo(result, *output);
            return true;
        };
        if (interrupted())
            return BTS_NAVIGATION_SUCCESS;
        // Admission precedes every member-array read and every transport allocation.
        if (count > policy->maximumAgents
            || count > policy->maximumBytes / sizeof(AvoidanceMotionIntent)) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            copyInfo(result, *output);
            return BTS_NAVIGATION_SUCCESS;
        }
        if (!validBuffer(sources, count))
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid intent member array");
        try {
            foundation_detail::OwnedBudgetMemoryResource outer(policy->execution.memoryBudget);
            RetainedMemoryBudget local(policy->maximumBytes);
            foundation_detail::BudgetMemoryResource resource(
                local,
                foundation_detail::BudgetMemoryResource::Reclamation::forbidden,
                outer.get() ? static_cast<std::pmr::memory_resource*>(outer.get())
                            : std::pmr::get_default_resource());
            std::pmr::vector<AvoidanceMotionIntent> input(&resource);
            input.reserve(static_cast<std::size_t>(count));
            for (std::size_t i = 0; i < count; ++i) {
                if (interrupted())
                    return BTS_NAVIGATION_SUCCESS;
                if (!validStructure(&sources[i], sizeof(sources[i]))
                    || (sources[i].controller && !sources[i].controller->value))
                    return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                                "invalid intent member or controller");
                input.push_back(
                    {sources[i].agent,
                     sources[i].controller ? sources[i].controller->value.get() : nullptr,
                     sources[i].revision});
            }
            policy->maximumBytes -= local.used();
            if (!policy->maximumBytes)
                throw foundation_detail::MemoryBudgetExceeded{};
            result = capability->stepWithIntents(input, *policy);
        } catch (const std::bad_alloc&) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
        } catch (const std::length_error&) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
        }
        copyInfo(result, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)sources;
    (void)count;
    (void)settings;
    return avoidanceAccess(system, [] {});
#endif
}
