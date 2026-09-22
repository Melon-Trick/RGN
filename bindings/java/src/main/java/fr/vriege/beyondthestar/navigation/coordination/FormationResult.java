package fr.vriege.beyondthestar.navigation.coordination;

import java.util.List;

/**
 * Independent placement snapshot.
 * @param info diagnostics
 * @param assignments in input-agent order
 */
public record FormationResult(FormationInfo info, List<FormationAssignment> assignments) {
    /** Validates and retains the supplied record components. */
    public FormationResult {
        assignments = List.copyOf(assignments);
    }
}
