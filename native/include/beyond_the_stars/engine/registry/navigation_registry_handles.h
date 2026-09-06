#pragma once

#include <beyond_the_stars/navigation/foundation/generational_handle.h>

namespace beyond_the_stars {

/// Type tags separating otherwise layout-identical registry handle families.
struct NavigationPlannerRegistryTag;
struct NavigationProviderRegistryTag;
struct NavigationCostRegistryTag;
struct NavigationConstraintRegistryTag;
struct NavigationHeuristicRegistryTag;

/// Handle to a planner descriptor.
using NavigationPlannerHandle = GenerationalHandle<NavigationPlannerRegistryTag>;
/// Handle to a navigation provider.
using NavigationProviderHandle = GenerationalHandle<NavigationProviderRegistryTag>;
/// Handle to a traversal-cost policy.
using NavigationCostHandle = GenerationalHandle<NavigationCostRegistryTag>;
/// Handle to a query-filter/constraint policy.
using NavigationConstraintHandle = GenerationalHandle<NavigationConstraintRegistryTag>;
/// Handle to a heuristic policy.
using NavigationHeuristicHandle = GenerationalHandle<NavigationHeuristicRegistryTag>;

} // namespace beyond_the_stars
