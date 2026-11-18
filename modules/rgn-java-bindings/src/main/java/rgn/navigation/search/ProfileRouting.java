// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import rgn.navigation.configuration.PartialRoutePolicy;

import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.support.Revision;

/** Profile subchain borrowed from its parent; keys/limits are captured at each call. */
public interface ProfileRouting {
    /** Restrict the route to the selected providers. The common policy is an upper bound. */
    ProfileRouting domains(Domain... domains);
    ProfileRouting preference(CorridorSelection preference);
    ProfileRouting partialRoute(PartialRoutePolicy policy);
    ProfileRouting search(String key, Search limits);
    ProfileRouting search(SearchStrategy strategy, Search limits);
    /** Common repair declaration inherited when the profile does not select its own. */
    ProfileRouting commonRepair(String key, long scratchBytes, long changedStates,
                                Revision revision);
    ProfileRouting commonRepair(RepairSettings settings);
    ProfileRouting repair(String key, long scratchBytes, long changedStates, Revision revision);
    ProfileRouting repair(RepairSettings settings);
    NavigationProfile.Builder end();
}
