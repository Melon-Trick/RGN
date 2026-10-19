#pragma once
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <optional>
namespace rgn::avoidance_detail {
using IntentForecastFunction = AvoidanceIntentResult (*)(MotionIntentCache&,
                                                         std::span<const AvoidanceMotionIntent>,
                                                         const AvoidanceIntentSettings&);
struct IntentForecastStrategy {
    IntentForecastFunction forecast{};
    bool (*requiresCollectivePreparation)(std::span<const AvoidanceMotionIntent>){};
};
[[nodiscard]] bool intentForecastRequired(AvoidanceForecastAlgorithm,
                                          std::span<const AvoidanceMotionIntent>);
[[nodiscard]] IntentForecastFunction intentForecastFunction(AvoidanceForecastAlgorithm) noexcept;
[[nodiscard]] AvoidanceIntentResult forecastDestinationIntents(
    MotionIntentCache&, std::span<const AvoidanceMotionIntent>, const AvoidanceIntentSettings&);
[[nodiscard]] AvoidanceIntentResult forecastStoppingIntents(MotionIntentCache&,
                                                            std::span<const AvoidanceMotionIntent>,
                                                            const AvoidanceIntentSettings&);
[[nodiscard]] bool forecastIntentActor(IntentForecast&,
                                       const MovementController*,
                                       MotionIntentCache&,
                                       const AvoidanceIntentSettings&,
                                       AvoidanceIntentResult&,
                                       bool stopping = false,
                                       std::optional<Vec3> firstCommand = std::nullopt);
[[nodiscard]] AvoidanceIntentResult
completeIntentForecast(MotionIntentCache&, const AvoidanceIntentSettings&, AvoidanceIntentResult);
/// Normalize only the completed group's verdict; keep actual work/resource counts.
/// The caller has already admitted/certified its holds and checked interruption.
[[nodiscard]] AvoidanceIntentResult successfulIntentForecast(AvoidanceIntentResult) noexcept;
} // namespace rgn::avoidance_detail
