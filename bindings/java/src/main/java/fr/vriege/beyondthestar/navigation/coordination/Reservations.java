package fr.vriege.beyondthestar.navigation.coordination;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeHandles;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.function.BiConsumer;

/** Continuous spherical reservations executed entirely in native code.
 * Reserve waiting and goal dwell, invalidate on world/frame changes, and replan deviations.
 * This table does not certify terrain collision or movement-controller execution. */
@SuppressWarnings("exports")
public final class Reservations extends NativeResource {
    private final long maximumPoints;

    private Reservations(NativeFunctions functions, MemorySegment handle, long maximumPoints) {
        super(functions, handle);
        this.maximumPoints = maximumPoints;
    }
    /** Infrastructure factory. @param functions runtime @param config settings @return owner @hidden */
    public static Reservations create(NativeFunctions functions, ReservationConfig config) {
        Objects.requireNonNull(config);
        return NativeHandles.create(
                arena -> {
                    var settings = NativeMemory.structure(arena, NativeAbi.ReservationSettings.SIZE);
                    settings.set(JAVA_LONG, NativeAbi.ReservationSettings.MAXIMUM_AGENTS, config.maximumAgents());
                    settings.set(JAVA_LONG, NativeAbi.ReservationSettings.MAXIMUM_POINTS, config.maximumPoints());
                    settings.set(
                            JAVA_DOUBLE, NativeAbi.ReservationSettings.DELAY_STEP_SECONDS, config.delayStepSeconds());
                    settings.set(
                            JAVA_LONG, NativeAbi.ReservationSettings.MAXIMUM_DELAY_STEPS, config.maximumDelaySteps());
                    var output = arena.allocate(ADDRESS);
                    functions.reservationsCreate(settings, output);
                    return output.get(ADDRESS, 0);
                },
                handle -> new Reservations(functions, handle, config.maximumPoints()),
                functions::reservationsDestroy);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().reservationsDestroy(value);
    }
    /** Advances time; a newer revision invalidates all prior reservations.
     * @param revision world/frame generation @param seconds simulation clock @return status */
    public ReservationStatus advance(long revision, double seconds) {
        return statusCall((value, result) -> nativeFunctions().reservationsAdvance(value, revision, seconds, result));
    }
    /** Removes an owner in the expected generation. @param revision generation @param agent owner @return status */
    public ReservationStatus release(long revision, long agent) {
        return statusCall((value, result) -> nativeFunctions().reservationsRelease(value, revision, agent, result));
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
     * @param revision generation @param agent owner @param radius conservative sphere radius
     * @param points timed occupancy @return admission or earliest conflict */
    public ReservationConflict reserve(long revision, long agent, float radius, List<TimedPoint> points) {
        return evaluate(revision, agent, radius, points, 1).conflict();
    }
    /** Read-only check; a writer can change admission before reserve.
     * @param revision generation @param agent owner @param radius conservative sphere radius
     * @param points timed occupancy @return admission or earliest conflict */
    public ReservationConflict check(long revision, long agent, float radius, List<TimedPoint> points) {
        return evaluate(revision, agent, radius, points, 0).conflict();
    }

    /** Reserves a fixed route with a bounded departure-delay search, including the starting wait.
     * @param revision generation @param agent owner @param radius conservative body sphere
     * @param points timed route, including goal dwell @return native admitted schedule or refusal */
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
                var input = arena.allocate(Math.max(1L, (long) copy.size() * NativeAbi.TimedPoint.SIZE), 8);
                for (int i = 0; i < copy.size(); ++i) {
                    long offset = (long) i * NativeAbi.TimedPoint.SIZE;
                    NativeMemory.writeVec3(
                            input,
                            offset + NativeAbi.TimedPoint.POSITION,
                            copy.get(i).position());
                    input.set(
                            JAVA_DOUBLE,
                            offset + NativeAbi.TimedPoint.SECONDS,
                            copy.get(i).seconds());
                }
                var output = NativeMemory.structure(arena, NativeAbi.ReservationConflict.SIZE);
                double delay = 0;
                long attempts = 0;
                var schedule = new ArrayList<TimedPoint>();
                if (operation == 2 && count <= maximumPoints) {
                    long capacity = (long) count + 1;
                    var scheduled = arena.allocate(capacity * NativeAbi.TimedPoint.SIZE, 8);
                    var scheduledCount = arena.allocate(JAVA_LONG);
                    var delaySeconds = arena.allocate(JAVA_DOUBLE);
                    var tried = arena.allocate(JAVA_LONG);
                    nativeFunctions()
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
                    for (long i = 0; i < scheduledCount.get(JAVA_LONG, 0); ++i) {
                        long at = i * NativeAbi.TimedPoint.SIZE;
                        schedule.add(new TimedPoint(
                                NativeMemory.readVec3(scheduled, at + NativeAbi.TimedPoint.POSITION),
                                scheduled.get(JAVA_DOUBLE, at + NativeAbi.TimedPoint.SECONDS)));
                    }
                } else if (operation == 1)
                    nativeFunctions().reservationsReserve(value, revision, agent, radius, input, count, output);
                else nativeFunctions().reservationsCheck(value, revision, agent, radius, input, count, output);
                var conflict = new ReservationConflict(
                        ReservationStatus.fromNative(output.get(JAVA_INT, NativeAbi.ReservationConflict.STATUS)),
                        output.get(JAVA_LONG, NativeAbi.ReservationConflict.OTHER_AGENT),
                        output.get(JAVA_DOUBLE, NativeAbi.ReservationConflict.SECONDS));
                return new ReservationSchedule(conflict, delay, attempts, schedule);
            }
        });
    }
    /** Returns one synchronized native snapshot. @return counts, clock and generation */
    public ReservationInfo info() {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var output = NativeMemory.structure(arena, NativeAbi.ReservationInfo.SIZE);
                nativeFunctions().reservationsInfo(value, output);
                return new ReservationInfo(
                        output.get(JAVA_LONG, NativeAbi.ReservationInfo.REVISION),
                        output.get(JAVA_DOUBLE, NativeAbi.ReservationInfo.SECONDS),
                        output.get(JAVA_LONG, NativeAbi.ReservationInfo.AGENTS),
                        output.get(JAVA_LONG, NativeAbi.ReservationInfo.POINTS));
            }
        });
    }
}
