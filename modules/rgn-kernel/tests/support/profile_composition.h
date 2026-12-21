// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/profile.h>
#include <rgn/planning/search_registry.h>
#include <array>
#include <stdexcept>

namespace rgn_tests::profiles {
using namespace rgn;
inline constexpr std::uint64_t credits = 100000000;
inline constexpr NavigationCaptureLimits captureLimits{8192, 16, 32, 32, 64, 1 << 20};
inline constexpr NavigationCompositionLimits composeLimits{4096, 8, 65536};
inline constexpr NavigationResolutionLimits limits{512, {16, 8192, 64, 1 << 20}, 32, 1 << 20};
inline constexpr NavigationOverridePolicy allowed{
    true, true, true, true, true, true, true, true, true, true};
inline constexpr SearchLimits searchLimits{10000, 20000, 4 << 20};
inline void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
inline NavigationSettings settings() {
    return {std::string(searchAlgorithms::aStar),
            searchLimits,
            {1 << 20, 1e-7, 1e-7},
            {256, 4 << 20, 1 << 20},
            {1e-6, 1e-6, 1e-6, .125, 1 << 16},
            1 << 20};
}
inline SmoothingSettings smoothingSettings(std::size_t passes = 8) {
    SmoothingSettings value{"", 128, 32, 8, 32, 1 << 20, 1 << 20};
    value.maximumPasses = passes;
    value.gradient = SmoothingGradientSettings{1, .1, 1, .001, 4};
    value.natural = SmoothingNaturalSettings{1, .01};
    return value;
}
inline SteeringSettings localSettings() {
    return {10, 100, 0, 1, 4, 65536};
}
inline const std::array<double, 3> followingWeights{1, .5, 0};
inline PathFollowingSettings followingParameters() {
    return {"", 1, 1000, 8, 8, 32, 8, 512, 65536};
}
}
