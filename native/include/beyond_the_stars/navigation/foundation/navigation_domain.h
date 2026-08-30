#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>

namespace beyond_the_stars {

/// Tag separating navigation-domain identifiers from every other identifier family.
struct NavDomainTag;
/// Application-extensible locomotion/navigation data domain identifier.
using NavDomain = NavigationIdentifier<NavDomainTag>;
/// Allow-list of domains accepted by an agent, query, provider or transition.
using NavigationDomainSet = NavigationIdentifierSet<NavDomain>;

namespace navigation_domains {

/// Built-in ground/navmesh domain.
inline constexpr NavDomain ground = NavDomain::fromName("beyond-the-stars.ground");
/// Built-in volumetric 3D navigation domain.
inline constexpr NavDomain volume = NavDomain::fromName("beyond-the-stars.volume");
/// Built-in arbitrary-surface domain, including walls and ceilings.
inline constexpr NavDomain surface = NavDomain::fromName("beyond-the-stars.surface");

} // namespace navigation_domains

} // namespace beyond_the_stars
