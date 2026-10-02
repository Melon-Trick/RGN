#pragma once

#include <rgn/framework/identity/typed_identifier.h>
#include <rgn/navigation/foundation/navigation_identity_values.h>

namespace rgn {

/// Tag separating navigation-domain identifiers from every other identifier family.
struct NavDomainTag;
/// Application-extensible locomotion/navigation data domain identifier.
using NavDomain = NavigationIdentifier<NavDomainTag>;
/// Allow-list of domains accepted by an agent, query, provider or transition.
using NavigationDomainSet = NavigationIdentifierSet<NavDomain>;

namespace navigation_domains {

/// Built-in ground/navmesh domain.
inline constexpr NavDomain ground = NavDomain::fromValue(RGN_NAVIGATION_DOMAIN_GROUND);
/// Built-in volumetric 3D navigation domain.
inline constexpr NavDomain volume = NavDomain::fromValue(RGN_NAVIGATION_DOMAIN_VOLUME);
/// Built-in arbitrary-surface domain, including walls and ceilings.
inline constexpr NavDomain surface = NavDomain::fromValue(RGN_NAVIGATION_DOMAIN_SURFACE);

} // namespace navigation_domains

} // namespace rgn
