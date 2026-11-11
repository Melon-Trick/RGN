// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Vec3;
import rgn.movement.State;
import rgn.support.Status;

/** Host extension of the native steering registry; output is a preference, never a command. */
@FunctionalInterface
public interface SteeringAlgorithm {
    /** Owned snapshots. Nullable optional blocks preserve absence; vectors use world axes. */
    record Input(State observed, Steering.Target target, Steering.Epoch epoch, double interval,
                 Vec3 planeNormal, Vec3 reversalAxis, Steering.FacingObservation facing,
                 Steering.Displacement displacementPrediction,
                 Steering.FacingObservation attitudeTarget, Plane plane, Steering.DriveTarget drive,
                 Steering.AngularVelocityTarget angularVelocityTarget, Vec3 linearPlaneNormal,
                 Steering.RadiusProgram radiusProgram, Steering.Ellipse ellipse,
                 Steering.Frame orbitFrame, Steering.Lead lead) {}

    record Plane(Vec3 origin, Vec3 normal, double signedDistance, Steering.Epoch epoch) {}

    record Settings(double maximumSpeed, double maximumAcceleration, double arrivalRadius,
                    double slowingRadius, long maximumTerms, long maximumScratchBytes,
                    OptionalDouble fleeDistance, Steering.PredictionSettings prediction,
                    Steering.RangeSettings range, OptionalDouble tangentialSpeed,
                    Steering.FacingSettings facing, OptionalDouble planeResponseTime,
                    OptionalDouble rendezvousResponseTime, Steering.SpringSettings spring) {}

    /** Native grant and scratch, usable only on this callback's thread until it returns.
     * Ignored native overdraw remains effective. VM allocations and external host work
     * are not measured automatically. Declare host work with consume.
     */
    interface Context {
        long remainingWork();
        boolean consume(long credits);
        /** Native quota allocation; throws RegistryException on refusal.
         * The bounded segment expires at callback return. Do not forge an unscoped alias. */
        MemorySegment allocate(long bytes, long alignment);
    }

    record Result(Status status, Steering.Issue issue, Optional<Vec3> velocity,
                  boolean passiveTranslation) {
        public Result {
            Objects.requireNonNull(status);
            Objects.requireNonNull(issue);
            Objects.requireNonNull(velocity);
        }
        public static Result velocity(Vec3 value) {
            return new Result(Status.READY, Steering.Issue.NONE, Optional.of(value), false);
        }
        public static Result passive() {
            return new Result(Status.READY, Steering.Issue.NONE, Optional.empty(), true);
        }
        public static Result refused(Status status, Steering.Issue issue) {
            if (status == Status.READY)
                throw new IllegalArgumentException("A refusal cannot be READY");
            return new Result(status, issue, Optional.empty(), false);
        }
    }

    record Validation(Status status, Steering.Issue issue) {
        public Validation {
            Objects.requireNonNull(status);
            Objects.requireNonNull(issue);
        }
        public static Validation ready() {
            return new Validation(Status.READY, Steering.Issue.NONE);
        }
    }

    /** Called even for a zero-weight contribution; it cannot publish a preference. */
    @FunctionalInterface
    interface Validator {
        Validation validate(Input input, Settings settings, Context context);
    }

    Result calculate(Input input, Settings settings, Context context);
}
