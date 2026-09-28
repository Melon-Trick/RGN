package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.navigation.engine.actions.ActionPredictionContext;

/** Pure full-body action physics. May run concurrently on native formation workers. */
@FunctionalInterface
public interface DrivenActionPredictor {
    /** Predicts one tick without mutating a live body or acknowledging a live action.
     * @param action isolated request and action clock
     * @param observed complete previous physical observation
     * @param deltaTime positive step duration
     * @return proposal, or null to refuse without advancing the clock */
    DrivenActionPrediction predict(ActionPredictionContext action, DrivenState observed, float deltaTime);
}
