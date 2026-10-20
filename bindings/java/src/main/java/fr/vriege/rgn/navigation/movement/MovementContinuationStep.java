package fr.vriege.rgn.navigation.movement;

/** One part of an atomic group proposal. Apply controlled outputs together.
 * @param identity published owner
 * @param controlled false for stationary occupation without a controller
 * @param waiting native scheduled wait
 * @param movement command, invalid for uncontrolled members
 * @param next exact native kinematic next state */
public record MovementContinuationStep(
        long identity, boolean controlled, boolean waiting, MovementCommand movement, MovementState next) {}
