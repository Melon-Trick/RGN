package fr.vriege.beyondthestar.navigation.avoidance;

/** Native tick diagnostics; a refusal leaves all positions unchanged.
 * @param status admission outcome
 * @param agent first refused member, or zero
 * @param iterations total projection sweeps in the attempted group tick */
public record AvoidanceStepResult(AvoidanceStepStatus status, long agent, long iterations) {}
