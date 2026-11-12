// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.function.LongFunction;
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
import rgn.internal.ffm.RgnSteeringPhaseIntent;
import rgn.internal.ffm.RgnSteeringPhaseProof;
import rgn.internal.ffm.RgnSteeringPhaseReport;
import rgn.internal.ffm.RgnSteeringResponseSettings;
import rgn.internal.ffm.RgnSteeringSelectedPhaseReport;
import rgn.internal.ffm.RgnValidateSteeringBoundary;
import rgn.internal.ffm.RgnValidateSteeringPhase;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.runtime.navigation.NativeExecution;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.navigation.PlanAccess;
import rgn.internal.runtime.steering.NativeSteeringRegistry;
import rgn.internal.runtime.steering.NativeSteeringRegistry.Borrow;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.Selection;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.motion.steering.SteeringRegistry.RegistryException;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringPhase.Acquired;
import rgn.motion.steering.SteeringPhase.Intent;
import rgn.motion.steering.SteeringPhase.ResponseSettings;
import rgn.movement.MovementPhase;
import rgn.movement.SampledMovement;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.MovementExecution.Reference;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

/** Sole native-backed physical phase; public contracts expose no handles or arenas. */
public final class NativeSteeringPhase implements SteeringPhase {
    private static void requireRecipeComposition(SteeringRecipe recipe,
                                                 ExtendedComposition composition,
                                                 Selection selection,
                                                 SteeringGuard.Selection guards) {
        if (recipe == null)
            return;
        if (composition == null || selection != null || guards != null)
            throw new IllegalArgumentException("A recipe requires direct composition observations");
    }

    private static MemorySegment writeIntent(SteeringWire wire, ExtendedComposition composition,
                                             Selection selection, SteeringGuard.Selection guards,
                                             long work) {
        if (guards != null) {
            return wire.guardSelection(guards, work);
        }
        return selection == null ? wire.extendedComposition(composition)
                                 : wire.selection(selection);
    }

    // O(1) adapter/fixed descriptor per call. Selected payload encoding is bounded
    // separately by SteeringWire; no programme inspection or inactive-branch scan.
    // VM/upcall stub allocation and native selection/physics are excluded.
    private static SteeringProgramWire acquisition(Arena arena, SteeringWire wire, Intent intent) {
        return intent instanceof Acquired acquired
            ? SteeringProgramWire.open(arena, wire, acquired.source())
            : null;
    }
    private static int acquiredStatus(int status, SteeringProgramWire acquisition,
                                      HostCallbacks callbacks, Borrow registry) {
        if (acquisition != null)
            acquisition.callbackFailure().ifPresent(callbacks::failed);
        if (registry != null && registry.callbackFailure() != null)
            callbacks.failed(registry.callbackFailure());
        return status;
    }
    private static Borrow borrowRegistry(Optional<SteeringRegistry> selection) {
        if (selection.isEmpty())
            return null;
        var access = NativeSteeringRegistry.borrow(selection.orElseThrow());
        access.clearFailure();
        return access;
    }
    // O(1) descriptor over this call's encoded data, no retained registry or
    // copied algorithm. Wire payload/stub allocation, VM and native work are separate.
    private static MemorySegment registeredIntent(SteeringWire wire, Borrow registry,
                                                  MemorySegment recipe, MemorySegment program,
                                                  Intent intent, MemorySegment encoded,
                                                  MemorySegment responses) {
        var output = RgnSteeringPhaseIntent.allocate(wire);
        RgnSteeringPhaseIntent.registry(output, registry.handle());
        RgnSteeringPhaseIntent.recipe(output, recipe);
        RgnSteeringPhaseIntent.program(output, program);
        if (intent instanceof Acquired)
            RgnSteeringPhaseIntent.source(output, encoded);
        else if (intent.composition() != null)
            RgnSteeringPhaseIntent.composition(output, encoded);
        else if (intent.selection() != null)
            RgnSteeringPhaseIntent.selection(output, encoded);
        else
            RgnSteeringPhaseIntent.guards(output, encoded);
        RgnSteeringPhaseIntent.responses(output, responses);
        return output;
    }
    private static MemorySegment responses(SteeringWire wire, ResponseSettings input) {
        if (input == null)
            return MemorySegment.NULL;
        var output = RgnSteeringResponseSettings.allocate(wire);
        if (input.spring() != null)
            RgnSteeringResponseSettings.spring(output, wire.springSettings(input.spring()));
        input.planeResponseTime().ifPresent(value -> {
            var scalar = wire.allocate(JAVA_DOUBLE);
            scalar.set(JAVA_DOUBLE, 0, value);
            RgnSteeringResponseSettings.planeResponseTime(output, scalar);
        });
        input.rendezvousResponseTime().ifPresent(value -> {
            var scalar = wire.allocate(JAVA_DOUBLE);
            scalar.set(JAVA_DOUBLE, 0, value);
            RgnSteeringResponseSettings.rendezvousResponseTime(output, scalar);
        });
        return output;
    }

