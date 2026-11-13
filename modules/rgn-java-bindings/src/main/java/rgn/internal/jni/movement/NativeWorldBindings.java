// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Explicit native world capabilities; every query is read-only with respect to host physics.
 * Public DSL/factory cutover remains part of the complete binding migration. */
public final class NativeWorldBindings {
    private NativeWorldBindings() {}
    public interface Provider extends MovementWorld {
        Definition capabilities();
    }
    /** Captured once. Null optional roles genuinely omit those capabilities. */
    public record Definition(SteeringHost steering, FollowingHost following, CoastingHost coasting,
                             BoundaryHost boundary) {
        public Definition { Objects.requireNonNull(steering); }
    }
    public record Locomotion(Observation observation, SteeringSettings settings,
                             Optional<Steering.FacingObservation> facing, Optional<Vec3> velocity,
                             Optional<Vec3> angularVelocity, double duration, Optional<State> guide,
                             boolean passiveTranslation, OptionalDouble terminalSpeedLimit) {}
    public record Endpoint(MovementStatus detail, MovementRefusal refusal, Optional<State> state) {
        public Endpoint {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(refusal);
            Objects.requireNonNull(state);
        }
    }
    public record
        Snapshot(long body, Revision source, long version, Steering.FacingObservation facing,
                 Steering.Target target, Optional<Steering.Displacement> prediction,
                 Optional<Steering.Target> facingTarget) {}
    public record Observed(MovementStatus detail, Optional<Snapshot> snapshot) {
        public Observed {
            Objects.requireNonNull(detail);
            Objects.requireNonNull(snapshot);
        }
    }
    public interface SteeringHost {
        /** Pure O(1) metadata, coherent with the same world's revision. */
        Revision frame();
        Endpoint resolve(Locomotion input, QueryContext context);
        /** Full continuous oriented body/contact/actuation check, never endpoint samples alone. */
        MovementWorld.Check validate(Locomotion input, MovementModel.Candidate candidate,
                                     MovementTrajectory trajectory);
    }
    @FunctionalInterface
    public interface FollowingHost {
        Observed observe(Observation observed, QueryContext context);
    }
    public interface CoastingHost {
        Endpoint resolve(Locomotion input, NativeModelView model, QueryContext context);
        MovementWorld.Check validate(Locomotion input, MovementModel.Candidate candidate,
                                     MovementTrajectory trajectory);
    }
    @FunctionalInterface
    public interface BoundaryHost {
        MovementStatus validate(Locomotion input, MovementModel.Candidate candidate,
                                MovementTrajectory trajectory, Revision permit);
    }
}
