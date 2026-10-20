package fr.vriege.rgn.navigation.movement;

import fr.vriege.rgn.navigation.coordination.ReservationConflict;

/** Native group state; a ready capture authorizes no movement by itself.
 * @param status last result
 * @param active whether a fresh step remains permitted
 * @param identity refusing owner, or zero
 * @param members captured occupations
 * @param controlled privately captured controllers
 * @param steps successful complete frames
 * @param nextSeconds required absolute table clock for the next step
 * @param reservation native tube refusal */
public record MovementContinuationInfo(
        MovementContinuationStatus status,
        boolean active,
        long identity,
        long members,
        long controlled,
        long steps,
        double nextSeconds,
        ReservationConflict reservation) {}
