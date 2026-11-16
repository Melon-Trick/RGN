// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once

#include <rgn/navigation/execution.h>

namespace rgn {
// Owners check this at the destruction boundary. A pending or uncertain
// effect can survive the caller and must be settled before releasing it.
[[nodiscard]] constexpr bool executionReleased(ExecutionAuthority authority,
                                               bool commandPending) noexcept {
    return !commandPending && authority == ExecutionAuthority::notOwned;
}
}
