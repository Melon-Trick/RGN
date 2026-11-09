// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.transport.steering.NativeSteeringPhase;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.Selection;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.CubicMovement;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.AvoidancePlane;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.MovementExecution.Reference;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** Local steering execution; owns one plan and its movement authority until close. */
public interface SteeringPhase extends AutoCloseable {
    public record World(Revision source, Revision frame, Vec3 gravity) {}

    public record PhysicalLimits(double positionError, double velocityError, double timeError,
        double maximumStep, long checkBytes, long samplingBytes, long maximumModelBytes) {
        public PhysicalLimits {
            if (checkBytes < 0 || samplingBytes < 0 || maximumModelBytes < 0) {
                throw new IllegalArgumentException("MovementPhase byte limits must be nonnegative");
            }
        }
    }

    public sealed interface Model permits CubicModel, SampledModel {}

    /** The cubic model keeps one host state. Use sampled states when the state identity changes. */
    public record CubicModel(CubicMovement move, OptionalDouble maximumControlAcceleration)
        implements Model {}

    public record SampledModel(SampledMovement move) implements Model {}

    public record Request(World world, long body, Revision execution, Revision configuration,
        Observation observed, double duration, Settings steering, Limits limits,
        PhysicalLimits physical, Model model, ExtendedComposition composition, Selection selection,
        SteeringGuard.Selection guards, SpringSettings spring) {
        public Request {
            requireIntent(composition, selection, guards);
        }

        public Request(World world, long body, Revision execution, Revision configuration,
            Observation observed, double duration, Settings steering, Limits limits,
            PhysicalLimits physical, Model model, ExtendedComposition composition,
            Selection selection, SteeringGuard.Selection guards) {
            this(world, body, execution, configuration, observed, duration, steering, limits,
                physical, model, composition, selection, guards, null);
        }

        public Request(World world, long body, Revision execution, Revision configuration,
            Observation observed, double duration, Settings steering, Limits limits,
            PhysicalLimits physical, Model model, ExtendedComposition composition,
            Selection selection) {
            this(world, body, execution, configuration, observed, duration, steering, limits,
                physical, model, composition, selection, null);
        }

        public Request(World world, long body, Revision execution, Revision configuration,
            Observation observed, double duration, Settings steering, Limits limits,
            PhysicalLimits physical, Model model, ExtendedComposition composition) {
            this(world, body, execution, configuration, observed, duration, steering, limits,
                physical, model, composition, null);
        }

        public Request withSelection(Selection value) {
            return new Request(world, body, execution, configuration, observed, duration, steering,
                limits, physical, model, null, Objects.requireNonNull(value), null, spring);
        }

        public Request withGuards(SteeringGuard.Selection value) {
            return new Request(world, body, execution, configuration, observed, duration, steering,
                limits, physical, model, null, null, Objects.requireNonNull(value), spring);
        }

        /** The opening settings apply to every choice and remain fixed during continuation. */
        public Request withSpring(SpringSettings value) {
            return new Request(world, body, execution, configuration, observed, duration, steering,
                limits, physical, model, composition, selection, guards,
                Objects.requireNonNull(value));
        }
    }

    /** Transport limits only. Behavioral and physical limits come from the resolved profile. */
    public record ProfileLimits(long maximumWireBytes, long maximumKeyBytes,
        long maximumMovementKeyBytes, long maximumConversionBytes, long work) {
        public ProfileLimits {
            if (maximumWireBytes < 0 || maximumKeyBytes < 0 || maximumMovementKeyBytes < 0
                || maximumConversionBytes < 0 || work < 0)
                throw new IllegalArgumentException("Profile phase limits must be nonnegative");
        }
    }

    /** Borrowed for this attempt only; independent neighbors require no reciprocal peer permit. */
    public record LocalAvoidance(AvoidanceSnapshot snapshot, long selfIndex,
        boolean selfHullCoversPhase, AvoidancePlane velocityPlane) {
        public LocalAvoidance {
            Objects.requireNonNull(snapshot);
            if (selfIndex < 0)
                throw new IllegalArgumentException("Negative self index");
        }
    }

    /** Exactly one intent; no movement definition or profile settings can be replaced here. */
    public record ProfileRequest(World world, Revision execution, Observation observed,
        String movement, double duration, ProfileLimits limits, ExtendedComposition composition,
        Selection selection, SteeringGuard.Selection guards, PoseSampler pose,
        LocalAvoidance avoidance) {
        public ProfileRequest {
            requireIntent(composition, selection, guards);
            Objects.requireNonNull(world);
            Objects.requireNonNull(execution);
            Objects.requireNonNull(observed);
            Objects.requireNonNull(movement);
            Objects.requireNonNull(limits);
        }
    }

    /** The retained profile and opening transport limits apply to this continuation. */
    public record
        ProfileNextPhase(String movement, double duration, ExtendedComposition composition,
            Selection selection, SteeringGuard.Selection guards, LocalAvoidance avoidance) {
        public ProfileNextPhase {
            Objects.requireNonNull(movement);
            requireIntent(composition, selection, guards);
        }
    }

