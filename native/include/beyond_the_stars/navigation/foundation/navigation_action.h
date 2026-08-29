#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>

namespace beyond_the_stars {

struct NavActionTag;
using NavAction = NavigationIdentifier<NavActionTag>;
using NavigationActionSet = NavigationIdentifierSet<NavAction>;

} // namespace beyond_the_stars
