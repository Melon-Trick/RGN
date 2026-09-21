package fr.vriege.beyondthestar.navigation.world;
/** Native geometric segment assessment; no action, generation or physics certificate.
 * @param valid whether the segment passed native collision/cost checks
 * @param cost measured traversal cost
 * @param minimumClearance conservative measured clearance
 * @param validationSamples native sample count */
public record SegmentEvaluation(boolean valid, float cost, float minimumClearance, long validationSamples) {}
