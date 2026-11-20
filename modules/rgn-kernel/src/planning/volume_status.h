// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <rgn/world/volume.h>

namespace rgn::planning_detail {
using Status = SearchSourceStatus;
inline SearchSourceStatus volumeSourceStatus(VolumeStatus status) {
    switch (status) {
        case VolumeStatus::ready:
            return Status::ready;
        case VolumeStatus::workLimit:
            return Status::workLimit;
        case VolumeStatus::cellLimit:
            return Status::stateLimit;
        case VolumeStatus::temporaryMemoryLimit:
        case VolumeStatus::retainedMemoryLimit:
            return Status::memoryLimit;
        case VolumeStatus::allocationFailure:
            return Status::allocationFailure;
        case VolumeStatus::numericRange:
            return Status::numericRange;
        case VolumeStatus::stale:
            return Status::stale;
        case VolumeStatus::missingData:
            return Status::missingData;
        case VolumeStatus::unsupported:
            return Status::unsupported;
        case VolumeStatus::resourceFailure:
        case VolumeStatus::callbackFailure:
            return Status::callbackFailure;
        default:
            return Status::invalid;
    }
}
}
