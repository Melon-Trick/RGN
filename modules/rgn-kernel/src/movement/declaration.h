// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_builder.h>
#include <rgn/support/quota_resource.h>

namespace rgn::movement_detail {
// The caller validates the description with MovementBuilder::description().
// Model AND shared control use this owned quota. The borrowed upstream must
// still outlive all strong/weak model references. Throws on allocation failure.
std::shared_ptr<const MovementModel> allocateDeclaration(const MovementDescription&,
                                                         SourceRevision,
                                                         const std::shared_ptr<QuotaResource>&);
}
