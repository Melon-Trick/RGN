package fr.vriege.beyondthestar.navigation.models;

/** Pure action proposal preserving all physical state.
 * @param state proposed full-body state
 * @param complete queue successful acknowledgement for the next observed tick */
public record DrivenActionPrediction(DrivenState state, boolean complete) {}
