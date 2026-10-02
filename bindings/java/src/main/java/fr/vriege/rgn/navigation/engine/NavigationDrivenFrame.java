package fr.vriege.rgn.navigation.engine;

import fr.vriege.rgn.navigation.models.DrivenMovement;

/** Engine lifecycle and actual physical proposal. Pending/failed navigation can have no valid step.
 * @param navigation request lifecycle and route progress
 * @param movement integrated state; apply only advanced or parked proposals */
public record NavigationDrivenFrame(NavigationEngineFrame navigation, DrivenMovement movement) {}
