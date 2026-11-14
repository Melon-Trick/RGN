// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_catalogue.h>

namespace rgn_java::jni::movement::catalogue {
struct Facts {
    rgn::MovementCatalogueStatistics statistics;
    std::uint64_t work{};
    std::size_t conversionPeak{};
    std::size_t projectionBytes{};
};
struct Peer {
    rgn::MovementCatalogue value;
    Facts facts;
};
}
