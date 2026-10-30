package fr.vriege.rgn.navigation.navigator;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.query.PathResultStatus;

/** Ordered native lifecycle event.
 * @param type event identity
 * @param request native move identity
 * @param pathStatus exact search outcome
 * @param destination active destination when emitted
 * @param message native diagnostic */
public record NavigationMoveEvent(
        NavigationMoveEventType type, long request, PathResultStatus pathStatus, Vec3 destination, String message) {}
