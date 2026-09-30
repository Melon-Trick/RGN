#include <beyond_the_stars/framework/dispatch/static_algorithm_table.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_strategy.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <array>
#include <span>
#include <utility>
namespace beyond_the_stars::avoidance_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable strategies{
    std::array{std::pair{AvoidanceForecastAlgorithm::destination, &forecastDestinationIntents},
               std::pair{AvoidanceForecastAlgorithm::stopping, &forecastStoppingIntents}}};
}
IntentForecastFunction intentForecastFunction(AvoidanceForecastAlgorithm algorithm) noexcept {
    const auto* found = strategies.find(algorithm);
    return found ? *found : nullptr;
}
AvoidanceIntentResult forecastIntents(MotionIntentCache& cache,
                                      std::span<const AvoidanceMotionIntent> sources,
                                      const AvoidanceIntentSettings& settings) {
    if (const auto selected = intentForecastFunction(settings.forecastAlgorithm))
        return selected(cache, sources, settings);
    AvoidanceIntentResult result;
    result.status = AvoidanceIntentStatus::unsupportedCapability;
    return result;
}
} // namespace beyond_the_stars::avoidance_detail
