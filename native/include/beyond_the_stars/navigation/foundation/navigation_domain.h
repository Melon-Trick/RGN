#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>

namespace beyond_the_stars {

struct NavDomainTag;
using NavDomain = NavigationIdentifier<NavDomainTag>;
using NavigationDomainSet = NavigationIdentifierSet<NavDomain>;

namespace navigation_domains {

inline constexpr NavDomain ground =
    NavDomain::fromName("beyond-the-stars.ground");
inline constexpr NavDomain volume =
    NavDomain::fromName("beyond-the-stars.volume");
inline constexpr NavDomain surface =
    NavDomain::fromName("beyond-the-stars.surface");

} // namespace navigation_domains

} // namespace beyond_the_stars
