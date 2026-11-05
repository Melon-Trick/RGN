// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../builtins.h"

namespace rgn::smoothing_detail {
MovementStatus greedyShortcut(SmoothingPass& pass, WorkContext&) {
    // N phases, at most S endpoints in each window and A permitted attempts:
    // O(N + min(A, N*S)) strategy operations, O(1) local/retained storage.
    // Callback validation, physical preparation, exact costs, allocations and
    // output storage belong to the shared pass and are additional. This only
    // selects farthest-first trials; no independent physics or hidden retries.
    while (pass.position() < pass.phases().size()) {
        const auto first = pass.position();
        for (auto end = pass.windowEnd(); end > first + 1 && pass.attemptsRemaining(); --end) {
            const auto trial = pass.shortcut(end);
            if (trial.status != MovementStatus::ready)
                return trial.status;
            if (trial.accepted)
                break;
        }
        if (pass.position() == first) {
            const auto status = pass.keep();
            if (status != MovementStatus::ready)
                return status;
        }
    }
    return MovementStatus::ready;
}
} // namespace rgn::smoothing_detail
