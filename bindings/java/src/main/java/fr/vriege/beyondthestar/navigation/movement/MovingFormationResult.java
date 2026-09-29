package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.ReservationConflict;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;
import java.util.Objects;

/** Immutable copy of the native physical result. Refusals never carry partial tracks.
 *
 * @param status path status
 *
 * @param failure explicit refusal reason
 *
 * @param checks measured work
 *
 * @param steps physical controller updates
 *
 * @param legs continuous forecasts after collinear coalescence
 *
 * @param failedAgent diagnostic member identity
 *
 * @param failedFrame diagnostic zero-based frame
 *
 * @param admission atomic publication result, if requested
 *
 * @param frames measured guide diagnostics
 *
 * @param tracks synchronized physically certified trajectories
 * @param restoration optional terminal layout restoration, separate from primary admission */
public record MovingFormationResult(
        PathResultStatus status,
        MovingFormationFailure failure,
        long checks,
        long steps,
        long legs,
        long failedAgent,
        long failedFrame,
        ReservationConflict admission,
        List<Frame> frames,
        List<Track> tracks,
        Restoration restoration) {
    /** Copies result collections. */
    public MovingFormationResult {
        frames = List.copyOf(frames);
        tracks = List.copyOf(tracks);
        Objects.requireNonNull(restoration);
    }

    /** Preserves construction without terminal restoration diagnostics.
     * @param status path status
     * @param failure primary refusal reason
     * @param checks measured work
     * @param steps controller updates
     * @param legs continuous forecasts
     * @param failedAgent member identity
     * @param failedFrame frame index
     * @param admission publication result
     * @param frames guide diagnostics
     * @param tracks physical samples */
    public MovingFormationResult(
            PathResultStatus status,
            MovingFormationFailure failure,
            long checks,
            long steps,
            long legs,
            long failedAgent,
            long failedFrame,
            ReservationConflict admission,
            List<Frame> frames,
            List<Track> tracks) {
        this(
                status,
                failure,
                checks,
                steps,
                legs,
                failedAgent,
                failedFrame,
                admission,
                frames,
                tracks,
                new Restoration(false, PathResultStatus.SUCCESS, MovingFormationFailure.NONE));
    }

    /** Reports a secondary restoration attempt without relabeling the main result.
     * @param attempted whether terminal restoration was attempted
     * @param status restoration outcome, meaningful when attempted
     * @param failure explicit restoration refusal reason */
    public record Restoration(boolean attempted, PathResultStatus status, MovingFormationFailure failure) {
        /** Rejects missing native identities. */
        public Restoration {
            Objects.requireNonNull(status);
            Objects.requireNonNull(failure);
        }
    }
    /** Reports terrain measurement and selected layout at a guide frame.
     * @param frame guide placement
     * @param measuredWidth measured local width
     *
     * @param selectedWidth anticipated layout width
     * @param shape effective shape
     *
     * @param narrowed whether layout contracted
     * @param columns effective columns
     *
     * @param seconds guide crossing time */
    public record Frame(
            NavigationTransform frame,
            float measuredWidth,
            float selectedWidth,
            FormationShape shape,
            boolean narrowed,
            long columns,
            double seconds) {}
    /** Contains the synchronized physical samples for one member.
     * @param agent stable identity
     * @param radius reservation sphere
     * @param points physical anchor samples
     * @param reservationOffset sphere centre displacement */
    public record Track(long agent, float radius, List<TimedPoint> points, Vec3 reservationOffset) {
        /** Preserves zero-offset track construction.
         * @param agent identity
         * @param radius sphere radius
         * @param points anchor samples */
        public Track(long agent, float radius, List<TimedPoint> points) {
            this(agent, radius, points, Vec3.ZERO);
        }
        /** Copies samples. */
        public Track {
            points = List.copyOf(points);
        }
    }
}
