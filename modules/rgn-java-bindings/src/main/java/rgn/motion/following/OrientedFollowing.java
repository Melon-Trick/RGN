// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.following;

import java.util.Objects;
import java.util.OptionalDouble;
import rgn.geometry.Vec3;
import rgn.motion.following.PathFollowing;
import rgn.motion.steering.Steering.Displacement;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.FacingSettings;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.RangeSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.SteeringPhase.Endpoint;
import rgn.motion.steering.SteeringPhase.Locomotion;
import rgn.motion.steering.SteeringPhase.Proof;
import rgn.motion.steering.SteeringPhase.Trajectory;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationOptions;
import rgn.support.Revision;
import rgn.support.Status;

/** Host observations and full-body proof for native guide following with an angular axis. */
public final class OrientedFollowing {
    public enum FacingTarget { TRANSLATION, INDEPENDENT }

    /** Null keys and settings disable the corresponding optional axes or capabilities. */
    public record Axes(String radial, String tangential, String facing, FacingTarget facingTarget,
        Vec3 tangentNormal, Vec3 facingNormal, Vec3 reversalAxis, PredictionSettings prediction,
        RangeSettings range, OptionalDouble tangentialSpeed, FacingSettings angular) {}

    public record Avoidance(double trackingError, long maximumNeighbors, int maximumSubdivision) {
        public Avoidance {
            if (maximumNeighbors < 0 || maximumSubdivision < 0) {
                throw new IllegalArgumentException(
                    "Following avoidance limits must be nonnegative");
            }
        }
    }

    /** A null linear strategy and empty weights select the guide's original translation without avoidance. */
    public record Options(NavigationOptions common, Axes axes, Revision frame, Host host,
        PoseSampler pose, Avoidance avoidance) {
        public Options(
            NavigationOptions common, Axes axes, Revision frame, Host host, PoseSampler pose) {
            this(common, axes, frame, host, pose, null);
        }

        public Options {
            Objects.requireNonNull(common.following());
            Objects.requireNonNull(axes);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(host);
            Objects.requireNonNull(pose);
        }
    }

    /** Shareable steering settings. The frame identifies their coordinate system. */
    public record
        Policy(PathFollowing.Settings following, Axes axes, Revision frame, Avoidance avoidance) {
        public Policy {
            Objects.requireNonNull(following);
            Objects.requireNonNull(axes);
            Objects.requireNonNull(frame);
        }
    }

    /** Callbacks belong to one world's revision. The binding cap covers its
     * native callback controls and, in a SessionBinding, the snapshot controls.
     * Host and VM storage are separate from this cap. */
    public record Binding(Revision frame, Host host, PoseSampler pose, long maximumWireBytes) {
        public Binding {
            Objects.requireNonNull(frame);
            Objects.requireNonNull(host);
            Objects.requireNonNull(pose);
            if (maximumWireBytes < 0) {
                throw new IllegalArgumentException("Following callback budget must be nonnegative");
            }
        }
    }

    /** All fields describe a single observed body, source, version and frame. */
    public record Snapshot(long body, Revision source, long version, FacingObservation facing,
        Target translationTarget, Target facingTarget, Displacement prediction) {}

    public record Observed(Status status, Snapshot snapshot, long work) {}

    public interface Host {
        Observed observe(Observation body, long availableWork);
        Endpoint resolve(Locomotion input, State guideEndpoint, long availableWork);
        Proof validate(
            Locomotion input, MovementPhase phase, Trajectory trajectory, long availableWork);
    }

    public record
        PoseRequest(Revision model, State initial, State terminal, long body, double duration) {}

    public record PoseSample(Status status, long hostState, long work) {}

    /** Pure replay of a model revision at phase-local time. Return the exact endpoint identities. */
    @FunctionalInterface
    public interface PoseSampler {
        PoseSample sample(PoseRequest request, double time, long availableWork);
    }

    /** Live following and the initial planning snapshot have separate callback lifetimes. */
    public record SessionBinding(Binding live, PoseSampler snapshot) {
        public SessionBinding {
            Objects.requireNonNull(live);
            Objects.requireNonNull(snapshot);
        }
    }

    private OrientedFollowing() {}
}
