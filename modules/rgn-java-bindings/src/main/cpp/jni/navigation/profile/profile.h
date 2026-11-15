// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/profile.h>
namespace rgn_java::jni::profile {
struct Facts {
    std::uint64_t work{};
    std::size_t conversionPeak{};
    std::optional<rgn::NavigationCaptureStatistics> capture;
    std::optional<rgn::NavigationCompositionStatistics> staging;
    std::optional<rgn::NavigationProfileMemory> tables;
};
// Copied diagnostic projection, not retained state or a new owner. The fixed
// peer size is computed at publication; optional phase measurements stay absent
// when that phase did not run. All counts exclude VM/allocator/RSS overhead.
struct Statistics {
    std::uint64_t work;
    std::size_t conversionPeakBytes, handleBytes;
    std::optional<rgn::NavigationCaptureStatistics> capture;
    std::optional<rgn::NavigationCompositionStatistics> staging;
    std::optional<rgn::NavigationProfileMemory> tables;
};
struct ProfilePeer {
    rgn::NavigationProfile value;
    Facts facts;
};
rgn::MovementCreation
findModel(const rgn::NavigationConfiguration&, std::string_view, rgn::WorkBudget&);
}
