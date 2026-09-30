#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_collision.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_strategy.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <cstddef>
#include <span>
namespace beyond_the_stars::avoidance_detail {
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
} // namespace beyond_the_stars::avoidance_detail
