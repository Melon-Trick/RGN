#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

namespace beyond_the_stars::post_processing_detail {

// Internal pipeline identities; these do not introduce public query modes.
enum class PathOptimizationAlgorithm {
    shortcut,
    uniformCatmullRom
};

// Stateless, reentrant stage over a single-Volume path without semantic boundaries.
// Mutates only points and postProcess counters, honors its existing QueryOptions
// enablement, and preserves the endpoints. Candidate chords use the shared segment
// evaluator and cost acceptance rule. The caller owns final validation, rollback,
// corridor/trajectory annotations and publication. Exceptions propagate to the caller.
using PathOptimizationStrategy = void (*)(Path&, const Volume&, const QueryOptions&);

void shortcutPath(Path& path, const Volume& volume, const QueryOptions& options);
void smoothUniformCatmullRom(Path& path, const Volume& volume, const QueryOptions& options);

// Immutable allocation-free built-in catalogue. Unknown identities return nullptr.
[[nodiscard]] PathOptimizationStrategy
pathOptimizationStrategy(PathOptimizationAlgorithm algorithm) noexcept;

} // namespace beyond_the_stars::post_processing_detail
