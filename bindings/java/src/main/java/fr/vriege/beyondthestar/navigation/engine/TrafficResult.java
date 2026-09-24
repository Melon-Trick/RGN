package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;

/** Last completed native comparison. Failure does not replace the current movement status.
 * @param decision arbitration outcome
 * @param status query or forecast status
 * @param currentSeconds current route score
 * @param candidateSeconds candidate route score
 * @param forecastSteps total controller work
 */
public record TrafficResult(
        TrafficDecision decision,
        PathResultStatus status,
        double currentSeconds,
        double candidateSeconds,
        long forecastSteps) {}
