// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.navigation;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.Function;
import java.util.function.Predicate;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSmoothingReport;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.context.SourceCompositionWire;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.following.FollowingWire;
import rgn.internal.transport.following.FollowingProgramWire;
import rgn.internal.runtime.steering.NativeSteeringRegistry;
import rgn.internal.runtime.search.NavigationRegistryBindings;
import rgn.motion.steering.SteeringRegistry;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.navigation.PlanWire;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.internal.runtime.smoothing.NativeSmoothingRegistry;
import rgn.movement.MovementPhase;
import rgn.movement.preparation.MovementPreparation;
import rgn.internal.transport.preparation.GenericPreparationWire;
import rgn.internal.ffm.RgnMovementSequenceReport;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.ADDRESS;

/** Native plan owner; the public contract carries no pointer or enter/leave protocol. */
public final class NativePlan implements NavigationPlan {
    @FunctionalInterface
    public interface Opener {
        int open(Arena call, Arena lifetime, HostCallbacks callbacks, MemorySegment handle,
                 MemorySegment report);
    }

    public static NativePlan open(boolean retainNoPath, Opener prepare) {
        return open(retainNoPath, new HostCallbacks(), prepare);
    }

    public static NativePlan open(boolean retainNoPath, HostCallbacks callback, Opener prepare) {
        return open(retainNoPath, null, callback, prepare);
    }
    /** One O(1) borrowed root per plan; no captured geometry table or opener retained.
     * Native planning/host costs and VM reference/control sizes are separate. */
    public static NativePlan open(boolean retainNoPath, Object retainedInputs,
                                  HostCallbacks callback, Opener prepare) {
        return open(retainNoPath, retainedInputs, callback, null, prepare);
    }
    /** The initial borrow is caller-owned. Its root/diagnostic are retained for
     * later query callbacks, not the ended borrow itself. */
    public static NativePlan open(boolean retainNoPath, Object retainedInputs,
                                  HostCallbacks callback, NavigationRegistryBindings.Call search,
                                  Opener prepare) {
        callback.clearFailure();
        var lifetime = Arena.ofConfined();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var result = lifetime.allocate(ADDRESS);
            var reportBuffer = RgnPlanReport.allocate(lifetime);
            int status;
            try {
                status = prepare.open(call, lifetime, callback, result, reportBuffer);
            } finally {
                handle = result.get(ADDRESS, 0);
            }
            var code = NativeStatus.decode(status);
            var report = PlanWire.readReport(code, reportBuffer);
            if (code != Status.READY && code != Status.PLANNING &&
                !(retainNoPath && code == Status.NO_PATH && !handle.equals(MemorySegment.NULL))) {
                throw new PlanningException(report, callback.failure());
            }
            if (handle.equals(MemorySegment.NULL)) {
                throw new LinkageError("RGN returned no plan handle");
            }
            var plan = new NativePlan(handle, lifetime, callback, reportBuffer, report,
                                      retainedInputs, search);
            transferred = true;
            return plan;
        } finally {
            if (!transferred) {
                if (!handle.equals(MemorySegment.NULL)) {
                    RgnNative.rgnPlanDestroy(handle);
                }
                lifetime.close();
            }
        }
    }

    private final MemorySegment handle;
    private final Arena lifetime;
    private final HostCallbacks callbacks;
    private FollowingProgramWire followingProgram;
    private SteeringRegistry followingRegistry;
    private NativeSteeringRegistry.Borrow followingRegistryCall;
    private NavigationRegistryBindings registries;
    private NavigationRegistryBindings.Call registryCall;
    private final MemorySegment reportBuffer;
    private final MemorySegment phaseBuffer;
    private final Thread owner = Thread.currentThread();
    private Report report;
    private Throwable preparationFailure;
    private Status preparationFailureStatus;
    private Arena executionArena;
    private boolean busy;
    // Borrowed setup owner, retained strongly until native destruction succeeds.
    private Object retainedInputs;

    private NativePlan(MemorySegment handle, Arena lifetime, HostCallbacks callbacks,
                       MemorySegment reportBuffer, Report report, Object retainedInputs,
                       NavigationRegistryBindings.Call search) {
        registries = search == null ? null : search.bindings();
        this.retainedInputs = retainedInputs;
        this.handle = handle;
        this.lifetime = lifetime;
        this.callbacks = callbacks;
        this.reportBuffer = reportBuffer;
        phaseBuffer = RgnPhase.allocate(lifetime);
        this.report = report;
    }

    public Optional<Statistics> sourceComposition() {
        return SourceCompositionWire.statistics(this);
    }

    public Optional<MovementPreparation.Report> preparation() {
        enterNative();
        try (var call = Arena.ofConfined()) {
            var output = RgnMovementSequenceReport.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnPlanMovementPreparation(handle, output));
            if (status == Status.ABSENT)
                return Optional.empty();
            if (status != Status.READY)
                throw new PlanningException(new Report(status, 0, 0, 0, 0), null);
            return Optional.of(
                GenericPreparationWire.report(status, output, RgnMovementSequenceReport.sizeof()));
        } finally {
            leaveNative();
        }
    }

    public Report report() {
        requireOpen();
        return report;
    }

    public Report advance(long maximumExpansions) {
        requireOpen();
        if (executionArena != null) {
            throw new IllegalStateException("RGN plan has transferred to execution");
        }
        if (maximumExpansions < 0) {
            throw new IllegalArgumentException("Negative expansion limit");
        }
        enterNative();
        try {
            var code = NativeStatus.decode(
                RgnNative.rgnPlanAdvance(handle, maximumExpansions, reportBuffer));
            report = PlanWire.readReport(code, reportBuffer);
            var failure = callbacks.failure();
            failure = rememberPreparationFailure(code, failure);
            if (failure != null)
                throw new PlanningException(report, failure);
            return report;
        } finally {
            leaveNative();
        }
    }

    private Throwable rememberPreparationFailure(Status code, Throwable failure) {
        // O(1) first terminal cause per preparation episode, without a shared map
        // or copied stack. Other requests may reset the transient parent; host
        // Throwable storage and native calculations remain separate.
        if (preparationFailure == null && failure != null && code != Status.READY &&
            code != Status.PLANNING) {
            preparationFailure = failure;
            preparationFailureStatus = code;
        }
        return preparationFailureStatus == code ? preparationFailure : failure;
    }
    /** Only after native commit: an explicit episode retires its predecessor's fault.
     * Pin a failure already returned by this new episode, without resetting any grant. */
    void adoptPreparationEpisode(Report next, Throwable failure) {
        report = Objects.requireNonNull(next);
        preparationFailure = null;
        preparationFailureStatus = null;
        rememberPreparationFailure(next.status(), failure);
    }

    /** Cancel preparation before admission, leaving this handle open for inspection. */
    public Report cancel() {
        requireOpen();
        if (executionArena != null) {
            throw new IllegalStateException("RGN plan has transferred to execution");
        }
        enterNative();
        try {
            var status = NativeStatus.decode(RgnNative.rgnPlanCancel(handle, reportBuffer));
            if (status != Status.READY) {
                throw new PlanningException(new Report(status, 0, 0, 0, 0), null);
            }
            report = PlanWire.readReport(NativeStatus.decode(RgnPlanReport.status(reportBuffer)),
                                         reportBuffer);
            return report;
        } finally {
            leaveNative();
        }
    }

    /** Current sequence version for an explicit host permission. */
    public Optional<Revision> smoothingRevision() {
        requireOpen();
        try (var call = Arena.ofConfined()) {
            var version = RgnRevision.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnPlanSmoothingRevision(handle, version));
            return switch (status) {
                case READY -> Optional.of(GeometryWire.revision(version));
                case ABSENT, UNSUPPORTED, REFUSED -> Optional.empty();
                default -> throw new PlanningException(new Report(status, 0, 0, 0, 0), null);
            };
        }
    }

    /** Prepare and publish the configured passes before transferring the plan to execution. */
    public PlanSmoothing.Report smooth(PlanSmoothing.Input input) {
        return smooth(input, OptionalLong.empty(), null);
    }

    /** Bind the configured HOST pass for this transaction. */
    public PlanSmoothing.Report smooth(PlanSmoothing.Input input, SmoothingPass.Strategy strategy) {
        return smooth(input, OptionalLong.empty(), Objects.requireNonNull(strategy));
    }

    public PlanSmoothing.Report smoothWithRegistry(PlanSmoothing.Input input,
                                                   SmoothingRegistry registry) {
        return smoothWithRegistry(input, OptionalLong.empty(), registry);
    }
    PlanSmoothing.Report smoothWithRegistry(PlanSmoothing.Input input, OptionalLong episode,
                                            SmoothingRegistry registry) {
        return smooth(input, episode, null, Objects.requireNonNull(registry));
    }
    PlanSmoothing.Report smooth(PlanSmoothing.Input input, OptionalLong episode,
                                SmoothingPass.Strategy strategy) {
        return smooth(input, episode, strategy, null);
    }
    PlanSmoothing.Report smooth(PlanSmoothing.Input input, OptionalLong episode,
                                SmoothingPass.Strategy strategy, SmoothingRegistry selected) {
        Objects.requireNonNull(input);
        // Acquire before enterNative clears this plan's diagnostic. A shared
        // registry refusal must not erase a callback cause in another plan.
        try (var registry = selected == null ? null : NativeSmoothingRegistry.borrow(selected)) {
            enterNative();
            try (var call = Arena.ofConfined()) {
                var output = RgnSmoothingReport.allocate(call);
                var wire = SmoothingWire.write(call, input);
                int code;
                if (registry != null) {
                    registry.bind(callbacks);
                    code = episode.isPresent()
                               ? RgnNative.rgnSessionSmoothWithRegistry(
                                     handle, episode.getAsLong(), wire, registry.handle(), output)
                               : RgnNative.rgnPlanSmoothWithRegistry(handle, wire,
                                                                     registry.handle(), output);
                } else if (strategy == null) {
                    code =
                        episode.isPresent()
                            ? RgnNative.rgnSessionSmooth(handle, episode.getAsLong(), wire, output)
                            : RgnNative.rgnPlanSmooth(handle, wire, output);
                } else {
                    var callback = SmoothingWire.callback(call, callbacks, strategy);
                    code = episode.isPresent()
                               ? RgnNative.rgnSessionSmoothWithHost(handle, episode.getAsLong(),
                                                                    wire, callback,
                                                                    MemorySegment.NULL, output)
                               : RgnNative.rgnPlanSmoothWithHost(handle, wire, callback,
                                                                 MemorySegment.NULL, output);
                }
                var status = NativeStatus.decode(code);
                if (RgnSmoothingReport.hasPlanReport(output) != 0) {
                    var planReport = RgnSmoothingReport.plan(output);
                    report = PlanWire.readReport(
                        NativeStatus.decode(RgnPlanReport.status(planReport)), planReport);
                }
                if (callbacks.failure() != null) {
                    throw new IllegalStateException("RGN smoothing callback failed",
                                                    callbacks.failure());
                }
                return SmoothingWire.read(status, output);
            } finally {
                leaveNative();
            }
        }
    }

    /** Transfer this prepared plan to its single execution authority. */
    public MovementExecution admit(Revision execution) {
        Objects.requireNonNull(execution);
        return installExecution(result -> {
            result.admit(execution);
            return result;
        }, ignored -> true);
    }

    MovementExecution adoptExecution(MemorySegment admitted) {
        return installExecution(result -> {
            result.readNativeReport(admitted);
            return result;
        }, ignored -> true);
    }

    public Optional<PathFollowing.Guide> followingGuide() { return FollowingWire.guide(this); }

    public PathFollowing.Admission follow(PathFollowing.Request request) {
        Objects.requireNonNull(request);
        return installExecution(
            execution -> admitFollowing(execution, request), PathFollowing.Admission::committed);
    }

    PathFollowing.Admission admitFollowing(MovementExecution execution,
                                           PathFollowing.Request request) {
        return FollowingWire.admit(handle, callbacks, execution, request, followingRegistryCall,
                                   this::adoptFollowing);
    }
    void adoptFollowing(FollowingProgramWire candidate, SteeringRegistry registry) {
        var previous = followingProgram;
        followingProgram = candidate;
        followingRegistry = registry;
        if (previous != null)
            previous.close();
    }

    private <T> T installExecution(Function<NativeExecution, T> initialize,
                                   Predicate<T> committed) {
        requireOpen();
        if (report.status() != Status.READY || executionArena != null) {
            throw new IllegalStateException("A prepared, untransferred RGN plan is required");
        }
        enterNative();
        Arena buffers = null;
        try {
            buffers = Arena.ofConfined();
            var result = initialize.apply(new NativeExecution(this, handle, buffers));
            if (committed.test(result)) {
                executionArena = buffers;
            }
            return result;
        } finally {
            if (buffers != null && executionArena == null) {
                buffers.close();
            }
            leaveNative();
        }
    }

    public Optional<MovementPhase> phase(long index) {
        requireOpen();
        if (index < 0) {
            throw new IndexOutOfBoundsException(index);
        }
        var code = NativeStatus.decode(RgnNative.rgnPlanPhase(handle, index, phaseBuffer));
        return switch (code) {
            case READY -> Optional.of(MovementWire.phase(phaseBuffer));
            case ABSENT -> Optional.empty();
            default -> throw new PlanningException(new Report(code, 0, 0, 0, 0), null);
        };
    }

    @Override
    public void close() {
        requireOwner();
        if (!lifetime.scope().isAlive()) {
            return;
        }
        requireOpen();
        var inputs = retainedInputs;
        try (var search = registries == null ? null : registries.borrow()) {
            busy = true;
            var code = NativeStatus.decode(RgnNative.rgnPlanDestroy(handle));
            if (code != Status.READY) {
                throw new PlanningException(new Report(code, 0, 0, 0, 0), null);
            }
            if (executionArena != null) {
                executionArena.close();
            }
            adoptFollowing(null, null);
            lifetime.close();
            retainedInputs = null;
            registries = null;
        } finally {
            busy = false;
            Reference.reachabilityFence(inputs);
        }
    }

    void requireOwner() {
        if (Thread.currentThread() != owner) {
            throw new WrongThreadException("RGN plan belongs to another thread");
        }
    }

    void requireOpen() {
        requireOwner();
        if (!lifetime.scope().isAlive() || busy) {
            throw new IllegalStateException("RGN plan is closed or inside a callback");
        }
    }

    void enterNative() {
        requireOpen();
        // O(1) scoped reference, without per-agent maps or copied registries.
        // Acquire before resetting errors: a refused cross-plan reentry must
        // not erase the cause of the call already using this shared registry.
        // VM guard allocation and native/host calculation costs are separate.
        var search = registries == null ? null : registries.borrow();
        NativeSteeringRegistry.Borrow registry;
        try {
            registry =
                followingRegistry == null ? null : NativeSteeringRegistry.borrow(followingRegistry);
        } catch (RuntimeException | Error failure) {
            if (search != null)
                search.close();
            throw failure;
        }
        if (registry != null)
            registry.clearFailure();
        followingRegistryCall = registry;
        registryCall = search;
        callbacks.clearFailure();
        busy = true;
    }

    void leaveNative() {
        try {
            if (followingRegistryCall != null) {
                followingRegistryCall.close();
                followingRegistryCall = null;
            }
        } finally {
            if (registryCall != null) {
                registryCall.close();
                registryCall = null;
            }
            Reference.reachabilityFence(retainedInputs);
            busy = false;
        }
    }

    Throwable callbackFailure() {
        return callbacks.failure() != null ? callbacks.failure()
        : followingRegistryCall == null    ? null
                                           : followingRegistryCall.callbackFailure();
    }

    MemorySegment handle() { return handle; }

    Arena lifetime() { return lifetime; }

    HostCallbacks callbacks() { return callbacks; }

    static NativePlan require(NavigationPlan plan) {
        if (!(plan instanceof NativePlan nativePlan))
            throw new IllegalArgumentException("An RGN-owned navigation plan is required");
        return nativePlan;
    }
}