    public record Locomotion(Observation observed, Revision frame,
        Optional<FacingObservation> facing, Optional<Vec3> velocity, Optional<Vec3> angularVelocity,
        OptionalDouble terminalSpeedLimit, double duration, double maximumSpeed,
        double maximumAcceleration, double maximumAngularSpeed, double maximumAngularAcceleration) {
    }

    /** A ready endpoint must belong to the same body and the observed world. */
    public record Endpoint(Status status, State state, long work) {}

    public enum Coverage { ENDPOINTS, WHOLE_MOVEMENT }

    public record Proof(Status status, Revision source, Coverage coverage, long work) {}

    /** Synchronous queries. The host checks the complete oriented body and contacts during the phase. */
    public interface Host {
        Endpoint resolve(Locomotion input, long availableWork);
        Proof validate(
            Locomotion input, MovementPhase phase, Trajectory trajectory, long availableWork);
    }

    public record BoundaryProof(Status status, long work) {}

    @FunctionalInterface
    public interface BoundaryValidator {
        /** Certify the candidate and a bounded physical fallback from its endpoint. */
        BoundaryProof validate(Revision permit, Locomotion input, MovementPhase phase,
            Trajectory trajectory, long availableWork);
    }

    public record Boundary(Revision permit, BoundaryValidator validator) {
        public Boundary {
            Objects.requireNonNull(permit);
            Objects.requireNonNull(validator);
        }
    }

    public record Diagnostics(Status status, Optional<ExtendedReport> preference, long work,
        long preparationWork, long preparationPeakBytes, OptionalLong branch) {
        public Diagnostics(Status status, Optional<ExtendedReport> preference, long work,
            long preparationWork, long preparationPeakBytes) {
            this(status, preference, work, preparationWork, preparationPeakBytes,
                OptionalLong.empty());
        }
    }

    public record Preparation(Diagnostics diagnostics, Optional<SteeringPhase> phase) {}

    public record Query<T>(Status status, Optional<T> value) {}

    public record Frontier(Observation observation, Revision frame, long remainingWork) {}

    public record NextPhase(double duration, Model model, ExtendedComposition composition,
        Selection selection, SteeringGuard.Selection guards) {
        public NextPhase {
            Objects.requireNonNull(model);
            requireIntent(composition, selection, guards);
        }

        public NextPhase(
            double duration, Model model, ExtendedComposition composition, Selection selection) {
            this(duration, model, composition, selection, null);
        }

        public NextPhase(double duration, Model model, ExtendedComposition composition) {
            this(duration, model, composition, null);
        }

        public NextPhase(double duration, Model model, Selection selection) {
            this(duration, model, null, selection);
        }

        public static NextPhase guarded(
            double duration, Model model, SteeringGuard.Selection selection) {
            return new NextPhase(duration, model, null, null, Objects.requireNonNull(selection));
        }
    }

    public record Continuation(Diagnostics diagnostics, Proposal proposal) {}

    private static void requireIntent(
        ExtendedComposition composition, Selection selection, SteeringGuard.Selection guards) {
        int provided =
            (composition == null ? 0 : 1) + (selection == null ? 0 : 1) + (guards == null ? 0 : 1);
        if (provided != 1) {
            throw new IllegalArgumentException("Provide exactly one steering intent");
        }
    }

    /** Read-only borrow valid only on the validation callback's thread and scope. */
    interface Trajectory {
        Query<Reference> sample(double time);
        Query<Bounds> bounds(double begin, double end);
    }

    /** The phase owns this view; closing the phase invalidates it. */
    public MovementExecution execution();

    /** Read the observation confirmed by the final receipt of a retained phase. */
    public Query<Frontier> frontier();

    /** Propose the next phase under the same execution, releasing at its final effect. */
    public Continuation continuePhase(Frontier expected, NextPhase next, Host host);

    /** Propose the next phase, optionally retaining authority at its certified endpoint. */
    public Continuation continuePhase(
        Frontier expected, NextPhase next, Host host, Boundary boundary);

    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host);

    /** Continue with a selected key and a fresh population, without a new work grant. */
    public Continuation continueProfilePhase(
        Frontier expected, ProfileNextPhase next, Host host, Boundary boundary);

    /** Direct recipe observations; the retained configuration and remaining grant apply. */
    public Continuation continuePhase(
        SteeringRecipe recipe, Frontier expected, NextPhase next, Host host);

    public Continuation continuePhase(
        SteeringRecipe recipe, Frontier expected, NextPhase next, Host host, Boundary boundary);

    public Continuation continueProfilePhase(
        SteeringRecipe recipe, Frontier expected, ProfileNextPhase next, Host host);

    public Continuation continueProfilePhase(SteeringRecipe recipe, Frontier expected,
        ProfileNextPhase next, Host host, Boundary boundary);

    /** Publish a newer world and its frame so proposals check that physical revision. */
    public Status publishWorld(Revision world, Revision frame);

    @Override public void close();

    static Preparation prepare(Request request, Host host) {
        return NativeSteeringPhase.prepare(request, host);
    }

    static Preparation prepare(Request request, Host host, Boundary boundary) {
        return NativeSteeringPhase.prepare(request, host, boundary);
    }

    static Preparation prepareRecipe(
        SteeringRecipe recipe, Request request, Host host, Boundary boundary) {
        return NativeSteeringPhase.prepareRecipe(recipe, request, host, boundary);
    }
}
