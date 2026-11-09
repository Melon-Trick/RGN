// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.function.LongFunction;
import rgn.OrientedFollowing.PoseSampler;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnAvoidanceAttempt;
import rgn.internal.ffm.RgnAvoidanceVelocityPlane;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnExecutionCommand;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnProfileSteeringNextPhase;
import rgn.internal.ffm.RgnProfileSteeringPhaseInput;
import rgn.internal.ffm.RgnReferenceSample;
import rgn.internal.ffm.RgnResolveSteeringPhase;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledStep;
import rgn.internal.ffm.RgnSnapshotPoseHost;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnSteeringBoundary;
import rgn.internal.ffm.RgnSteeringFacingObservation;
import rgn.internal.ffm.RgnSteeringFrontier;
import rgn.internal.ffm.RgnSteeringLocomotion;
import rgn.internal.ffm.RgnSteeringNextPhase;
import rgn.internal.ffm.RgnSteeringPhaseHost;
import rgn.internal.ffm.RgnSteeringPhaseInput;
import rgn.internal.ffm.RgnSteeringPhaseProof;
import rgn.internal.ffm.RgnSteeringPhaseReport;
import rgn.internal.ffm.RgnSteeringSelectedPhaseReport;
import rgn.internal.ffm.RgnValidateSteeringBoundary;
import rgn.internal.ffm.RgnValidateSteeringPhase;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.navigation.PlanAccess;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.steering.NativeSteeringRecipe;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.Selection;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.CubicMovement;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.AvoidancePlane;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.MovementExecution.Reference;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

/** Local steering execution, with optional continuation at certified boundaries. */
public final class SteeringPhase implements AutoCloseable {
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

    private static void requireRecipeComposition(SteeringRecipe recipe,
        ExtendedComposition composition, Selection selection, SteeringGuard.Selection guards) {
        if (recipe == null)
            return;
        NativeSteeringRecipe.handle(recipe);
        if (composition == null || selection != null || guards != null)
            throw new IllegalArgumentException("A recipe requires direct composition observations");
    }

    private static void requireIntent(
        ExtendedComposition composition, Selection selection, SteeringGuard.Selection guards) {
        int provided =
            (composition == null ? 0 : 1) + (selection == null ? 0 : 1) + (guards == null ? 0 : 1);
        if (provided != 1) {
            throw new IllegalArgumentException("Provide exactly one steering intent");
        }
    }

    private static MemorySegment writeIntent(SteeringWire wire, ExtendedComposition composition,
        Selection selection, SteeringGuard.Selection guards, long work) {
        if (guards != null) {
            return wire.guardSelection(guards, work);
        }
        return selection == null ? wire.extendedComposition(composition)
                                 : wire.selection(selection);
    }

    public record Continuation(Diagnostics diagnostics, Proposal proposal) {}

    /** Read-only borrow valid on the callback thread for the duration of validation. */
    public static final class Trajectory {
        private final long token;
        private final Thread owner = Thread.currentThread();
        private final MemorySegment reference;
        private final MemorySegment bounds;
        private boolean active = true;

        private Trajectory(long token, SteeringWire wire) {
            this(token, RgnReferenceSample.allocate(wire), RgnBounds.allocate(wire));
        }

        private Trajectory(long token, MemorySegment reference, MemorySegment bounds) {
            this.token = token;
            this.reference = reference;
            this.bounds = bounds;
        }

        public Query<Reference> sample(double time) {
            requireActive();
            var status =
                NativeStatus.decode(RgnNative.rgnSteeringTrajectorySample(token, time, reference));
            return new Query<>(status,
                status == Status.READY ? Optional.of(ExecutionWire.reference(reference))
                                       : Optional.empty());
        }

        public Query<Bounds> bounds(double begin, double end) {
            requireActive();
            var status = NativeStatus.decode(
                RgnNative.rgnSteeringTrajectoryBounds(token, begin, end, bounds));
            return new Query<>(status,
                status == Status.READY
                    ? Optional.of(new Bounds(GroundWire.point(RgnBounds.minimum(bounds)),
                          GroundWire.point(RgnBounds.maximum(bounds))))
                    : Optional.empty());
        }

        private void requireActive() {
            if (Thread.currentThread() != owner || !active) {
                throw new IllegalStateException(
                    "The steering trajectory borrow has ended or belongs to another thread");
            }
        }
    }

