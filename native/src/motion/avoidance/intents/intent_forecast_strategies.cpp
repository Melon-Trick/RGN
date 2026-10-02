#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_arrival.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>

#include <array>
#include <span>
#include <utility>
namespace rgn::avoidance_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable strategies{std::array{
    std::pair{AvoidanceForecastAlgorithm::destination,
              IntentForecastStrategy{&forecastDestinationIntents, nullptr}},
    std::pair{AvoidanceForecastAlgorithm::stopping,
              IntentForecastStrategy{&forecastStoppingIntents, &requiresStoppingArrival}}}};
}
IntentForecastFunction intentForecastFunction(AvoidanceForecastAlgorithm algorithm) noexcept {
    const auto* found = strategies.find(algorithm);
    return found ? found->forecast : nullptr;
}
bool intentForecastRequired(AvoidanceForecastAlgorithm algorithm,
                            std::span<const AvoidanceMotionIntent> sources) {
    const auto* selected = strategies.find(algorithm);
    return selected && selected->requiresCollectivePreparation
           && selected->requiresCollectivePreparation(sources);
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
} // namespace rgn::avoidance_detail
