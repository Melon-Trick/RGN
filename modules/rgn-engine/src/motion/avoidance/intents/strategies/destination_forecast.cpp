#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>

#include <cstddef>
#include <span>
namespace rgn::avoidance_detail {
AvoidanceIntentResult forecastDestinationIntents(MotionIntentCache& cache,
                                                 std::span<const AvoidanceMotionIntent> sources,
                                                 const AvoidanceIntentSettings& settings) {
    AvoidanceIntentResult result;
    result.status = AvoidanceIntentStatus::forecastRejected;
    for (std::size_t i = 0; i < cache.actors.size(); ++i) {
        if (intent_admission_detail::interruption(settings, result))
            return result;
        auto& actor = cache.actors[i];
        if (!forecastIntentActor(actor, sources[i].controller, cache, settings, result))
            return result;
        for (std::size_t j = 0; j < i; ++j)
            if (!certifyIntentPair(actor, cache.actors[j], cache.timeStep, settings, result))
                return result;
    }
    return completeIntentForecast(cache, settings, result);
}
} // namespace rgn::avoidance_detail
