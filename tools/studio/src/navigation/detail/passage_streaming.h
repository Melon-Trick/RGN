// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../journey.h"
#include "scene/box_index.h"
#include "scene/regional_passage.h"
#include <rgn/planning/regional_geometry_cache.h>

namespace rgn::studio::navigation_detail {
class PassageStreaming final {
public:
    PassageStreaming(const PreviewScene&,
                     const RegionalPassageSettings&,
                     std::size_t tile,
                     SourceRevision physicalRevision,
                     std::pmr::memory_resource&);
    ~PassageStreaming();
    [[nodiscard]] bool matches(SourceRevision) const noexcept;
    void attachIndex(const BoxIndex&) noexcept;
    [[nodiscard]] bool request() noexcept;
    void cancel() noexcept;
    [[nodiscard]] std::optional<SearchSourceStatus> advance() noexcept;
    [[nodiscard]] RegionalGeometryAcquisition lookup(WorkBudget&);
    [[nodiscard]] PassageStreamingReport report() const noexcept;

private:
    struct Run;
    std::unique_ptr<Run> run_;
};
}
