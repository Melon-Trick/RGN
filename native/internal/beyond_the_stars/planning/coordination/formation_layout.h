#pragma once
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cstddef>
#include <utility>
#include <vector>

namespace beyond_the_stars::formation_detail {
struct LayoutDimensions {
    std::size_t count{}, columns{};
    double spacing{}, circleRadius{};
};
using LayoutAlgorithm = std::pair<double, double> (*)(std::size_t,
                                                      const LayoutDimensions&) noexcept;
[[nodiscard]] LayoutAlgorithm layoutAlgorithm(NavigationFormationShape shape) noexcept;
[[nodiscard]] std::pair<double, double> column(std::size_t index, const LayoutDimensions&) noexcept;
[[nodiscard]] std::pair<double, double> line(std::size_t index, const LayoutDimensions&) noexcept;
[[nodiscard]] std::pair<double, double> grid(std::size_t index, const LayoutDimensions&) noexcept;
[[nodiscard]] std::pair<double, double> wedge(std::size_t index, const LayoutDimensions&) noexcept;
[[nodiscard]] std::pair<double, double> circle(std::size_t index, const LayoutDimensions&) noexcept;

inline void check(const NavigationFormationSettings& config,
                  const QueryControl& execution,
                  NavigationFormationResult& output) {
    const auto status = query_detail::interruptionStatus(execution);
    if (status != PathStatus::success)
        throw query_detail::QueryFailure{status};
    if (output.evaluations >= config.maximumEvaluations)
        throw query_detail::QueryFailure{PathStatus::budgetExceeded};
    ++output.evaluations;
}
/// Shared generated-target geometry. Callers validate agents/frame/settings first; admission,
/// widths, transformations and accounting are independent of the selected layout algorithm.
[[nodiscard]] std::vector<NavigationFormationSlot>
generateLayout(std::size_t count,
               float bodyRadius,
               const NavigationTransform& frame,
               const NavigationFormationSettings& config,
               const QueryControl& execution,
               NavigationFormationResult& output);
[[nodiscard]] NavigationFormationResult place(std::span<const NavigationFormationAgent> agents,
                                              const NavigationTransform& frame,
                                              const NavigationFormationSettings& config,
                                              std::span<const NavigationFormationSlot> slots,
                                              std::span<const double> costs,
                                              const QueryControl& control);
} // namespace beyond_the_stars::formation_detail
