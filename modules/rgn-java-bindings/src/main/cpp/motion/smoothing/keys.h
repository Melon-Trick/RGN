// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/smoothing.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
namespace rgn_java {
// Technical host callback key; selection never manufactures/registers a provider.
inline constexpr std::string_view hostSmoothingKey = "rgn.binding-host";
inline constexpr std::array builtinSmoothingKeys{rgn::smoothingAlgorithms::greedyShortcut,
                                                 rgn::smoothingAlgorithms::catmullRom,
                                                 rgn::smoothingAlgorithms::gradientDescent,
                                                 hostSmoothingKey,
                                                 rgn::smoothingAlgorithms::naturalCubic,
                                                 rgn::smoothingAlgorithms::cubicBSpline,
                                                 rgn::smoothingAlgorithms::adaptiveOptimal,
                                                 rgn::smoothingAlgorithms::adaptiveComfort,
                                                 rgn::smoothingAlgorithms::adaptiveBalanced,
                                                 rgn::smoothingAlgorithms::groundFunnel};
// The standalone opening cap has always admitted one fixed ID, string and
// worst-case key per selection. No traversal or allocation to report it.
inline constexpr auto standaloneSmoothingSelectionBytes =
    sizeof(std::uint32_t) + sizeof(std::string)
    + std::ranges::max(builtinSmoothingKeys, {}, &std::string_view::size).size() + 1;
}
