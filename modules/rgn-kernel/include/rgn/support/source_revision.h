// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstdint>

namespace rgn {
// Identity/version of a coherent source view. Its owner defines the semantic
// scope and changes it with relevant data/configuration. Equality compares
// provenance only; it does not validate the view or coordinate publication.
struct SourceRevision {
    std::uint64_t identity{}, revision{};
    friend bool operator==(SourceRevision, SourceRevision) = default;
};
} // namespace rgn
