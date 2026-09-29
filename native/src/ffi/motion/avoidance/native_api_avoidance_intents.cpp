#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/avoidance/native_api_avoidance_access.h>
#include <beyond_the_stars/ffi/motion/avoidance/native_api_avoidance_intent_shared.h>
#include <beyond_the_stars/native_api.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
extern "C" BtsNavigationStatus BTS_NATIVE_CALL
bts_avoidance_step_intents(BtsAvoidanceSystem* system,
                           const BtsAvoidanceMotionIntent* sources,
                           uint64_t count,
                           const BtsAvoidanceIntentSettings* settings,
                           BtsAvoidanceIntentInfo* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid intent diagnostic output");
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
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
