#pragma once

#include <beyond_the_stars/navigation/foundation/generational_handle.h>

namespace beyond_the_stars {

struct NavigationPlannerRegistryTag;
struct NavigationProviderRegistryTag;
struct NavigationCostRegistryTag;
struct NavigationConstraintRegistryTag;
struct NavigationHeuristicRegistryTag;

using NavigationPlannerHandle =
    GenerationalHandle<NavigationPlannerRegistryTag>;
using NavigationProviderHandle =
    GenerationalHandle<NavigationProviderRegistryTag>;
using NavigationCostHandle = GenerationalHandle<NavigationCostRegistryTag>;
using NavigationConstraintHandle =
    GenerationalHandle<NavigationConstraintRegistryTag>;
using NavigationHeuristicHandle =
    GenerationalHandle<NavigationHeuristicRegistryTag>;

} // namespace beyond_the_stars
