// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Borrowed native trajectory, valid on the callback thread until validation returns.
 * Queries never apply motion. Bounds cover the reference point over the whole interval;
 * the host still validates body extent/pose, contacts and actuation. Native query errors
 * other than REFUSED/UNSUPPORTED latch for this validation even if the host returns READY.
 * A geometric refusal or unresolved coverage remains a diagnostic, not a certificate. */
public interface MovementTrajectory extends QueryContext {
    enum Detail {
        UNAVAILABLE,
        READY,
        REFUSED,
        UNSUPPORTED,
        INVALID_INPUT,
        INVALID_SETTINGS,
        STALE,
        WORK_LIMIT,
        MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        CALLBACK_FAILURE,
        NUMERIC_RANGE,
        MISSING_DATA,
        PHASE_LIMIT
    }
    enum Refusal {
        NONE,
        DURATION,
        RANGE,
        VELOCITY,
        ACCELERATION,
        LAUNCH,
        LANDING,
        SUPPORT,
        COLLISION,
        CAPABILITY,
        COVERAGE,
        ENDPOINT
    }
    enum Coverage { ENDPOINTS, WHOLE_MOVEMENT }
    record Sample(State state, Vec3 acceleration, boolean hasContact) {}
    /** Boundary diagnostic from the native algorithm, never a body or execution certificate. */
    record Check(Refusal refusal, Coverage coverage, Revision source) {}
    record AnchorBoundary(Vec3 center, double radius, long maximumSubdivision, Revision source) {
        public AnchorBoundary {
            if (maximumSubdivision < 0)
                throw new IllegalArgumentException("Negative subdivision");
        }
    }
    /** Sample/bounds values require READY. A boundary check retains its native diagnostic
     * on refusal too; UNAVAILABLE means the transport did not obtain a native result. */
    record Query<T>(Status status, Detail detail, Optional<T> value) {}
    Revision source();
    Revision model();
    long body();
    double duration();
    Query<Sample> sample(double elapsed);
    Query<Bounds> bounds(double begin, double end);
    Query<Check> checkAnchorBoundary(AnchorBoundary boundary);
}
