package fr.vriege.beyondthestar.navigation.world;

import java.util.List;

/** Immutable captured field. Compare info.generation with the graph before consuming it.
 * @param info operation metadata
 * @param entries node order; empty on refusal */
public record FlowField(IncrementalInfo info, List<FlowEntry> entries) {
    /** Validates and retains the supplied record components. */
    public FlowField {
        entries = List.copyOf(entries);
    }
}
