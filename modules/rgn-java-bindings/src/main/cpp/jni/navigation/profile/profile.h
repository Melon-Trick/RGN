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
struct ProfilePeer {
    rgn::NavigationProfile value;
    Facts facts;
};
}
