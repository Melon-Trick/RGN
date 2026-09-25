package fr.vriege.beyondthestar.navigation.engine.actions;

import fr.vriege.beyondthestar.navigation.movement.MovementState;

/** Pure synchronous action physics. Never change a live body or acknowledge a real action.
 * Formation evaluation may call the same predictor concurrently; implementations must be thread-safe. */
@FunctionalInterface
public interface ActionPredictor {
    /** Predicts and collision-checks one action tick; no implicit native landing impulse.
     * @param action isolated request and clock
     * @param observed previous predicted physical state
     * @param deltaTime positive step duration
     * @return proposal, or null to refuse prediction
     */
    ActionPrediction predict(ActionPredictionContext action, MovementState observed, float deltaTime);
}
