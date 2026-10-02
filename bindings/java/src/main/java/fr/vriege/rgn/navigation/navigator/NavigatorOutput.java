package fr.vriege.rgn.navigation.navigator;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.movement.MovementCommand;

/** Native navigation and motion recommendation, without physics integration.
 * @param state lifecycle state
 * @param request move identity
 * @param movement shared desired command
 * @param destination active waypoint
 * @param destinationsRemaining queue depth
 * @param replanCount searches triggered by maintenance */
public record NavigatorOutput(
        NavigationMoveState state,
        long request,
        MovementCommand movement,
        Vec3 destination,
        long destinationsRemaining,
        long replanCount) {}
