package fr.vriege.rgn.navigation.coordination;

import static fr.vriege.rgn.internal.coordination.reservation.NativeReservation.readConflict;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.NavigationTransform;
import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.coordination.catalog.NativeReservationCatalog;
import fr.vriege.rgn.internal.coordination.formation.NativeMovingFormation;
import fr.vriege.rgn.internal.coordination.reservation.NativePreparedReservations;
import fr.vriege.rgn.internal.coordination.traffic.NativePreparedTraffic;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.framework.ownership.NativeHandles;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.motion.execution.NativeDrivenMotion;
import fr.vriege.rgn.internal.motion.schedule.NativeMovementContinuation;
import fr.vriege.rgn.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.rgn.navigation.engine.TrafficConfig;
import fr.vriege.rgn.navigation.engine.TrafficSetup;
import fr.vriege.rgn.navigation.models.DrivenReservationObservation;
import fr.vriege.rgn.navigation.movement.MovementContinuationMember;
import fr.vriege.rgn.navigation.movement.MovingFormationAgent;
import fr.vriege.rgn.navigation.movement.MovingFormationConfig;
import fr.vriege.rgn.navigation.movement.MovingFormationResult;
import fr.vriege.rgn.navigation.movement.MovingFormationSetup;
import fr.vriege.rgn.navigation.movement.ReservedMovementContinuation;
import fr.vriege.rgn.navigation.query.RetainedQueryPolicy;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.function.BiConsumer;
import java.util.function.Consumer;

/** Continuous spherical reservations executed entirely in native code.
 * Reserve waiting and goal dwell, invalidate on world/frame changes, and replan deviations.
 * This table does not certify terrain collision or movement-controller execution. */
@SuppressWarnings("exports")
public final class Reservations extends NativeResource {
    /** Captures exact native execution of already published schedules. No order search,
     * table publication, margin change or implicit recovery occurs. Keep a live table
     * clock owner; source controller handles may close after capture.
     * @param revision published table generation
     * @param members all controlled and promised stationary intentions
     * @param timeStep explicit native kinematic step
     * @param control lifetime ledger, absolute deadline and cancellation grant
     * @return owned ready result or typed diagnostic, to close in either case */
    public ReservedMovementContinuation continuation(
            long revision, List<MovementContinuationMember> members, float timeStep, ExecutionControl control) {
        return NativeMovementContinuation.capture(nativeFunctions(), this, revision, members, timeStep, control);
    }
    /** Builds then atomically publishes synchronized native group movement.
     * @param revision current table/world revision
     * @param agents individual body/support/capability observations
     * @param guide continuous action-free guide frames
     * @param config layout, timing and terrain measurement policy
     * @return complete admitted tracks, or refusal preserving every existing reservation */
    public MovingFormationResult movingFormation(
            long revision,
            List<MovingFormationAgent> agents,
            List<NavigationTransform> guide,
            MovingFormationConfig config) {
        return NativeMovingFormation.build(nativeFunctions(), agents, guide, config, this, revision);
    }
    /** Configures atomic native moving formation admission.
     * @param revision table revision
     * @param agents observations
     * @param guide guide frames
     * @param configure shared chained settings
     * @return physical result */
    public MovingFormationResult movingFormation(
            long revision,
            List<MovingFormationAgent> agents,
            List<NavigationTransform> guide,
            Consumer<MovingFormationSetup> configure) {
        return movingFormation(revision, agents, guide, MovingFormationConfig.configure(configure));
    }

    /** Compares host-certified forecasts without publishing either alternative.
     * @param agents schedules with per-edge provenance
     * @param policy immutable native traffic capture
     * @param traffic gain and forecast limits
     * @param recovery reservation admission limits
     * @return comparison and both admitted private schedules */
    public ReservedTrafficResult comparePrepared(
            List<PreparedTrafficAgent> agents,
            RetainedQueryPolicy policy,
            TrafficConfig traffic,
            ReservationRecoveryConfig recovery) {
        return NativePreparedTraffic.compare(nativeFunctions(), this, agents, policy, traffic, recovery);
    }
    /** Configures pure comparison with the shared fluent policies.
     * @param agents schedules with provenance
     * @param policy immutable traffic capture
     * @param traffic traffic configuration
     * @param recovery admission configuration
     * @return private comparison, never a publication */
    public ReservedTrafficResult comparePrepared(
            List<PreparedTrafficAgent> agents,
            RetainedQueryPolicy policy,
            Consumer<TrafficSetup> traffic,
            Consumer<ReservationRecoverySetup> recovery) {
        return comparePrepared(
                agents, policy, TrafficConfig.configure(traffic), ReservationRecoveryConfig.configure(recovery));
    }
    /** Atomically previews and reserves physical group motion, retaining untouched owners.
     * Controller braking modes change only on successful admission.
     * @param observations complete model observations and bindings
     * @param config recovery policy
     * @return admission with schedules; no live body is moved */
    public ReservationRecovery recoverDriven(
            List<DrivenReservationObservation> observations, ReservationRecoveryConfig config) {
        return NativeDrivenMotion.recover(nativeFunctions(), this, observations, config);
    }
    /** Applies the configured physical execution policy.
     * @param observations physical group
     * @param configure callback-local recovery policy
     * @return admission with schedules */
    public ReservationRecovery recoverDriven(
            List<DrivenReservationObservation> observations, Consumer<ReservationRecoverySetup> configure) {
        return recoverDriven(observations, ReservationRecoveryConfig.configure(configure));
    }