    private final NavigationPlan plan;
    private final MovementExecution execution;
    private final Limits limits;
    private final ProfileLimits profileLimits;

    private SteeringPhase(NavigationPlan plan, MovementExecution execution, Limits limits) {
        this.plan = plan;
        this.execution = execution;
        this.limits = limits;
        this.profileLimits = null;
    }

    private SteeringPhase(NavigationPlan plan, MovementExecution execution, ProfileLimits limits) {
        this.plan = plan;
        this.execution = execution;
        this.limits = null;
        this.profileLimits = limits;
    }

    public MovementExecution execution() {
        PlanAccess.checkOpen(plan);
        return execution;
    }

    /** Read the observation confirmed by the final receipt of a retained phase. */
    public Query<Frontier> frontier() {
        try (var access = PlanAccess.borrow(plan)) {
            try (var arena = Arena.ofConfined()) {
                return readFrontier(access, arena);
            }
        }
    }

    /** Propose the next phase under the same execution, releasing at its final effect. */
    public Continuation continuePhase(Frontier expected, NextPhase next, Host host) {
        return continuePhase(expected, next, host, null);
    }

    /** Propose the next phase, optionally retaining authority at its certified endpoint. */
    public Continuation continuePhase(
        Frontier expected, NextPhase next, Host host, Boundary boundary) {
        return continuePhase(expected, next, null, host, boundary);
    }

    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host) {
        return continueProfilePhase(expected, next, host, null);
    }

    /** Continue with a selected key and a fresh population, without a new work grant. */
    public Continuation continueProfilePhase(
        Frontier expected, ProfileNextPhase next, Host host, Boundary boundary) {
        return continuePhase(expected, null, Objects.requireNonNull(next), host, boundary);
    }

    /** Direct recipe observations; the retained configuration and remaining grant apply. */
    public Continuation continuePhase(
        SteeringRecipe recipe, Frontier expected, NextPhase next, Host host) {
        return continuePhase(recipe, expected, next, host, null);
    }

    public Continuation continuePhase(
        SteeringRecipe recipe, Frontier expected, NextPhase next, Host host, Boundary boundary) {
        return continuePhase(expected, Objects.requireNonNull(next), null, host, boundary,
            Objects.requireNonNull(recipe));
    }

    public Continuation continueProfilePhase(
        SteeringRecipe recipe, Frontier expected, ProfileNextPhase next, Host host) {
        return continueProfilePhase(recipe, expected, next, host, null);
    }

    public Continuation continueProfilePhase(SteeringRecipe recipe, Frontier expected,
        ProfileNextPhase next, Host host, Boundary boundary) {
        return continuePhase(expected, null, Objects.requireNonNull(next), host, boundary,
            Objects.requireNonNull(recipe));
    }

    private Continuation continuePhase(
        Frontier expected, NextPhase next, ProfileNextPhase profile, Host host, Boundary boundary) {
        return continuePhase(expected, next, profile, host, boundary, null);
    }

    private Continuation continuePhase(Frontier expected, NextPhase next, ProfileNextPhase profile,
        Host host, Boundary boundary, SteeringRecipe recipe) {
        Objects.requireNonNull(expected);
        if (profile == null && next != null)
            requireRecipeComposition(recipe, next.composition(), next.selection(), next.guards());
        else if (profile != null)
            requireRecipeComposition(
                recipe, profile.composition(), profile.selection(), profile.guards());
        if (profile == null)
            Objects.requireNonNull(next);
        Objects.requireNonNull(host);
        var previous = execution.report();
        try (var access = PlanAccess.borrow(plan)) {
            try (var arena = Arena.ofConfined()) {
                var query = readFrontier(access, arena);
                if (query.status() != Status.READY) {
                    return continuationRefused(query.status(), previous);
                }
                var frontier = query.value().orElseThrow();
                if (!frontier.observation().equals(expected.observation())
                    || !frontier.frame().equals(expected.frame())) {
                    return continuationRefused(Status.STALE, previous);
                }
                if (frontier.remainingWork() == 0) {
                    return continuationRefused(Status.WORK_LIMIT, previous);
                }
                if ((profile != null) != (profileLimits != null))
                    return continuationRefused(Status.UNSUPPORTED, previous);
                var wire = profileLimits == null
                    ? new SteeringWire(arena, limits, recipe != null)
                    : new SteeringWire(arena, profileLimits.maximumWireBytes(),
                          profileLimits.maximumKeyBytes(), recipe != null);
                MemorySegment input;
                if (profile != null) {
                    input = RgnProfileSteeringNextPhase.allocate(wire);
                    GroundWire.write(RgnProfileSteeringNextPhase.frame(input), frontier.frame());
                    GroundWire.write(RgnProfileSteeringNextPhase.execution(input),
                        frontier.observation().owner().orElseThrow());
                    RgnProfileSteeringNextPhase.observationVersion(
                        input, frontier.observation().version());
                    RgnProfileSteeringNextPhase.duration(input, profile.duration());
                    wire.writeKey(RgnProfileSteeringNextPhase.movement(input), profile.movement(),
                        true, profileLimits.maximumMovementKeyBytes());
                } else {
                    input = RgnSteeringNextPhase.allocate(wire);
                    GroundWire.write(RgnSteeringNextPhase.frame(input), frontier.frame());
                    GroundWire.write(RgnSteeringNextPhase.execution(input),
                        frontier.observation().owner().orElseThrow());
                    RgnSteeringNextPhase.observationVersion(
                        input, frontier.observation().version());
                    RgnSteeringNextPhase.duration(input, next.duration());
                    var model = writeModel(wire, next.model(), frontier.remainingWork());
                    if (model.count() == 0) {
                        RgnSteeringNextPhase.model(input, model.movement());
                        RgnSteeringNextPhase.maximumControlAcceleration(
                            input, model.acceleration());
                    } else {
                        RgnSteeringNextPhase.sampledModel(input, model.movement());
                        RgnSteeringNextPhase.sampledSteps(input, model.steps());
                        RgnSteeringNextPhase.sampledStepCount(input, model.count());
                    }
                }
                var composition = profile == null ? next.composition() : profile.composition();
                var selection = profile == null ? next.selection() : profile.selection();
                var guards = profile == null ? next.guards() : profile.guards();
                boolean conditional = selection != null;
                var intent =
                    writeIntent(wire, composition, selection, guards, frontier.remainingWork());
                var callbacks = access.callbacks();
                var nativeHost = host(arena, wire, host, callbacks);
                var nativeBoundary = boundary == null ? MemorySegment.NULL
                                                      : boundary(arena, wire, boundary, callbacks);
                var command = RgnExecutionCommand.allocate(wire);
                var permit = RgnRevision.allocate(wire);
                var selected = RgnSteeringSelectedPhaseReport.allocate(wire);
                var output = RgnSteeringSelectedPhaseReport.phase(selected);
                int code;
                if (recipe != null) {
                    code = profile != null
                        ? RgnNative.rgnSteeringRecipeContinueProfilePhase(
                              NativeSteeringRecipe.handle(recipe), access.handle(), input, intent,
                              nativeHost, writeLocalAvoidance(wire, profile.avoidance()),
                              nativeBoundary, command, permit, selected)
                        : RgnNative.rgnSteeringRecipeContinuePhase(
                              NativeSteeringRecipe.handle(recipe), access.handle(), input, intent,
                              nativeHost, nativeBoundary, command, permit, selected);
                } else if (profile != null) {
                    code = RgnNative.rgnSteeringContinueProfilePhase(access.handle(), input,
                        composition != null ? intent : MemorySegment.NULL,
                        selection != null ? intent : MemorySegment.NULL,
                        guards != null ? intent : MemorySegment.NULL, nativeHost,
                        writeLocalAvoidance(wire, profile.avoidance()), nativeBoundary, command,
                        permit, selected);
                } else if (guards != null) {
                    code = RgnNative.rgnSteeringContinueGuardPhase(access.handle(), input, intent,
                        nativeHost, nativeBoundary, command, permit, selected);
                } else {
                    code = RgnNative.rgnSteeringContinuePhase(access.handle(), input,
                        conditional ? MemorySegment.NULL : intent,
                        conditional ? intent : MemorySegment.NULL, nativeHost, nativeBoundary,
                        command, permit, selected);
                }
                var status = NativeStatus.decode(code);
                var report = RgnSteeringPhaseReport.hasExecution(output) != 0
                    ? NativeExecution.readNativeReport(
                          execution, RgnSteeringPhaseReport.execution(output))
                    : previous;
                if (access.callbackFailure() != null) {
                    throw new ExecutionException(Status.CALLBACK_FAILURE, access.callbackFailure());
                }
                var issued = RgnExecutionCommand.sequence(command) == 0
                    ? Optional.<Command>empty()
                    : Optional.of(ExecutionWire.command(
                          command, Optional.empty(), ExecutionWire.readRevision(permit)));
                return new Continuation(readDiagnostics(status, output, selected, wire.used()),
                    new Proposal(report, issued));
            } catch (SteeringWire.Failure failure) {
                return continuationRefused(failure.status, previous);
            }
        }
    }

    private Query<Frontier> readFrontier(PlanAccess.Borrow access, Arena arena) {
        var output = RgnSteeringFrontier.allocate(arena);
        var status =
            NativeStatus.decode(RgnNative.rgnSteeringReadFrontier(access.handle(), output));
        return new Query<>(status,
            status == Status.READY
                ? Optional.of(new Frontier(
                      ExecutionWire.observation(RgnSteeringFrontier.observed(output)),
                      ExecutionWire.readRevision(RgnSteeringFrontier.frame(output)).orElseThrow(),
                      RgnSteeringFrontier.remainingWork(output)))
                : Optional.empty());
    }

    private static Continuation continuationRefused(
        Status status, MovementExecution.Report report) {
        return new Continuation(new Diagnostics(status, Optional.empty(), report.work(), 0, 0),
            new Proposal(report, Optional.empty()));
    }

    /** Publish a newer world and its frame so proposals check that physical revision. */
    public Status publishWorld(Revision world, Revision frame) {
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                var source = RgnRevision.allocate(call);
                var reference = RgnRevision.allocate(call);
                GroundWire.write(source, world);
                GroundWire.write(reference, frame);
                return NativeStatus.decode(
                    RgnNative.rgnSteeringPublishWorld(access.handle(), source, reference));
            }
        }
    }

    @Override
    public void close() {
        plan.close();
    }

    public static Preparation prepare(Request request, Host host) {
        return prepare(request, host, null);
    }

    public static Preparation prepare(Request request, Host host, Boundary boundary) {
        return prepare(request, host, boundary, null);
    }

    public static Preparation prepareRecipe(
        SteeringRecipe recipe, Request request, Host host, Boundary boundary) {
        return prepare(request, host, boundary, Objects.requireNonNull(recipe));
    }

    private static Preparation prepare(
        Request request, Host host, Boundary boundary, SteeringRecipe recipe) {
        Objects.requireNonNull(request);
        requireRecipeComposition(
            recipe, request.composition(), request.selection(), request.guards());
        Objects.requireNonNull(host);
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, request.limits(), recipe != null);
            try {
                var input = writeRequest(wire, request);
                boolean conditional = request.selection() != null;
                var intent = writeIntent(wire, request.composition(), request.selection(),
                    request.guards(), request.limits().work());
                boolean guarded = request.guards() != null;
                var spring = request.spring();
                boolean extended =
                    recipe != null || conditional || guarded || boundary != null || spring != null;
                var springRequest = spring == null || recipe != null
                    ? MemorySegment.NULL
                    : wire.springRequest(spring,
                          request.composition() == null ? MemorySegment.NULL : intent,
                          conditional ? intent : MemorySegment.NULL,
                          guarded ? intent : MemorySegment.NULL);
                var selected =
                    extended ? RgnSteeringSelectedPhaseReport.allocate(wire) : MemorySegment.NULL;
                var output = extended ? RgnSteeringSelectedPhaseReport.phase(selected)
                                      : RgnSteeringPhaseReport.allocate(wire);
                var callbacks = new HostCallbacks();
                var nativeHost = host(arena, wire, host, callbacks);
                var nativeBoundary = boundary == null ? MemorySegment.NULL
                                                      : boundary(arena, wire, boundary, callbacks);
                return openPrepared(wire, callbacks, output, selected, request.limits(), null,
                    (call, lifetime, ignored, handle, planReport) -> {
                        int result;
                        if (recipe != null) {
                            result = RgnNative.rgnSteeringRecipePreparePhase(
                                NativeSteeringRecipe.handle(recipe), input, intent,
                                spring == null ? MemorySegment.NULL : wire.springSettings(spring),
                                nativeHost, nativeBoundary, handle, selected);
                        } else if (spring != null) {
                            result = RgnNative.rgnSteeringPreparePhaseWithSpring(
                                input, springRequest, nativeHost, nativeBoundary, handle, selected);
                        } else if (guarded) {
                            result = RgnNative.rgnSteeringPrepareGuardPhase(
                                input, intent, nativeHost, nativeBoundary, handle, selected);
                        } else if (boundary != null) {
                            result = RgnNative.rgnSteeringPrepareRetainedPhase(input,
                                conditional ? MemorySegment.NULL : intent,
                                conditional ? intent : MemorySegment.NULL, nativeHost,
                                nativeBoundary, handle, selected);
                        } else {
                            result = conditional ? RgnNative.rgnSteeringPrepareSelectedPhase(
                                                       input, intent, nativeHost, handle, selected)
                                                 : RgnNative.rgnSteeringPreparePhase(
                                                       input, intent, nativeHost, handle, output);
                        }
                        return result;
                    });
            } catch (SteeringWire.Failure failure) {
                return new Preparation(
                    new Diagnostics(failure.status, Optional.empty(), 0, 0, 0), Optional.empty());
            }
        }
    }

    private static Preparation openPrepared(SteeringWire wire, HostCallbacks callbacks,
        MemorySegment output, MemorySegment selected, Limits legacyLimits,
        ProfileLimits profileLimits, NativePlan.Opener opener) {
        NavigationPlan plan;
        try {
            plan = NativePlan.open(false, callbacks, (call, lifetime, ignored, handle, report) -> {
                int status = opener.open(call, lifetime, ignored, handle, report);
                RgnPlanReport.status(report, status);
                RgnPlanReport.work(report, RgnSteeringPhaseReport.work(output));
                return status;
            });
        } catch (PlanningException refused) {
            if (refused.getCause() != null) {
                throw refused;
            }
            return new Preparation(
                readDiagnostics(refused.report().status(), output, selected, wire.used()),
                Optional.empty());
        }
        try {
            var result = PlanAccess.adoptExecution(plan, RgnSteeringPhaseReport.execution(output));
            return new Preparation(readDiagnostics(Status.READY, output, selected, wire.used()),
                Optional.of(profileLimits == null
                        ? new SteeringPhase(plan, result, legacyLimits)
                        : new SteeringPhase(plan, result, profileLimits)));
        } catch (RuntimeException | Error failure) {
            plan.close();
            throw failure;
        }
    }

    static Preparation prepareProfile(
        MemorySegment profile, ProfileRequest request, Host host, Boundary boundary) {
        return prepareProfile(profile, request, host, boundary, null);
    }

    static Preparation prepareProfile(MemorySegment profile, ProfileRequest request, Host host,
        Boundary boundary, SteeringRecipe recipe) {
        Objects.requireNonNull(request);
        requireRecipeComposition(
            recipe, request.composition(), request.selection(), request.guards());
        Objects.requireNonNull(host);
        var limits = request.limits();
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(
                arena, limits.maximumWireBytes(), limits.maximumKeyBytes(), recipe != null);
            try {
                var input = RgnProfileSteeringPhaseInput.allocate(wire);
                GroundWire.write(
                    RgnProfileSteeringPhaseInput.world(input), request.world().source());
                GroundWire.write(
                    RgnProfileSteeringPhaseInput.frame(input), request.world().frame());
                GroundWire.write(
                    RgnProfileSteeringPhaseInput.execution(input), request.execution());
                GroundWire.write(
                    RgnProfileSteeringPhaseInput.gravity(input), request.world().gravity());
                ExecutionWire.write(
                    RgnProfileSteeringPhaseInput.observed(input), request.observed());
                wire.writeKey(RgnProfileSteeringPhaseInput.movement(input), request.movement(),
                    true, limits.maximumMovementKeyBytes());
                RgnProfileSteeringPhaseInput.duration(input, request.duration());
                RgnProfileSteeringPhaseInput.work(input, limits.work());
                RgnProfileSteeringPhaseInput.maximumKeyBytes(input, limits.maximumKeyBytes());
                RgnProfileSteeringPhaseInput.maximumMovementKeyBytes(
                    input, limits.maximumMovementKeyBytes());
                RgnProfileSteeringPhaseInput.maximumConversionBytes(
                    input, limits.maximumConversionBytes());
                var intent = writeIntent(wire, request.composition(), request.selection(),
                    request.guards(), limits.work());
                var selected = RgnSteeringSelectedPhaseReport.allocate(wire);
                var callbacks = new HostCallbacks();
                var nativeHost = host(arena, wire, host, callbacks);
                var nativeBoundary = boundary == null ? MemorySegment.NULL
                                                      : boundary(arena, wire, boundary, callbacks);
                var avoidance = writeLocalAvoidance(wire, request.avoidance());
                var pose = request.pose() == null ? MemorySegment.NULL
                                                  : RgnSnapshotPoseHost.allocate(wire);
                return openPrepared(wire, callbacks, RgnSteeringSelectedPhaseReport.phase(selected),
                    selected, null, limits, (call, lifetime, ignored, handle, report) -> {
                        if (request.pose() != null)
                            OrientedFollowing.writeSnapshotPose(
                                pose, lifetime, callbacks, request.pose());
                        if (recipe != null)
                            return RgnNative.rgnNavigationProfilePrepareSteeringRecipePhase(
                                NativeSteeringRecipe.handle(recipe), profile, input, intent,
                                nativeHost, pose, avoidance, nativeBoundary, handle, selected);
                        return RgnNative.rgnNavigationProfilePrepareSteeringPhase(profile, input,
                            request.composition() != null ? intent : MemorySegment.NULL,
                            request.selection() != null ? intent : MemorySegment.NULL,
                            request.guards() != null ? intent : MemorySegment.NULL, nativeHost,
                            pose, avoidance, nativeBoundary, handle, selected);
                    });
            } catch (SteeringWire.Failure failure) {
                return new Preparation(
                    new Diagnostics(failure.status, Optional.empty(), 0, 0, 0), Optional.empty());
            }
        }
    }

    private static MemorySegment writeLocalAvoidance(SteeringWire wire, LocalAvoidance input) {
        if (input == null)
            return MemorySegment.NULL;
        var output = RgnAvoidanceAttempt.allocate(wire);
        RgnAvoidanceAttempt.snapshot(output, NativeAvoidanceSnapshot.handle(input.snapshot()));
        RgnAvoidanceAttempt.selfIndex(output, input.selfIndex());
        RgnAvoidanceAttempt.selfHullCoversPhase(output, input.selfHullCoversPhase() ? 1 : 0);
        if (input.velocityPlane() != null) {
            var plane = RgnAvoidanceVelocityPlane.allocate(wire);
            var value = input.velocityPlane();
            GroundWire.write(RgnAvoidanceVelocityPlane.normal(plane), value.normal());
            RgnAvoidanceVelocityPlane.offset(plane, value.offset());
            RgnAvoidanceVelocityPlane.maximumResidual(plane, value.maximumResidual());
            RgnAvoidanceAttempt.velocityPlane(output, plane);
        }
        return output;
    }

    private static MemorySegment writeRequest(SteeringWire wire, Request request) {
        var output = RgnSteeringPhaseInput.allocate(wire);
        var observed = request.observed();
        var world = request.world();
        wire.writeInput(RgnSteeringPhaseInput.steering(output),
            new Input(observed.state(), request.configuration(),
                new Epoch(world.frame(), observed.time()), request.duration(), request.steering(),
                request.limits()));
        GroundWire.write(RgnSteeringPhaseInput.world(output), world.source());
        GroundWire.write(RgnSteeringPhaseInput.frame(output), world.frame());
        GroundWire.write(RgnSteeringPhaseInput.execution(output), request.execution());
        GroundWire.write(RgnSteeringPhaseInput.observedSource(output), observed.source());
        observed.owner().ifPresent(
            owner -> GroundWire.write(RgnSteeringPhaseInput.observedOwner(output), owner));
        GroundWire.write(RgnSteeringPhaseInput.gravity(output), world.gravity());
        RgnSteeringPhaseInput.body(output, request.body());
        RgnSteeringPhaseInput.observedBody(output, observed.body());
        RgnSteeringPhaseInput.observationVersion(output, observed.version());
        var physical = request.physical();
        RgnSteeringPhaseInput.positionError(output, physical.positionError());
        RgnSteeringPhaseInput.velocityError(output, physical.velocityError());
        RgnSteeringPhaseInput.timeError(output, physical.timeError());
        RgnSteeringPhaseInput.maximumStep(output, physical.maximumStep());
        RgnSteeringPhaseInput.checkBytes(output, physical.checkBytes());
        RgnSteeringPhaseInput.samplingBytes(output, physical.samplingBytes());
        RgnSteeringPhaseInput.maximumModelBytes(output, physical.maximumModelBytes());
        var model = writeModel(wire, request.model(), request.limits().work());
        if (model.count() == 0) {
            RgnSteeringPhaseInput.model(output, model.movement());
            RgnSteeringPhaseInput.maximumControlAcceleration(output, model.acceleration());
        } else {
            RgnSteeringPhaseInput.sampledModel(output, model.movement());
            RgnSteeringPhaseInput.sampledSteps(output, model.steps());
            RgnSteeringPhaseInput.sampledStepCount(output, model.count());
        }
        return output;
    }

    private record ModelWire(
        MemorySegment movement, MemorySegment acceleration, MemorySegment steps, int count) {}

    private static ModelWire writeModel(SteeringWire wire, Model input, long work) {
        return switch (input) {
            case CubicModel model -> {
                var movement = RgnMove.allocate(wire);
                GroundWire.write(movement, model.move());
                yield new ModelWire(movement,
                    wire.optionalScalar(model.maximumControlAcceleration()), MemorySegment.NULL, 0);
            }
            case SampledModel model -> writeSampledModel(wire, model.move(), work);
        };
    }

    // N caller-owned ticks are copied in O(N) time and bounded arena bytes.
    // Native conversion and retained trace storage have a separate byte limit.
    private static ModelWire writeSampledModel(SteeringWire wire, SampledMovement model, long work) {
        int count = model.steps().size();
        if (count == 0) {
            throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
        }
        if (count > work) {
            throw new SteeringWire.Failure(Status.WORK_LIMIT, Steering.Issue.NONE);
        }
        var movement = RgnSampledMove.allocate(wire);
        GroundWire.write(movement, model, 0, count);
        var steps = RgnSampledStep.allocateArray(count, wire);
        int index = 0;
        for (var step : model.steps()) {
            if (index >= count) {
                throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
            }
            GroundWire.write(RgnSampledStep.asSlice(steps, index++), step);
        }
        if (index != count) {
            throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
        }
        return new ModelWire(movement, MemorySegment.NULL, steps, count);
    }

    private static MemorySegment host(
        Arena arena, SteeringWire wire, Host host, HostCallbacks callbacks) {
        var output = RgnSteeringPhaseHost.allocate(wire);
        RgnSteeringPhaseHost.resolve(
            output, RgnResolveSteeringPhase.allocate((user, input, endpoint, available, work) -> {
                try {
                    var result = host.resolve(readLocomotion(input), available);
                    if (result.status() == Status.READY) {
                        GroundWire.write(endpoint.reinterpret(RgnState.sizeof()), result.state());
                    }
                    return CallbackStatus.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, arena));
        RgnSteeringPhaseHost.validate(output,
            validator(arena, callbacks, host::validate, token -> new Trajectory(token, wire)));
        return output;
    }

    private static MemorySegment boundary(
        Arena arena, SteeringWire wire, Boundary boundary, HostCallbacks callbacks) {
        var output = RgnSteeringBoundary.allocate(wire);
        GroundWire.write(RgnSteeringBoundary.permit(output), boundary.permit());
        RgnSteeringBoundary.validate(output,
            RgnValidateSteeringBoundary
                .allocate((user, input, phase, token, permit, available, work) -> {
                    try {
                        var trajectory = new Trajectory(token, wire);
                        try {
                            var proof = boundary.validator().validate(
                                GroundWire.revision(permit.reinterpret(RgnRevision.sizeof())),
                                readLocomotion(input),
                                GroundWire.phase(phase.reinterpret(RgnPhase.sizeof())), trajectory,
                                available);
                            return CallbackStatus.outcome(
                                proof.status(), proof.work(), available, work);
                        } finally {
                            trajectory.active = false;
                        }
                    } catch (Throwable failure) {
                        return callbacks.failed(failure);
                    }
                }, arena));
        return output;
    }

    static MemorySegment retainedValidator(
        Arena arena, SegmentAllocator scratch, HostCallbacks callbacks, Validator validate) {
        // Synchronous validation reuses two fixed buffers in O(1) retained
        // space. Each callback gets a fresh borrow that expires on return.
        var reference = RgnReferenceSample.allocate(scratch);
        var bounds = RgnBounds.allocate(scratch);
        return validator(
            arena, callbacks, validate, token -> new Trajectory(token, reference, bounds));
    }

    @FunctionalInterface
    interface Validator {
        Proof validate(
            Locomotion input, MovementPhase phase, Trajectory trajectory, long available);
    }

    private static MemorySegment validator(
        Arena arena, HostCallbacks callbacks, Validator validate, LongFunction<Trajectory> borrow) {
        return RgnValidateSteeringPhase
            .allocate((user, input, phase, token, proof, available, work) -> {
                try {
                    var trajectory = borrow.apply(token);
                    try {
                        var result = validate.validate(readLocomotion(input),
                            GroundWire.phase(phase.reinterpret(RgnPhase.sizeof())), trajectory,
                            available);
                        if (result.status() == Status.READY) {
                            var record = proof.reinterpret(RgnSteeringPhaseProof.sizeof());
                            GroundWire.write(RgnSteeringPhaseProof.source(record), result.source());
                            RgnSteeringPhaseProof.coverage(record, switch (result.coverage()) {
                                case ENDPOINTS -> RgnNative.rgnSteeringEndpointsOnly();
                                case WHOLE_MOVEMENT -> RgnNative.rgnSteeringWholeMovement();
                            });
                        }
                        return CallbackStatus.outcome(
                            result.status(), result.work(), available, work);
                    } finally {
                        trajectory.active = false;
                    }
                } catch (SteeringWire.Failure failure) {
                    return NativeStatus.encode(failure.status);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, arena);
    }

    static Locomotion readLocomotion(MemorySegment input) {
        var value = input.reinterpret(RgnSteeringLocomotion.sizeof());
        var facing = RgnSteeringLocomotion.facing(value);
        var cap = RgnSteeringLocomotion.terminalSpeedLimit(value);
        return new Locomotion(ExecutionWire.observation(RgnSteeringLocomotion.observed(value)),
            GroundWire.revision(RgnSteeringLocomotion.frame(value)),
            facing.equals(MemorySegment.NULL) ? Optional.empty() : Optional.of(readFacing(facing)),
            vector(RgnSteeringLocomotion.velocity(value)),
            vector(RgnSteeringLocomotion.angularVelocity(value)),
            cap.equals(MemorySegment.NULL)
                ? OptionalDouble.empty()
                : OptionalDouble.of(cap.reinterpret(JAVA_DOUBLE.byteSize()).get(JAVA_DOUBLE, 0)),
            RgnSteeringLocomotion.duration(value), RgnSteeringLocomotion.maximumSpeed(value),
            RgnSteeringLocomotion.maximumAcceleration(value),
            RgnSteeringLocomotion.maximumAngularSpeed(value),
            RgnSteeringLocomotion.maximumAngularAcceleration(value));
    }

    private static FacingObservation readFacing(MemorySegment value) {
        var facing = value.reinterpret(RgnSteeringFacingObservation.sizeof());
        return new FacingObservation(GroundWire.point(RgnSteeringFacingObservation.forward(facing)),
            GroundWire.point(RgnSteeringFacingObservation.angularVelocity(facing)),
            SteeringWire.readEpoch(RgnSteeringFacingObservation.epoch(facing)),
            vector(RgnSteeringFacingObservation.upHint(facing)).orElse(null));
    }

    private static Optional<Vec3> vector(MemorySegment value) {
        return value.equals(MemorySegment.NULL)
            ? Optional.empty()
            : Optional.of(GroundWire.point(value.reinterpret(RgnVec3.sizeof())));
    }

    private static Diagnostics readDiagnostics(
        Status status, MemorySegment output, MemorySegment selected, long wireBytes) {
        var preferenceStatus = NativeStatus.decode(RgnSteeringPhaseReport.preferenceStatus(output));
        var nativePreference = RgnSteeringPhaseReport.preference(output);
        var preference = preferenceStatus == Status.ABSENT
            ? Optional.<ExtendedReport>empty()
            : Optional.of(SteeringWire.readExtended(preferenceStatus, nativePreference, wireBytes));
        var branch = selected.equals(MemorySegment.NULL)
                || RgnSteeringSelectedPhaseReport.hasBranch(selected) == 0
            ? OptionalLong.empty()
            : OptionalLong.of(RgnSteeringSelectedPhaseReport.branch(selected));
        return new Diagnostics(status, preference, RgnSteeringPhaseReport.work(output),
            RgnSteeringPhaseReport.preparationWork(output),
            RgnSteeringPhaseReport.preparationPeakBytes(output), branch);
    }
}
