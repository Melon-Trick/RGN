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
                                 double maximumStep, long checkBytes, long samplingBytes,
                                 long maximumModelBytes) {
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

    /** Closed native request alternatives; an acquisition supplies data, never selects a branch. */
    sealed interface Intent permits Direct, Selected, Guarded, Acquired {
        default ExtendedComposition composition() {
            return this instanceof Direct d ? d.value() : null;
        }
        default Selection selection() {
            return this instanceof Selected s ? s.value() : null;
        }
        default SteeringGuard.Selection guards() {
            return this instanceof Guarded g ? g.value() : null;
        }
        static Intent of(ExtendedComposition composition, Selection selection,
                         SteeringGuard.Selection guards) {
            requireIntent(composition, selection, guards);
            return composition != null ? new Direct(composition)
            : selection != null        ? new Selected(selection)
                                       : new Guarded(guards);
        }
    }
    record Direct(ExtendedComposition value) implements Intent {
        public Direct {
            Objects.requireNonNull(value);
        }
    }
    record Selected(Selection value) implements Intent {
        public Selected {
            Objects.requireNonNull(value);
        }
    }
    record Guarded(SteeringGuard.Selection value) implements Intent {
        public Guarded {
            Objects.requireNonNull(value);
        }
    }
    record Acquired(SteeringProgram.ObservationSource source) implements Intent {
        public Acquired {
            Objects.requireNonNull(source);
        }
    }
    /** Fixed standalone program opening responses; configured profiles retain their own resolved values. */
    record ResponseSettings(SpringSettings spring, OptionalDouble planeResponseTime,
                            OptionalDouble rendezvousResponseTime) {
        public ResponseSettings {
            Objects.requireNonNull(planeResponseTime);
            Objects.requireNonNull(rendezvousResponseTime);
        }
    }
    public record Request(World world, long body, Revision execution, Revision configuration,
                          Observation observed, double duration, Settings steering, Limits limits,
                          PhysicalLimits physical, Model model, Intent intent,
                          ResponseSettings responses, Optional<SteeringRegistry> registry) {
        public Request {
            Objects.requireNonNull(intent);
            Objects.requireNonNull(registry);
        }
        public Request(World world, long body, Revision execution, Revision configuration,
                       Observation observed, double duration, Settings steering, Limits limits,
                       PhysicalLimits physical, Model model, Intent intent,
                       ResponseSettings responses) {
            this(world, body, execution, configuration, observed, duration, steering, limits,
                 physical, model, intent, responses, Optional.empty());
        }
        /** Borrow this registry for preparation only; the phase retains no callback stubs. */
        public Request usingRegistry(SteeringRegistry value) {
            return new Request(world, body, execution, configuration, observed, duration, steering,
                               limits, physical, model, intent, responses, Optional.of(value));
        }
        public Request(World world, long body, Revision execution, Revision configuration,
                       Observation observed, double duration, Settings steering, Limits limits,
                       PhysicalLimits physical, Model model, ExtendedComposition composition,
                       Selection selection, SteeringGuard.Selection guards, SpringSettings spring) {
            this(world, body, execution, configuration, observed, duration, steering, limits,
                 physical, model, Intent.of(composition, selection, guards),
                 spring == null ? null
                                : new ResponseSettings(spring, OptionalDouble.empty(),
                                                       OptionalDouble.empty()));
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
        public ExtendedComposition composition() {
            return intent.composition();
        }
        public Selection selection() {
            return intent.selection();
        }
        public SteeringGuard.Selection guards() {
            return intent.guards();
        }
        public SpringSettings spring() {
            return responses == null ? null : responses.spring();
        }
        public Request withIntent(Intent value) {
            return new Request(world, body, execution, configuration, observed, duration, steering,
                               limits, physical, model, value, responses, registry);
        }
        public Request withSelection(Selection value) {
            return withIntent(new Selected(value));
        }
        public Request withGuards(SteeringGuard.Selection value) {
            return withIntent(new Guarded(value));
        }
        public Request withResponses(ResponseSettings value) {
            return new Request(world, body, execution, configuration, observed, duration, steering,
                               limits, physical, model, intent, Objects.requireNonNull(value),
                               registry);
        }
        /** Applies to all branches; never replaces the other fixed responses. */
        public Request withSpring(SpringSettings value) {
            return withResponses(new ResponseSettings(
                Objects.requireNonNull(value),
                responses == null ? OptionalDouble.empty() : responses.planeResponseTime(),
                responses == null ? OptionalDouble.empty() : responses.rendezvousResponseTime()));
        }
    }

    /** Transport limits only. Behavioral and physical limits come from the resolved profile. */
    public record
        ProfileLimits(long maximumWireBytes, long maximumKeyBytes, long maximumMovementKeyBytes,
                      long maximumConversionBytes, long work) {
        public ProfileLimits {
            if (maximumWireBytes < 0 || maximumKeyBytes < 0 || maximumMovementKeyBytes < 0 ||
                maximumConversionBytes < 0 || work < 0)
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
    public record
        ProfileRequest(World world, Revision execution, Observation observed, String movement,
                       double duration, ProfileLimits limits, Intent intent, PoseSampler pose,
                       LocalAvoidance avoidance, Optional<SteeringRegistry> registry) {
        public ProfileRequest {
            Objects.requireNonNull(registry);
            Objects.requireNonNull(intent);
            Objects.requireNonNull(world);
            Objects.requireNonNull(execution);
            Objects.requireNonNull(observed);
            Objects.requireNonNull(movement);
            Objects.requireNonNull(limits);
        }
        public ProfileRequest(World world, Revision execution, Observation observed,
                              String movement, double duration, ProfileLimits limits, Intent intent,
                              PoseSampler pose, LocalAvoidance avoidance) {
            this(world, execution, observed, movement, duration, limits, intent, pose, avoidance,
                 Optional.empty());
        }
        /** Registry selection is independent of the immutable profile and its physical settings. */
        public ProfileRequest usingRegistry(SteeringRegistry value) {
            return new ProfileRequest(world, execution, observed, movement, duration, limits,
                                      intent, pose, avoidance, Optional.of(value));
        }
        public ProfileRequest(World world, Revision execution, Observation observed,
                              String movement, double duration, ProfileLimits limits,
                              ExtendedComposition composition, Selection selection,
                              SteeringGuard.Selection guards, PoseSampler pose,
                              LocalAvoidance avoidance) {
            this(world, execution, observed, movement, duration, limits,
                 Intent.of(composition, selection, guards), pose, avoidance);
        }
        public ExtendedComposition composition() {
            return intent.composition();
        }
        public Selection selection() {
            return intent.selection();
        }
        public SteeringGuard.Selection guards() {
            return intent.guards();
        }
        public ProfileRequest withIntent(Intent value) {
            return new ProfileRequest(world, execution, observed, movement, duration, limits, value,
                                      pose, avoidance, registry);
        }
    }
    /** Retained profile and opening transport limits; no new settings or grant. */
    public record ProfileNextPhase(String movement, double duration, Intent intent,
                                   LocalAvoidance avoidance, Optional<SteeringRegistry> registry) {
        public ProfileNextPhase {
            Objects.requireNonNull(registry);
            Objects.requireNonNull(movement);
            Objects.requireNonNull(intent);
        }
        public ProfileNextPhase(String movement, double duration, Intent intent,
                                LocalAvoidance avoidance) {
            this(movement, duration, intent, avoidance, Optional.empty());
        }
        /** Each continuation selects its calculation registry explicitly; no inherited callback owner. */
        public ProfileNextPhase usingRegistry(SteeringRegistry value) {
            return new ProfileNextPhase(movement, duration, intent, avoidance, Optional.of(value));
        }
        public ProfileNextPhase(String movement, double duration, ExtendedComposition composition,
                                Selection selection, SteeringGuard.Selection guards,
                                LocalAvoidance avoidance) {
            this(movement, duration, Intent.of(composition, selection, guards), avoidance);
        }
        public ExtendedComposition composition() {
            return intent.composition();
        }
        public Selection selection() {
            return intent.selection();
        }
        public SteeringGuard.Selection guards() {
            return intent.guards();
        }
    }

    public record Locomotion(Observation observed, Revision frame,
                             Optional<FacingObservation> facing, Optional<Vec3> velocity,
                             Optional<Vec3> angularVelocity, OptionalDouble terminalSpeedLimit,
                             double duration, double maximumSpeed, double maximumAcceleration,
                             double maximumAngularSpeed, double maximumAngularAcceleration) {}

    /** A ready endpoint must belong to the same body and the observed world. */
    public record Endpoint(Status status, State state, long work) {}

    public enum Coverage { ENDPOINTS, WHOLE_MOVEMENT }

    public record Proof(Status status, Revision source, Coverage coverage, long work) {}

    /** Synchronous queries. The host checks the complete oriented body and contacts during the phase. */
    public interface Host {
        Endpoint resolve(Locomotion input, long availableWork);
        Proof validate(Locomotion input, MovementPhase phase, Trajectory trajectory,
                       long availableWork);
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

    public record
        Diagnostics(Status status, Optional<ExtendedReport> preference, long work,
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

    public record NextPhase(double duration, Model model, Intent intent,
                            Optional<SteeringRegistry> registry) {
        public NextPhase {
            Objects.requireNonNull(registry);
            Objects.requireNonNull(model);
            Objects.requireNonNull(intent);
        }
        public NextPhase(double duration, Model model, Intent intent) {
            this(duration, model, intent, Optional.empty());
        }
        /** Borrowed only for this continuation; it does not renew the execution grant. */
        public NextPhase usingRegistry(SteeringRegistry value) {
            return new NextPhase(duration, model, intent, Optional.of(value));
        }
        public NextPhase(double duration, Model model, ExtendedComposition composition,
                         Selection selection, SteeringGuard.Selection guards) {
            this(duration, model, Intent.of(composition, selection, guards));
        }
        public NextPhase(double duration, Model model, ExtendedComposition composition,
                         Selection selection) {
            this(duration, model, composition, selection, null);
        }
        public NextPhase(double duration, Model model, ExtendedComposition composition) {
            this(duration, model, composition, null);
        }
        public NextPhase(double duration, Model model, Selection selection) {
            this(duration, model, null, selection);
        }
        public static NextPhase guarded(double duration, Model model,
                                        SteeringGuard.Selection selection) {
            return new NextPhase(duration, model, new Guarded(selection));
        }
        public ExtendedComposition composition() {
            return intent.composition();
        }
        public Selection selection() {
            return intent.selection();
        }
        public SteeringGuard.Selection guards() {
            return intent.guards();
        }
    }

    public record Continuation(Diagnostics diagnostics, Proposal proposal) {}

    private static void requireIntent(ExtendedComposition composition, Selection selection,
                                      SteeringGuard.Selection guards) {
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
    public Continuation continuePhase(Frontier expected, NextPhase next, Host host,
                                      Boundary boundary);

    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host);

    /** Continue with a selected key and a fresh population, without a new work grant. */
    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host,
                                             Boundary boundary);

    /** Direct recipe observations; the retained configuration and remaining grant apply. */
    public Continuation continuePhase(SteeringRecipe recipe, Frontier expected, NextPhase next,
                                      Host host);

    public Continuation continuePhase(SteeringRecipe recipe, Frontier expected, NextPhase next,
                                      Host host, Boundary boundary);

    public Continuation continueProfilePhase(SteeringRecipe recipe, Frontier expected,
                                             ProfileNextPhase next, Host host);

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

    /** The program is pinned for setup; the resulting phase retains its native configuration. */
    static Preparation prepareProgram(SteeringProgram program, Request request, Host host,
                                      Boundary boundary) {
        return NativeSteeringPhase.prepareProgram(program, request, host, boundary);
    }

    static Preparation prepareRecipe(SteeringRecipe recipe, Request request, Host host,
                                     Boundary boundary) {
        return NativeSteeringPhase.prepareRecipe(recipe, request, host, boundary);
    }
}