    /** Pure physical CBS forecast; the live table stays unchanged.
     * @param forecasts complete native or host-certified physical forecasts
     * @param config prediction and CBS limits
     * @return separated schedules or a bounded refusal */
    public ReservationRecovery previewCbs(List<PreparedReservation> forecasts, ReservationRecoveryConfig config) {
        return NativePreparedReservations.previewCbs(nativeFunctions(), this, forecasts, config);
    }

    /** Atomically admits complete pure forecasts with bounded priority search.
     * @param forecasts observations and schedules from the same simulation clock
     * @param config admission and departure policy
     * @return admitted schedules; neither bodies nor executors are advanced */
    public ReservationRecovery publishPrepared(List<PreparedReservation> forecasts, ReservationRecoveryConfig config) {
        return NativePreparedReservations.publish(nativeFunctions(), this, forecasts, config);
    }
    /** Configures atomic forecast admission through the shared recovery builder.
     * @param forecasts complete forecasts
     * @param configure callback-local admission policy
     * @return admission result */
    public ReservationRecovery publishPrepared(
            List<PreparedReservation> forecasts, Consumer<ReservationRecoverySetup> configure) {
        return publishPrepared(forecasts, ReservationRecoveryConfig.configure(configure));
    }

    private final long maximumPoints;
    private final long maximumAgents;

    private Reservations(NativeFunctions functions, MemorySegment handle, long maximumPoints, long maximumAgents) {
        super(functions, handle);
        this.maximumPoints = maximumPoints;
        this.maximumAgents = maximumAgents;
    }
    /**
     * Infrastructure factory.
     * @param functions runtime
     * @param config settings
     * @return owner
     * @hidden
     */
    public static Reservations create(NativeFunctions functions, ReservationConfig config) {
        Objects.requireNonNull(config);
        return NativeHandles.create(
                arena -> {
                    var settings = NativeStructures.structure(arena, NativeAbi.ReservationSettings.SIZE);
                    settings.set(JAVA_LONG, NativeAbi.ReservationSettings.MAXIMUM_AGENTS, config.maximumAgents());
                    settings.set(JAVA_LONG, NativeAbi.ReservationSettings.MAXIMUM_POINTS, config.maximumPoints());
                    settings.set(
                            JAVA_DOUBLE, NativeAbi.ReservationSettings.DELAY_STEP_SECONDS, config.delayStepSeconds());
                    settings.set(
                            JAVA_LONG, NativeAbi.ReservationSettings.MAXIMUM_DELAY_STEPS, config.maximumDelaySteps());
                    var output = arena.allocate(ADDRESS);
                    functions.reservation().reservationsCreate(settings, output);
                    return output.get(ADDRESS, 0);
                },
                handle -> new Reservations(functions, handle, config.maximumPoints(), config.maximumAgents()),
                functions.reservation()::reservationsDestroy);
    }

