package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.navigation.movement.MovementState;

/** Pure playback proposal; applying it does not acknowledge an action or certify contact.
 * @param state analytic sample including pre-contact velocity
 * @param elapsedSeconds next local playback clock
 * @param completed true when the curve endpoint has been sampled */
public record ActionStep(MovementState state, float elapsedSeconds, boolean completed) {}
