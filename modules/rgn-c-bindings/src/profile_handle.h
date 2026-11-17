// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/profile.h>
#include <thread>

struct RgnSessionCatalogueHandle {
    rgn::MovementCatalogue value;
    const std::thread::id owner{std::this_thread::get_id()};
};

struct RgnSessionProfileHandle {
    rgn::NavigationProfile value;
    const std::thread::id owner{std::this_thread::get_id()};
};
