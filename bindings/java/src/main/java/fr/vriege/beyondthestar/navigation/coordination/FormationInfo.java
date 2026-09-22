package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;

/**
 * Completed placement diagnostics.
 * @param status outcome
 * @param shape effective shape
 * @param narrowed automatic layout narrowing
 * @param columns grid/column count
 * @param evaluations work charged
 * @param assignmentCount output count
 * @param totalCost sum of assignment costs
 */
public record FormationInfo(
        PathResultStatus status,
        FormationShape shape,
        boolean narrowed,
        long columns,
        long evaluations,
        long assignmentCount,
        double totalCost) {}
