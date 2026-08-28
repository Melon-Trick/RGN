#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationIdentifier.h>

namespace beyond_the_stars {

struct NavActionTag;
using NavAction = NavigationIdentifier<NavActionTag>;
using NavigationActionSet = NavigationIdentifierSet<NavAction>;

} // namespace beyond_the_stars
