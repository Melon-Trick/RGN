// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_catalogue.h>
#include <rgn/support/quota_resource.h>

namespace rgn::movement_detail {
// Normalize the reach against the final declaration before storing a choice.
MovementCatalogueStatus resolveReach(MovementGeneration&,
                                     const std::optional<MovementDescription>&) noexcept;
// Allocation only, after the caller used the common declaration validator.
// Reusing a configured model preserves its description for later typed overrides.
struct CatalogueAccess {
    static std::shared_ptr<const CatalogueMovement> create(std::string_view,
                                                           std::optional<MovementDescription>,
                                                           std::shared_ptr<const MovementModel>,
                                                           SourceRevision,
                                                           MovementGeneration,
                                                           const std::shared_ptr<QuotaResource>&);
};
}
