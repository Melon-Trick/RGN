package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import java.util.List;
import java.util.Objects;

/** Immutable native proposal; a finite candidate graph is not a complete geometric solver.
 * No controller, arrival, external-body movement or certified fitted curve is produced.
 * @param status explicit native outcome; NO_PATH means no route in this finite candidate graph
 * @param points proposed chords, empty on refusal
 * @param expandedNodes native router expansions
 * @param work cumulative work to reuse when applying the same proposal quota */
public record StationaryGroundResult(
        PathResultStatus status, List<Vec3> points, long expandedNodes, StationaryGroundWork work) {
    /** Copies points; retains no native handle, callback or control. */
    public StationaryGroundResult {
        Objects.requireNonNull(status);
        points = List.copyOf(points);
        Objects.requireNonNull(work);
    }
}
