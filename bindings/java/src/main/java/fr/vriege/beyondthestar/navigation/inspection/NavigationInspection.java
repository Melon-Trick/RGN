package fr.vriege.beyondthestar.navigation.inspection;

import java.util.List;
import java.util.Objects;
import java.util.Set;

/**
 * Java-owned snapshot, valid after source mutation or destruction.
 * @param status capture state
 * @param domain native navigation domain identifier
 * @param source native source identity, or zero for an aggregate
 * @param revision source revision
 * @param referenceFrame reference frame identity, or zero
 * @param frameRevision reference frame revision
 * @param supported layers implemented by the source
 * @param available layers whose data was retained, including valid empty layers
 * @param truncated layers cut by capture or output limits
 * @param primitives immutable world-space geometry
 * @param workItems native items visited
 */
public record NavigationInspection(
        Status status,
        long domain,
        long source,
        long revision,
        long referenceFrame,
        long frameRevision,
        Set<InspectionLayer> supported,
        Set<InspectionLayer> available,
        Set<InspectionLayer> truncated,
        List<InspectionPrimitive> primitives,
        long workItems) {
    /** Compatibility constructor for existing snapshots.
     * @param status capture state
     * @param domain domain identity
     * @param source source identity
     * @param revision source generation
     * @param referenceFrame frame identity
     * @param frameRevision frame generation
     * @param supported supported layers
     * @param available available layers
     * @param truncated truncated layers
     * @param primitives geometry
     */
    public NavigationInspection(
            Status status,
            long domain,
            long source,
            long revision,
            long referenceFrame,
            long frameRevision,
            Set<InspectionLayer> supported,
            Set<InspectionLayer> available,
            Set<InspectionLayer> truncated,
            List<InspectionPrimitive> primitives) {
        this(
                status,
                domain,
                source,
                revision,
                referenceFrame,
                frameRevision,
                supported,
                available,
                truncated,
                primitives,
                0);
    }
    /** Native capture state, distinct from per-layer availability. */
    public enum Status {
        /** A valid source was inspected. */
        SUCCESS,
        /** The request was invalid. */
        INVALID_REQUEST,
        /** No inspectable generation is available. */
        UNAVAILABLE,
        /** Work or temporary storage admission was exhausted. */
        BUDGET_EXCEEDED
    }
    /** Copies the snapshot payload and layer sets. */
    public NavigationInspection {
        Objects.requireNonNull(status, "status");
        supported = Set.copyOf(supported);
        available = Set.copyOf(available);
        truncated = Set.copyOf(truncated);
        primitives = List.copyOf(primitives);
    }
}
