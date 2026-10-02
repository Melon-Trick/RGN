#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/avoidance/native_api_avoidance_access.h>
#include <rgn/ffi/motion/avoidance/native_api_avoidance_intent_shared.h>
#include <rgn/native_api.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
using namespace rgn;
using namespace rgn::ffi_detail;
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_avoidance_step_intents(RgnAvoidanceSystem* system,
                           const RgnAvoidanceMotionIntent* sources,
                           uint64_t count,
                           const RgnAvoidanceIntentSettings* settings,
                           RgnAvoidanceIntentInfo* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid intent diagnostic output");
#if defined(RGN_HAS_AVOIDANCE)
    return avoidanceAccess(system, [&](auto& solver) {
        auto* capability = queryPhysicalAvoidanceIntents(solver);
        return withAvoidanceIntentInput(sources,
                                        count,
                                        settings,
                                        output,
                                        capability != nullptr,
                                        [&](auto input, const auto& policy) {
                                            return capability->stepWithIntents(input, policy);
                                        });
    });
#else
    (void)sources;
    (void)count;
    (void)settings;
    return avoidanceAccess(system, [] {});
#endif
}