    /** Previews finite physical route alternatives without publishing or moving any body.
     * Every inner list belongs to one unchanged agent and destination.
     * @param catalogs complete native or host-certified route forecasts per agent
     * @param config physical and CBS limits
     * @return selected alternatives and measured native search */
    public ReservationCatalogResult previewCatalog(
            List<PreparedReservationCatalog> catalogs, ReservationRecoveryConfig config) {
        return NativeReservationCatalog.prepared(
                nativeFunctions(), this, catalogs, Objects.requireNonNull(config), true);
    }
    /** Atomically publishes the best conflict-free physical choices from a finite catalog.
     * @param catalogs complete forecasts per agent, with matching bodies and endpoints
     * @param config physical and CBS limits
     * @return publication result and selected alternatives */
    public ReservationCatalogResult publishCatalog(
            List<PreparedReservationCatalog> catalogs, ReservationRecoveryConfig config) {
        return NativeReservationCatalog.prepared(
                nativeFunctions(), this, catalogs, Objects.requireNonNull(config), false);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().reservation().reservationsDestroy(value);
    }
    /** Advances time; a newer revision invalidates all prior reservations.
     *
     * @param revision world/frame generation
     * @param seconds simulation clock
     * @return status */
    public ReservationStatus advance(long revision, double seconds) {
        return statusCall((value, result) ->
                nativeFunctions().reservation().reservationsAdvance(value, revision, seconds, result));
    }
    /**
     * Removes an owner in the expected generation.
     * @param revision generation
     * @param agent owner
     * @return status
     */
    public ReservationStatus release(long revision, long agent) {
        return statusCall(
                (value, result) -> nativeFunctions().reservation().reservationsRelease(value, revision, agent, result));
    }

