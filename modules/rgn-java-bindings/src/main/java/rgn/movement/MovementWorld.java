// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Objects;
import java.util.OptionalLong;
import rgn.support.Status;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.support.Revision;

/** Live coherent host physics; callbacks observe/check, never apply motion.
 * Metadata is pure O(1). Host data/stubs and their meaning remain valid until
 * every dependent prepared movement closes. Revision changes invalidate samples. */
public interface MovementWorld {
    record Metadata(Revision source, Vec3 gravity) {
        public Metadata {
            Objects.requireNonNull(source);
            Objects.requireNonNull(gravity);
        }
    }
    record Check(MovementStatus detail, MovementRefusal refusal, MovementCoverage coverage,
                 Revision source) {
        public Check {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(refusal);
            Objects.requireNonNull(coverage);
            Objects.requireNonNull(source);
        }
    }
    record PoseSample(Status status, MovementStatus detail, OptionalLong hostState) {
        public PoseSample {
            Objects.requireNonNull(status);
            Objects.requireNonNull(detail);
            Objects.requireNonNull(hostState);
        }
    }
    /** Callback-local observation of the current candidate's world. No validation,
     * preparation or actuation; all views expire when sampleInWorld returns. */
    interface View {
        Metadata metadata();
        PoseSample samplePose(double elapsed);
    }
    Metadata metadata();
    /** Uses the borrowed trajectory's native credits/scratch; the view expires on return.
     * The host checks body extent/pose/contact/actuation and reports real coverage/source. */
    Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory);
    /** Captured once with this world. Null means no clearance capability. */
    default CorridorClearance routeClearance() { return null; }
    /** Selected once at preparation; null explicitly omits world-dependent pose replay. */
    default PoseSampler poseSampler() { return null; }
}
