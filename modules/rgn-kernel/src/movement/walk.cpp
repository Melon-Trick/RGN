// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "cubic_motion.h"
namespace rgn {
MovementCreation createWalkModel(TranslationSettings settings,SourceRevision revision) noexcept{
    return movement_detail::translation(settings,revision,MovementContact::continuousSupport);
}
}