    private ReservationStatus statusCall(BiConsumer<MemorySegment, MemorySegment> operation) {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var result = arena.allocate(JAVA_INT);
                operation.accept(value, result);
                return ReservationStatus.fromNative(result.get(JAVA_INT, 0));
            }
        });
    }
    /** Atomic replacement; failure preserves the old reservation.
     *
     * @param revision generation
     * @param agent owner
     * @param radius conservative sphere radius
     *
     * @param points timed occupancy
     * @return admission or earliest conflict */
    public ReservationConflict reserve(long revision, long agent, float radius, List<TimedPoint> points) {
        return evaluate(revision, agent, radius, points, 1).conflict();
    }

    /** Atomically replaces an entire group, checking new schedules against one another and
     * untouched reservations. Failure preserves every old reservation.
     * @param revision current world generation
     * @param requests complete schedules for the identities to replace
     * @return native admission or conflict
     */
    public ReservationConflict reserveAll(long revision, List<ReservationRequest> requests) {
        var copy = List.copyOf(requests);
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var input = arena.allocate(
                        copy.size() > maximumAgents
                                ? 1
                                : Math.max(
                                        1L, Math.multiplyExact((long) copy.size(), NativeAbi.ReservationRequest.SIZE)),
                        8);
                long total = 0;
                if (copy.size() <= maximumAgents) {
                    for (var request : copy)
                        total = Math.addExact(total, request.points().size());
                    for (int i = 0; i < copy.size(); ++i) {
                        var request = copy.get(i);
                        long at = (long) i * NativeAbi.ReservationRequest.SIZE;
                        input.set(JAVA_LONG, at + NativeAbi.ReservationRequest.AGENT, request.agent());
                        input.set(JAVA_FLOAT, at + NativeAbi.ReservationRequest.RADIUS, request.radius());
                        // Oversized groups reach native admission without allocating their payload.
                        var points = total > maximumPoints ? input : NativeTimedPoints.write(arena, request.points());
                        input.set(ADDRESS, at + NativeAbi.ReservationRequest.POINTS, points);
                        input.set(
                                JAVA_LONG,
                                at + NativeAbi.ReservationRequest.POINT_COUNT,
                                request.points().size());
                    }
                }
                var output = NativeStructures.structure(arena, NativeAbi.ReservationConflict.SIZE);
                nativeFunctions().reservation().reservationsReserveAll(value, revision, input, copy.size(), output);
                return readConflict(output);
            }
        });
    }

    /** Samples the published linear schedule, including waits. Missing, expired, future and
     * stale schedules are refused.
     * @param revision current world generation
     * @param agent reservation owner
     * @param seconds absolute simulation time
     * @return native schedule sample or refusal */
    public ReservationSample sample(long revision, long agent, double seconds) {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var output = NativeStructures.structure(arena, NativeAbi.ReservationSample.SIZE);
                nativeFunctions().reservation().reservationsSample(value, revision, agent, seconds, output);
                return new ReservationSample(
                        ReservationStatus.fromNative(output.get(JAVA_INT, NativeAbi.ReservationSample.STATUS)),
                        NativeGeometry.readVec3(output, NativeAbi.ReservationSample.POSITION),
                        NativeGeometry.readVec3(output, NativeAbi.ReservationSample.VELOCITY),
                        output.get(JAVA_DOUBLE, NativeAbi.ReservationSample.NEXT_SECONDS),
                        output.get(JAVA_FLOAT, NativeAbi.ReservationSample.RADIUS));
            }
        });
    }
    /** Checks a proposed constant-velocity spherical step against the owner's entire reserved
     * tube, including intermediate schedule knots. Reserved radius minus actual radius is
     * the allowed tracking error. Terrain and acceleration require independent validation.
     * @param revision current world generation
     * @param agent reservation owner
     * @param radius actual conservative body sphere
     * @param from observed step start
     * @param to proposed step end
     * @return refusal or success; conflict owner zero denotes a witnessed tracking violation */
    public ReservationConflict checkStep(long revision, long agent, float radius, TimedPoint from, TimedPoint to) {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var points = NativeTimedPoints.write(arena, List.of(from, to));
                var output = NativeStructures.structure(arena, NativeAbi.ReservationConflict.SIZE);
                nativeFunctions()
                        .reservation()
                        .reservationsCheckStep(
                                value,
                                revision,
                                agent,
                                radius,
                                points,
                                points.asSlice(NativeAbi.TimedPoint.SIZE),
                                output);
                return readConflict(output);
            }
        });
    }
    /** Read-only check; a writer can change admission before reserve.
     *
     * @param revision generation
     * @param agent owner
     * @param radius conservative sphere radius
     *
     * @param points timed occupancy
     * @return admission or earliest conflict */
    public ReservationConflict check(long revision, long agent, float radius, List<TimedPoint> points) {
        return evaluate(revision, agent, radius, points, 0).conflict();
    }

    /** Reserves a fixed route with a bounded departure-delay search, including the starting wait.
     *
     * @param revision generation
     * @param agent owner
     * @param radius conservative body sphere
     *
     * @param points timed route, including goal dwell
     * @return native admitted schedule or refusal */
    public ReservationSchedule schedule(long revision, long agent, float radius, List<TimedPoint> points) {
        return evaluate(revision, agent, radius, points, 2);
    }

    private ReservationSchedule evaluate(
            long revision, long agent, float radius, List<TimedPoint> points, int operation) {
        Objects.requireNonNull(points);
        int requested = points.size();
        // Native admission checks generation and quota before dereferencing oversized input.
        var copy = requested > maximumPoints ? List.<TimedPoint>of() : List.copyOf(points);
        int count = requested > maximumPoints ? requested : copy.size();
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var input = NativeTimedPoints.write(arena, copy);
                var output = NativeStructures.structure(arena, NativeAbi.ReservationConflict.SIZE);
                double delay = 0;
                long attempts = 0;
                List<TimedPoint> schedule = List.of();
                if (operation == 2 && count <= maximumPoints) {
                    long capacity = (long) count + 1;
                    var scheduled = arena.allocate(capacity * NativeAbi.TimedPoint.SIZE, 8);
                    var scheduledCount = arena.allocate(JAVA_LONG);
                    var delaySeconds = arena.allocate(JAVA_DOUBLE);
                    var tried = arena.allocate(JAVA_LONG);
                    nativeFunctions()
                            .reservation()
                            .reservationsSchedule(
                                    value,
                                    revision,
                                    agent,
                                    radius,
                                    input,
                                    count,
                                    scheduled,
                                    capacity,
                                    scheduledCount,
                                    delaySeconds,
                                    tried,
                                    output);
                    delay = delaySeconds.get(JAVA_DOUBLE, 0);
                    attempts = tried.get(JAVA_LONG, 0);
                    schedule = NativeTimedPoints.read(scheduled, scheduledCount.get(JAVA_LONG, 0));
                } else if (operation == 1)
                    nativeFunctions()
                            .reservation()
                            .reservationsReserve(value, revision, agent, radius, input, count, output);
                else
                    nativeFunctions()
                            .reservation()
                            .reservationsCheck(value, revision, agent, radius, input, count, output);
                var conflict = readConflict(output);
                return new ReservationSchedule(conflict, delay, attempts, schedule);
            }
        });
    }
    /**
     * Returns one synchronized native snapshot.
     * @return counts, clock and generation
     */
    public ReservationInfo info() {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var output = NativeStructures.structure(arena, NativeAbi.ReservationInfo.SIZE);
                nativeFunctions().reservation().reservationsInfo(value, output);
                return new ReservationInfo(
                        output.get(JAVA_LONG, NativeAbi.ReservationInfo.REVISION),
                        output.get(JAVA_DOUBLE, NativeAbi.ReservationInfo.SECONDS),
                        output.get(JAVA_LONG, NativeAbi.ReservationInfo.AGENTS),
                        output.get(JAVA_LONG, NativeAbi.ReservationInfo.POINTS));
            }
        });
    }
}