    private static final class NativeTrajectory implements Trajectory {
        private final long token;
        private final Thread owner = Thread.currentThread();
        private final MemorySegment reference;
        private final MemorySegment bounds;
        private boolean active = true;

        private NativeTrajectory(long token, SteeringWire wire) {
            this(token, RgnReferenceSample.allocate(wire), RgnBounds.allocate(wire));
        }

        private NativeTrajectory(long token, MemorySegment reference, MemorySegment bounds) {
            this.token = token;
            this.reference = reference;
            this.bounds = bounds;
        }

        public Query<Reference> sample(double time) {
            requireActive();
            var status =
                NativeStatus.decode(RgnNative.rgnSteeringTrajectorySample(token, time, reference));
            return new Query<>(status, status == Status.READY
                                           ? Optional.of(ExecutionWire.reference(reference))
                                           : Optional.empty());
        }

        public Query<Bounds> bounds(double begin, double end) {
            requireActive();
            var status = NativeStatus.decode(
                RgnNative.rgnSteeringTrajectoryBounds(token, begin, end, bounds));
            return new Query<>(
                status, status == Status.READY
                            ? Optional.of(new Bounds(GeometryWire.point(RgnBounds.minimum(bounds)),
                                                     GeometryWire.point(RgnBounds.maximum(bounds))))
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

    private NativeSteeringPhase(NavigationPlan plan, MovementExecution execution, Limits limits) {
        this.plan = plan;
        this.execution = execution;
        this.limits = limits;
        this.profileLimits = null;
    }

    private NativeSteeringPhase(NavigationPlan plan, MovementExecution execution,
                                ProfileLimits limits) {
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
    public Continuation continuePhase(Frontier expected, NextPhase next, Host host,
                                      Boundary boundary) {
        return continuePhase(expected, next, null, host, boundary);
    }

    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host) {
        return continueProfilePhase(expected, next, host, null);
    }

    /** Continue with a selected key and a fresh population, without a new work grant. */
    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host,
                                             Boundary boundary) {
        return continuePhase(expected, null, Objects.requireNonNull(next), host, boundary);
    }

    /** Direct recipe observations; the retained configuration and remaining grant apply. */
    public Continuation continuePhase(SteeringRecipe recipe, Frontier expected, NextPhase next,
                                      Host host) {
        return continuePhase(recipe, expected, next, host, null);
    }

    public Continuation continuePhase(SteeringRecipe recipe, Frontier expected, NextPhase next,
                                      Host host, Boundary boundary) {
        return continuePhase(expected, Objects.requireNonNull(next), null, host, boundary,
                             Objects.requireNonNull(recipe));
    }

    public Continuation continueProfilePhase(SteeringRecipe recipe, Frontier expected,
                                             ProfileNextPhase next, Host host) {
        return continueProfilePhase(recipe, expected, next, host, null);
    }

    public Continuation continueProfilePhase(SteeringRecipe recipe, Frontier expected,
                                             ProfileNextPhase next, Host host, Boundary boundary) {
        return continuePhase(expected, null, Objects.requireNonNull(next), host, boundary,
                             Objects.requireNonNull(recipe));
    }

    private Continuation continuePhase(Frontier expected, NextPhase next, ProfileNextPhase profile,
                                       Host host, Boundary boundary) {
        return continuePhase(expected, next, profile, host, boundary, null);
    }

    private Continuation continuePhase(Frontier expected, NextPhase next, ProfileNextPhase profile,
                                       Host host, Boundary boundary, SteeringRecipe recipe) {
        Objects.requireNonNull(expected);
        if (profile == null && next != null)
            requireRecipeComposition(recipe, next.composition(), next.selection(), next.guards());
        else if (profile != null)
            requireRecipeComposition(recipe, profile.composition(), profile.selection(),
                                     profile.guards());
        if (profile == null)
            Objects.requireNonNull(next);
        Objects.requireNonNull(host);
        var previous = execution.report();
        try (var registry = borrowRegistry(profile == null ? next.registry() : profile.registry());
             var recipeAccess = NativeSteeringRecipe.borrowOptional(recipe);
             var access = PlanAccess.borrow(plan)) {
            try (var arena = Arena.ofConfined()) {
                var query = readFrontier(access, arena);
                if (query.status() != Status.READY) {
                    return continuationRefused(query.status(), previous);
                }
                var frontier = query.value().orElseThrow();
                if (!frontier.observation().equals(expected.observation()) ||
                    !frontier.frame().equals(expected.frame())) {
                    return continuationRefused(Status.STALE, previous);
                }
                if (frontier.remainingWork() == 0) {
                    return continuationRefused(Status.WORK_LIMIT, previous);
                }
                if ((profile != null) != (profileLimits != null))
                    return continuationRefused(Status.UNSUPPORTED, previous);
                var wire =
                    profileLimits == null
                        ? new SteeringWire(arena, limits,
                                           recipe != null || next.intent() instanceof Acquired)
                        : new SteeringWire(arena, profileLimits.maximumWireBytes(),
                                           profileLimits.maximumKeyBytes(), true);
                MemorySegment input;
                if (profile != null) {
                    input = RgnProfileSteeringNextPhase.allocate(wire);
                    GeometryWire.write(RgnProfileSteeringNextPhase.frame(input), frontier.frame());
                    GeometryWire.write(RgnProfileSteeringNextPhase.execution(input),
                                       frontier.observation().owner().orElseThrow());
                    RgnProfileSteeringNextPhase.observationVersion(
                        input, frontier.observation().version());
                    RgnProfileSteeringNextPhase.duration(input, profile.duration());
                    wire.writeKey(RgnProfileSteeringNextPhase.movement(input), profile.movement(),
                                  true, profileLimits.maximumMovementKeyBytes());
                } else {
                    input = RgnSteeringNextPhase.allocate(wire);
                    GeometryWire.write(RgnSteeringNextPhase.frame(input), frontier.frame());
                    GeometryWire.write(RgnSteeringNextPhase.execution(input),
                                       frontier.observation().owner().orElseThrow());
                    RgnSteeringNextPhase.observationVersion(input,
                                                            frontier.observation().version());
                    RgnSteeringNextPhase.duration(input, next.duration());
                    var model = writeModel(wire, next.model(), frontier.remainingWork());
                    if (model.count() == 0) {
                        RgnSteeringNextPhase.model(input, model.movement());
                        RgnSteeringNextPhase.maximumControlAcceleration(input,
                                                                        model.acceleration());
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
                var acquired =
                    acquisition(arena, wire, profile == null ? next.intent() : profile.intent());
                var intent = acquired != null ? acquired.descriptor()
                                              : writeIntent(wire, composition, selection, guards,
                                                            frontier.remainingWork());
                var callbacks = access.callbacks();
                var nativeHost = host(arena, wire, host, callbacks);
                var nativeBoundary = boundary == null ? MemorySegment.NULL
                                                      : boundary(arena, wire, boundary, callbacks);
                var command = RgnExecutionCommand.allocate(wire);
                var permit = RgnRevision.allocate(wire);
                var selected = RgnSteeringSelectedPhaseReport.allocate(wire);
                var output = RgnSteeringSelectedPhaseReport.phase(selected);
                int code;
                if (registry != null) {
                    var registered = registeredIntent(
                        wire, registry,
                        recipeAccess == null ? MemorySegment.NULL : recipeAccess.handle(),
                        MemorySegment.NULL, profile == null ? next.intent() : profile.intent(),
                        intent, MemorySegment.NULL);
                    code = profile != null ? RgnNative.rgnSteeringContinueRegisteredProfilePhase(
                                                 access.handle(), input, registered, nativeHost,
                                                 writeLocalAvoidance(wire, profile.avoidance()),
                                                 nativeBoundary, command, permit, selected)
                                           : RgnNative.rgnSteeringContinueRegisteredPhase(
                                                 access.handle(), input, registered, nativeHost,
                                                 nativeBoundary, command, permit, selected);
                } else if (acquired != null) {
                    code = profile != null ? RgnNative.rgnSteeringProgramContinueSourceProfilePhase(
                                                 access.handle(), input, intent, nativeHost,
                                                 writeLocalAvoidance(wire, profile.avoidance()),
                                                 nativeBoundary, command, permit, selected)
                                           : RgnNative.rgnSteeringProgramContinueSourcePhase(
                                                 access.handle(), input, intent, nativeHost,
                                                 nativeBoundary, command, permit, selected);
                } else if (recipe != null) {
                    code = profile != null
                               ? RgnNative.rgnSteeringRecipeContinueProfilePhase(
                                     recipeAccess.handle(), access.handle(), input, intent,
                                     nativeHost, writeLocalAvoidance(wire, profile.avoidance()),
                                     nativeBoundary, command, permit, selected)
                               : RgnNative.rgnSteeringRecipeContinuePhase(
                                     recipeAccess.handle(), access.handle(), input, intent,
                                     nativeHost, nativeBoundary, command, permit, selected);
                } else if (profile != null) {
                    code = RgnNative.rgnSteeringContinueProfilePhase(
                        access.handle(), input, composition != null ? intent : MemorySegment.NULL,
                        selection != null ? intent : MemorySegment.NULL,
                        guards != null ? intent : MemorySegment.NULL, nativeHost,
                        writeLocalAvoidance(wire, profile.avoidance()), nativeBoundary, command,
                        permit, selected);
                } else if (guards != null) {
                    code = RgnNative.rgnSteeringContinueGuardPhase(access.handle(), input, intent,
                                                                   nativeHost, nativeBoundary,
                                                                   command, permit, selected);
                } else {
                    code = RgnNative.rgnSteeringContinuePhase(
                        access.handle(), input, conditional ? MemorySegment.NULL : intent,
                        conditional ? intent : MemorySegment.NULL, nativeHost, nativeBoundary,
                        command, permit, selected);
                }
                var status =
                    NativeStatus.decode(acquiredStatus(code, acquired, callbacks, registry));
                var report = RgnSteeringPhaseReport.hasExecution(output) != 0
                                 ? NativeExecution.readNativeReport(
                                       execution, RgnSteeringPhaseReport.execution(output))
                                 : previous;
                if (access.callbackFailure() != null) {
                    throw new ExecutionException(Status.CALLBACK_FAILURE, access.callbackFailure());
                }
                var issued =
                    RgnExecutionCommand.sequence(command) == 0
                        ? Optional.<Command>empty()
                        : Optional.of(ExecutionWire.command(command, Optional.empty(),
                                                            ExecutionWire.readRevision(permit)));
                return new Continuation(readDiagnostics(status, output, selected, wire.used()),
                                        new Proposal(report, issued));
            } catch (SteeringWire.Failure failure) {
                return continuationRefused(failure.status, previous);
            }
        } catch (RegistryException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return continuationRefused(Status.REENTRANT, previous);
        } catch (ExecutionException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return continuationRefused(Status.REENTRANT, previous);
        }
    }

    private Query<Frontier> readFrontier(PlanAccess.Borrow access, Arena arena) {
        var output = RgnSteeringFrontier.allocate(arena);
        var status =
            NativeStatus.decode(RgnNative.rgnSteeringReadFrontier(access.handle(), output));
        return new Query<>(
            status,
            status == Status.READY
                ? Optional.of(new Frontier(
                      ExecutionWire.observation(RgnSteeringFrontier.observed(output)),
                      ExecutionWire.readRevision(RgnSteeringFrontier.frame(output)).orElseThrow(),
                      RgnSteeringFrontier.remainingWork(output)))
                : Optional.empty());
    }

    private static Continuation continuationRefused(Status status,
                                                    MovementExecution.Report report) {
        return new Continuation(new Diagnostics(status, Optional.empty(), report.work(), 0, 0),
                                new Proposal(report, Optional.empty()));
    }

    /** Publish a newer world and its frame so proposals check that physical revision. */
    public Status publishWorld(Revision world, Revision frame) {
        try (var access = PlanAccess.borrow(plan)) {
            try (var call = Arena.ofConfined()) {
                var source = RgnRevision.allocate(call);
                var reference = RgnRevision.allocate(call);
                GeometryWire.write(source, world);
                GeometryWire.write(reference, frame);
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
        return prepare(request, host, boundary, null, null);
    }

    public static Preparation prepareProgram(SteeringProgram program, Request request, Host host,
                                             Boundary boundary) {
        return prepare(request, host, boundary, null, Objects.requireNonNull(program));
    }

    public static Preparation prepareRecipe(SteeringRecipe recipe, Request request, Host host,
                                            Boundary boundary) {
        return prepare(request, host, boundary, Objects.requireNonNull(recipe), null);
    }

    private static Preparation prepare(Request request, Host host, Boundary boundary,
                                       SteeringRecipe recipe, SteeringProgram program) {
        Objects.requireNonNull(request);
        if ((program != null) != (request.intent() instanceof Acquired))
            throw new IllegalArgumentException(
                "A standalone program requires an acquired intent and native program");
        if (program == null && request.responses() != null &&
            (request.responses().planeResponseTime().isPresent() ||
             request.responses().rendezvousResponseTime().isPresent()))
            throw new IllegalArgumentException(
                "Fixed response overrides require a program opening");
        requireRecipeComposition(recipe, request.composition(), request.selection(),
                                 request.guards());
        Objects.requireNonNull(host);
        try (var registry = borrowRegistry(request.registry());
             var recipeAccess = NativeSteeringRecipe.borrowOptional(recipe);
             var programAccess = program == null ? null : NativeSteeringProgram.borrow(program);
             var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, request.limits(), recipe != null || program != null);
            try {
                var input = writeRequest(wire, request);
                boolean conditional = request.selection() != null;
                var acquired = acquisition(arena, wire, request.intent());
                var intent = acquired != null
                                 ? acquired.descriptor()
                                 : writeIntent(wire, request.composition(), request.selection(),
                                               request.guards(), request.limits().work());
                boolean guarded = request.guards() != null;
                var spring = request.spring();
                boolean extended = registry != null || acquired != null || recipe != null ||
                                   conditional || guarded || boundary != null || spring != null;
                var fixedResponses = acquired == null && registry == null
                                         ? MemorySegment.NULL
                                         : responses(wire, request.responses());
                var springRequest =
                    registry != null || spring == null || recipe != null || acquired != null
                        ? MemorySegment.NULL
                        : wire.springRequest(
                              spring, request.composition() == null ? MemorySegment.NULL : intent,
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
                return openPrepared(
                    wire, callbacks, output, selected, request.limits(), null,
                    (call, lifetime, ignored, handle, planReport) -> {
                        int result;
                        if (registry != null) {
                            var registered = registeredIntent(
                                wire, registry,
                                recipeAccess == null ? MemorySegment.NULL : recipeAccess.handle(),
                                programAccess == null ? MemorySegment.NULL : programAccess.handle(),
                                request.intent(), intent, fixedResponses);
                            result = RgnNative.rgnSteeringPrepareRegisteredPhase(
                                input, registered, nativeHost, nativeBoundary, handle, selected);
                        } else if (acquired != null) {
                            result = RgnNative.rgnSteeringProgramPrepareSourcePhase(
                                programAccess.handle(), input, intent, fixedResponses, nativeHost,
                                nativeBoundary, handle, selected);
                        } else if (recipe != null) {
                            result = RgnNative.rgnSteeringRecipePreparePhase(
                                recipeAccess.handle(), input, intent,
                                spring == null ? MemorySegment.NULL : wire.springSettings(spring),
                                nativeHost, nativeBoundary, handle, selected);
                        } else if (spring != null) {
                            result = RgnNative.rgnSteeringPreparePhaseWithSpring(
                                input, springRequest, nativeHost, nativeBoundary, handle, selected);
                        } else if (guarded) {
                            result = RgnNative.rgnSteeringPrepareGuardPhase(
                                input, intent, nativeHost, nativeBoundary, handle, selected);
                        } else if (boundary != null) {
                            result = RgnNative.rgnSteeringPrepareRetainedPhase(
                                input, conditional ? MemorySegment.NULL : intent,
                                conditional ? intent : MemorySegment.NULL, nativeHost,
                                nativeBoundary, handle, selected);
                        } else {
                            result = conditional ? RgnNative.rgnSteeringPrepareSelectedPhase(
                                                       input, intent, nativeHost, handle, selected)
                                                 : RgnNative.rgnSteeringPreparePhase(
                                                       input, intent, nativeHost, handle, output);
                        }
                        return acquiredStatus(result, acquired, callbacks, registry);
                    });
            } catch (SteeringWire.Failure failure) {
                return new Preparation(new Diagnostics(failure.status, Optional.empty(), 0, 0, 0),
                                       Optional.empty());
            }
        } catch (RegistryException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return new Preparation(new Diagnostics(Status.REENTRANT, Optional.empty(), 0, 0, 0),
                                   Optional.empty());
        } catch (ExecutionException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return new Preparation(new Diagnostics(Status.REENTRANT, Optional.empty(), 0, 0, 0),
                                   Optional.empty());
        }
    }

    private static Preparation openPrepared(SteeringWire wire, HostCallbacks callbacks,
                                            MemorySegment output, MemorySegment selected,
                                            Limits legacyLimits, ProfileLimits profileLimits,
                                            NativePlan.Opener opener) {
        return openPrepared(wire, callbacks, output, selected, legacyLimits, profileLimits, null,
                            opener);
    }
    private static Preparation openPrepared(SteeringWire wire, HostCallbacks callbacks,
                                            MemorySegment output, MemorySegment selected,
                                            Limits legacyLimits, ProfileLimits profileLimits,
                                            Object modelRoots, NativePlan.Opener opener) {
        NavigationPlan plan;
        try {
            plan = NativePlan.open(
                false, modelRoots, callbacks, (call, lifetime, ignored, handle, report) -> {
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
            return new Preparation(
                readDiagnostics(Status.READY, output, selected, wire.used()),
                Optional.of(profileLimits == null
                                ? new NativeSteeringPhase(plan, result, legacyLimits)
                                : new NativeSteeringPhase(plan, result, profileLimits)));
        } catch (RuntimeException | Error failure) {
            plan.close();
            throw failure;
        }
    }

    public static Preparation prepareProfile(MemorySegment profile, ProfileRequest request,
                                             Host host, Boundary boundary, SteeringRecipe recipe,
                                             Object modelRoots) {
        Objects.requireNonNull(request);
        requireRecipeComposition(recipe, request.composition(), request.selection(),
                                 request.guards());
        Objects.requireNonNull(host);
        var limits = request.limits();
        try (var registry = borrowRegistry(request.registry());
             var recipeAccess = NativeSteeringRecipe.borrowOptional(recipe);
             var arena = Arena.ofConfined()) {
            var wire =
                new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes(), true);
            try {
                var input = RgnProfileSteeringPhaseInput.allocate(wire);
                GeometryWire.write(RgnProfileSteeringPhaseInput.world(input),
                                   request.world().source());
                GeometryWire.write(RgnProfileSteeringPhaseInput.frame(input),
                                   request.world().frame());
                GeometryWire.write(RgnProfileSteeringPhaseInput.execution(input),
                                   request.execution());
                GeometryWire.write(RgnProfileSteeringPhaseInput.gravity(input),
                                   request.world().gravity());
                ExecutionWire.write(RgnProfileSteeringPhaseInput.observed(input),
                                    request.observed());
                wire.writeKey(RgnProfileSteeringPhaseInput.movement(input), request.movement(),
                              true, limits.maximumMovementKeyBytes());
                RgnProfileSteeringPhaseInput.duration(input, request.duration());
                RgnProfileSteeringPhaseInput.work(input, limits.work());
                RgnProfileSteeringPhaseInput.maximumKeyBytes(input, limits.maximumKeyBytes());
                RgnProfileSteeringPhaseInput.maximumMovementKeyBytes(
                    input, limits.maximumMovementKeyBytes());
                RgnProfileSteeringPhaseInput.maximumConversionBytes(
                    input, limits.maximumConversionBytes());
                var acquired = acquisition(arena, wire, request.intent());
                var intent = acquired != null
                                 ? acquired.descriptor()
                                 : writeIntent(wire, request.composition(), request.selection(),
                                               request.guards(), limits.work());
                var selected = RgnSteeringSelectedPhaseReport.allocate(wire);
                var callbacks = new HostCallbacks();
                var nativeHost = host(arena, wire, host, callbacks);
                var nativeBoundary = boundary == null ? MemorySegment.NULL
                                                      : boundary(arena, wire, boundary, callbacks);
                var avoidance = writeLocalAvoidance(wire, request.avoidance());
                var pose = request.pose() == null ? MemorySegment.NULL
                                                  : RgnSnapshotPoseHost.allocate(wire);
                return openPrepared(
                    wire, callbacks, RgnSteeringSelectedPhaseReport.phase(selected), selected, null,
                    limits, modelRoots, (call, lifetime, ignored, handle, report) -> {
                        if (request.pose() != null)
                            OrientedFollowingWire.writeSnapshotPose(pose, lifetime, callbacks,
                                                                    request.pose());
                        if (registry != null) {
                            var registered = registeredIntent(
                                wire, registry,
                                recipeAccess == null ? MemorySegment.NULL : recipeAccess.handle(),
                                MemorySegment.NULL, request.intent(), intent, MemorySegment.NULL);
                            return acquiredStatus(
                                RgnNative.rgnNavigationProfilePrepareRegisteredSteeringPhase(
                                    profile, input, registered, nativeHost, pose, avoidance,
                                    nativeBoundary, handle, selected),
                                acquired, callbacks, registry);
                        }
                        if (acquired != null)
                            return acquiredStatus(
                                RgnNative.rgnNavigationProfilePrepareSteeringProgramSourcePhase(
                                    profile, input, intent, nativeHost, pose, avoidance,
                                    nativeBoundary, handle, selected),
                                acquired, callbacks, registry);
                        if (recipe != null)
                            return RgnNative.rgnNavigationProfilePrepareSteeringRecipePhase(
                                recipeAccess.handle(), profile, input, intent, nativeHost, pose,
                                avoidance, nativeBoundary, handle, selected);
                        return RgnNative.rgnNavigationProfilePrepareSteeringPhase(
                            profile, input,
                            request.composition() != null ? intent : MemorySegment.NULL,
                            request.selection() != null ? intent : MemorySegment.NULL,
                            request.guards() != null ? intent : MemorySegment.NULL, nativeHost,
                            pose, avoidance, nativeBoundary, handle, selected);
                    });
            } catch (SteeringWire.Failure failure) {
                return new Preparation(new Diagnostics(failure.status, Optional.empty(), 0, 0, 0),
                                       Optional.empty());
            }
        } catch (RegistryException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return new Preparation(new Diagnostics(Status.REENTRANT, Optional.empty(), 0, 0, 0),
                                   Optional.empty());
        } catch (ExecutionException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return new Preparation(new Diagnostics(Status.REENTRANT, Optional.empty(), 0, 0, 0),
                                   Optional.empty());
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
            GeometryWire.write(RgnAvoidanceVelocityPlane.normal(plane), value.normal());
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
                                  new Epoch(world.frame(), observed.time()), request.duration(),
                                  request.steering(), request.limits()));
        GeometryWire.write(RgnSteeringPhaseInput.world(output), world.source());
        GeometryWire.write(RgnSteeringPhaseInput.frame(output), world.frame());
        GeometryWire.write(RgnSteeringPhaseInput.execution(output), request.execution());
        GeometryWire.write(RgnSteeringPhaseInput.observedSource(output), observed.source());
        observed.owner().ifPresent(
            owner -> GeometryWire.write(RgnSteeringPhaseInput.observedOwner(output), owner));
        GeometryWire.write(RgnSteeringPhaseInput.gravity(output), world.gravity());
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

    private record ModelWire(MemorySegment movement, MemorySegment acceleration,
                             MemorySegment steps, int count) {}

    private static ModelWire writeModel(SteeringWire wire, Model input, long work) {
        return switch (input) {
            case CubicModel model -> {
                var movement = RgnMove.allocate(wire);
                MovementWire.write(movement, model.move());
                yield new ModelWire(movement,
                                    wire.optionalScalar(model.maximumControlAcceleration()),
                                    MemorySegment.NULL, 0);
            }
            case SampledModel model -> writeSampledModel(wire, model.move(), work);
        };
    }

    // N caller-owned ticks are copied in O(N) time and bounded arena bytes.
    // Native conversion and retained trace storage have a separate byte limit.
    private static ModelWire writeSampledModel(SteeringWire wire, SampledMovement model,
                                               long work) {
        int count = model.steps().size();
        if (count == 0) {
            throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
        }
        if (count > work) {
            throw new SteeringWire.Failure(Status.WORK_LIMIT, Steering.Issue.NONE);
        }
        var movement = RgnSampledMove.allocate(wire);
        MovementWire.write(movement, model, 0, count);
        var steps = RgnSampledStep.allocateArray(count, wire);
        int index = 0;
        for (var step : model.steps()) {
            if (index >= count) {
                throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
            }
            MovementWire.write(RgnSampledStep.asSlice(steps, index++), step);
        }
        if (index != count) {
            throw new SteeringWire.Failure(Status.INVALID, Steering.Issue.INVALID_INPUT);
        }
        return new ModelWire(movement, MemorySegment.NULL, steps, count);
    }

    private static MemorySegment host(Arena arena, SteeringWire wire, Host host,
                                      HostCallbacks callbacks) {
        var output = RgnSteeringPhaseHost.allocate(wire);
        RgnSteeringPhaseHost.resolve(
            output, RgnResolveSteeringPhase.allocate((user, input, endpoint, available, work) -> {
                try {
                    var result = host.resolve(readLocomotion(input), available);
                    if (result.status() == Status.READY) {
                        GeometryWire.write(endpoint.reinterpret(RgnState.sizeof()), result.state());
                    }
                    return CallbackStatus.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, arena));
        RgnSteeringPhaseHost.validate(output,
                                      validator(arena, callbacks, host::validate,
                                                token -> new NativeTrajectory(token, wire)));
        return output;
    }

    private static MemorySegment boundary(Arena arena, SteeringWire wire, Boundary boundary,
                                          HostCallbacks callbacks) {
        var output = RgnSteeringBoundary.allocate(wire);
        GeometryWire.write(RgnSteeringBoundary.permit(output), boundary.permit());
        RgnSteeringBoundary.validate(
            output,
            RgnValidateSteeringBoundary
                .allocate((user, input, phase, token, permit, available, work) -> {
                    try {
                        var trajectory = new NativeTrajectory(token, wire);
                        try {
                            var proof = boundary.validator().validate(
                                GeometryWire.revision(permit.reinterpret(RgnRevision.sizeof())),
                                readLocomotion(input),
                                MovementWire.phase(phase.reinterpret(RgnPhase.sizeof())),
                                trajectory, available);
                            return CallbackStatus.outcome(proof.status(), proof.work(), available,
                                                          work);
                        } finally {
                            trajectory.active = false;
                        }
                    } catch (Throwable failure) {
                        return callbacks.failed(failure);
                    }
                }, arena));
        return output;
    }

    public static MemorySegment retainedValidator(Arena arena, SegmentAllocator scratch,
                                                  HostCallbacks callbacks, Validator validate) {
        // Synchronous validation reuses two fixed buffers in O(1) retained
        // space. Each callback gets a fresh borrow that expires on return.
        var reference = RgnReferenceSample.allocate(scratch);
        var bounds = RgnBounds.allocate(scratch);
        return validator(arena, callbacks, validate,
                         token -> new NativeTrajectory(token, reference, bounds));
    }

    @FunctionalInterface
    public interface Validator {
        Proof validate(Locomotion input, MovementPhase phase, Trajectory trajectory,
                       long available);
    }

    private static MemorySegment validator(Arena arena, HostCallbacks callbacks, Validator validate,
                                           LongFunction<NativeTrajectory> borrow) {
        return RgnValidateSteeringPhase
            .allocate((user, input, phase, token, proof, available, work) -> {
                try {
                    var trajectory = borrow.apply(token);
                    try {
                        var result = validate.validate(
                            readLocomotion(input),
                            MovementWire.phase(phase.reinterpret(RgnPhase.sizeof())), trajectory,
                            available);
                        if (result.status() == Status.READY) {
                            var record = proof.reinterpret(RgnSteeringPhaseProof.sizeof());
                            GeometryWire.write(RgnSteeringPhaseProof.source(record),
                                               result.source());
                            RgnSteeringPhaseProof.coverage(record, switch (result.coverage()) {
                                case ENDPOINTS -> RgnNative.rgnSteeringEndpointsOnly();
                                case WHOLE_MOVEMENT -> RgnNative.rgnSteeringWholeMovement();
                            });
                        }
                        return CallbackStatus.outcome(result.status(), result.work(), available,
                                                      work);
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

    public static Locomotion readLocomotion(MemorySegment input) {
        var value = input.reinterpret(RgnSteeringLocomotion.sizeof());
        var facing = RgnSteeringLocomotion.facing(value);
        var cap = RgnSteeringLocomotion.terminalSpeedLimit(value);
        return new Locomotion(
            ExecutionWire.observation(RgnSteeringLocomotion.observed(value)),
            GeometryWire.revision(RgnSteeringLocomotion.frame(value)),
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
        return new FacingObservation(
            GeometryWire.point(RgnSteeringFacingObservation.forward(facing)),
            GeometryWire.point(RgnSteeringFacingObservation.angularVelocity(facing)),
            SteeringWire.readEpoch(RgnSteeringFacingObservation.epoch(facing)),
            vector(RgnSteeringFacingObservation.upHint(facing)).orElse(null));
    }

    private static Optional<Vec3> vector(MemorySegment value) {
        return value.equals(MemorySegment.NULL)
            ? Optional.empty()
            : Optional.of(GeometryWire.point(value.reinterpret(RgnVec3.sizeof())));
    }

    private static Diagnostics readDiagnostics(Status status, MemorySegment output,
                                               MemorySegment selected, long wireBytes) {
        var preferenceStatus = NativeStatus.decode(RgnSteeringPhaseReport.preferenceStatus(output));
        var nativePreference = RgnSteeringPhaseReport.preference(output);
        var preference = preferenceStatus == Status.ABSENT
                             ? Optional.<ExtendedReport>empty()
                             : Optional.of(SteeringWire.readExtended(preferenceStatus,
                                                                     nativePreference, wireBytes));
        var branch = selected.equals(MemorySegment.NULL) ||
                             RgnSteeringSelectedPhaseReport.hasBranch(selected) == 0
                         ? OptionalLong.empty()
                         : OptionalLong.of(RgnSteeringSelectedPhaseReport.branch(selected));
        return new Diagnostics(status, preference, RgnSteeringPhaseReport.work(output),
                               RgnSteeringPhaseReport.preparationWork(output),
                               RgnSteeringPhaseReport.preparationPeakBytes(output), branch);
    }
}
