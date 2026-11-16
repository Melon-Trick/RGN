// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "../motion/smoothing/keys.h"

namespace {
using namespace rgn;
using namespace rgn_java;

std::string_view smoothingKey(uint32_t id) noexcept {
    if (id >= builtinSmoothingKeys.size() || builtinSmoothingKeys[id] == hostSmoothingKey)
        return {};
    return builtinSmoothingKeys[id];
}

} // namespace

extern "C" RgnStatus rgnNavigationBuiltinKey(uint32_t family, uint32_t id, RgnSteeringKey* output) {
    using namespace rgn_java;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    std::string_view key;
    if (family == rgnAlgorithmSearch)
        key = strategyKey(id);
    else if (family == rgnAlgorithmIncremental)
        key = incrementalStrategyKey(id);
    else if (family == rgnAlgorithmSmoothing)
        key = smoothingKey(id);
    if (key.empty())
        return rgnUnsupported;
    *output = {key.data(), key.size()};
    return rgnReady;
}

RgnStatus rgn_java::configureSmoothingParameters(std::optional<SmoothingSettings>& settings,
                                                 const RgnSmoothingSettings& input) {
    if (input.reserved || input.naturalReserved || input.hasGradient > 1 || input.hasNatural > 1)
        return rgnInvalid;
    SmoothingSettings values{{},
                             input.maximumAttempts,
                             input.maximumSpan,
                             input.maximumModels,
                             input.maximumFixedJunctions,
                             input.maximumScratchBytes,
                             input.maximumOutputBytes};
    values.maximumPasses = input.maximumPasses;
    if (input.hasGradient)
        values.gradient = SmoothingGradientSettings{input.gradientFidelity,
                                                    input.gradientStep,
                                                    input.maximumDisplacement,
                                                    input.convergenceDistance,
                                                    input.maximumGradientIterations};
    if (input.hasNatural)
        values.natural = SmoothingNaturalSettings{input.naturalMaximumDisplacement,
                                                  input.maximumAccelerationError};
    settings = std::move(values);
    return rgnReady;
}

RgnStatus rgn_java::configureSmoothing(std::optional<SmoothingSettings>& settings,
                                       const RgnSmoothingSettings& input,
                                       WorkBudget& work) {
    if (input.reserved || input.naturalReserved || input.hasGradient > 1 || input.hasNatural > 1
        || !input.strategies || !input.strategyCount)
        return rgnInvalid;
    // For K selected passes, O(K) conversion work and payload. Charge the
    // wire ID, string record and a worst-case fixed key per entry before
    // allocating. Configuration ownership and native solver memory are separate.
    constexpr auto bytesPerStrategy = standaloneSmoothingSelectionBytes;
    if (input.strategyCount > input.maximumPasses
        || input.strategyCount > input.maximumConfigurationBytes / bytesPerStrategy)
        return rgnMemoryLimit;
    if (!work.consume(input.strategyCount))
        return rgnWorkLimit;
    std::optional<SmoothingSettings> decoded;
    if (const auto status = configureSmoothingParameters(decoded, input); status != rgnReady)
        return status;
    auto& values = *decoded;
    values.chain.reserve(input.strategyCount);
    for (const auto id : std::span(input.strategies, input.strategyCount)) {
        const auto key = smoothingKey(id);
        if (key.empty())
            return rgnUnsupported;
        values.chain.emplace_back(key);
    }
    if (!validSmoothingSettings(values))
        return rgnInvalid;
    settings = std::move(values);
    return rgnReady;
}

RgnStatus rgn_java::configureSmoothing(NavigationSettings& settings,
                                       const RgnSmoothingSettings& input,
                                       WorkBudget& work) {
    return configureSmoothing(settings.smoothing, input, work);
}
