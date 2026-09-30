package fr.vriege.beyondthestar.navigation.coordination;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.EnumSet;
import java.util.List;
import java.util.Objects;

/** Native expiring observations with immutable cost-policy snapshots. Does not replace avoidance. */
@SuppressWarnings("exports")
public final class Congestion extends NativeResource {
    private final long capacity;

    private Congestion(NativeFunctions functions, MemorySegment handle, long capacity) {
        super(functions, handle);
        this.capacity = capacity;
    }
    /**
     * Infrastructure factory.
     * @param functions runtime
     * @param config settings
     * @return owner
     * @hidden
     */
    public static Congestion create(NativeFunctions functions, CongestionConfig config) {
        Objects.requireNonNull(config);
        return NativeHandles.create(
                arena -> {
                    var settings = NativeStructures.structure(arena, NativeAbi.CongestionSettings.SIZE);
                    settings.set(
                            JAVA_LONG, NativeAbi.CongestionSettings.MAXIMUM_OBSERVATIONS, config.maximumObservations());
                    settings.set(JAVA_DOUBLE, NativeAbi.CongestionSettings.HALF_LIFE_SECONDS, config.halfLifeSeconds());
                    settings.set(JAVA_DOUBLE, NativeAbi.CongestionSettings.EXPIRY_SECONDS, config.expirySeconds());
                    settings.set(JAVA_FLOAT, NativeAbi.CongestionSettings.BLEND_FACTOR, config.blendFactor());
                    settings.set(JAVA_FLOAT, NativeAbi.CongestionSettings.DEADBAND, config.deadband());
                    settings.set(JAVA_FLOAT, NativeAbi.CongestionSettings.MAXIMUM_PENALTY, config.maximumPenalty());
                    settings.set(
                            JAVA_INT,
                            NativeAbi.CongestionSettings.SCOPE,
                            config.scope().ordinal());
                    var output = arena.allocate(ADDRESS);
                    functions.congestion().congestionCreate(settings, output);
                    return output.get(ADDRESS, 0);
                },
                handle -> new Congestion(functions, handle, config.maximumObservations()),
                functions.congestion()::congestionDestroy);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().congestion().congestionDestroy(value);
    }
    /** Advances the clock; a different provider stamp invalidates observations.
     *
     * @param stamp fixed-frame provider identity
     * @param seconds simulation time */
    public void advance(TrajectoryConstraintStamp stamp, double seconds) {
        Objects.requireNonNull(stamp);
        withBorrowedHandle(value -> {
            nativeFunctions()
                    .congestion()
                    .congestionAdvance(value, stamp.domain(), stamp.source(), stamp.revision(), seconds);
            return null;
        });
    }
    /**
     * Updates one stable region.
     * @param id host identity
     * @param bounds region
     * @param pressure added cost per world unit
     */
    public void observe(long id, Bounds3 bounds, float pressure) {
        Objects.requireNonNull(bounds);
        withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var box = arena.allocate(NativeAbi.Size.AABB, 4);
                NativeGeometry.writeBounds(box, 0, bounds);
                nativeFunctions().congestion().congestionObserve(value, id, box, pressure);
                return null;
            }
        });
    }
    /** Publishes a complete traffic frame atomically; absent identities disappear immediately.
     * Repeated identities retain native filtering. Rejection preserves the previous frame.
     * @param stamp world or provider identity
     * @param seconds absolute simulation time
     * @param observations complete frame; each timestamp must equal seconds
     * @return this source
     */
    public Congestion collect(
            TrajectoryConstraintStamp stamp, double seconds, List<CongestionObservation> observations) {
        Objects.requireNonNull(stamp);
        var rows = List.copyOf(observations);
        if (rows.size() > capacity) throw new IllegalArgumentException("Traffic frame exceeds capacity");
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var data = rows.isEmpty()
                        ? MemorySegment.NULL
                        : arena.allocate(Math.multiplyExact(rows.size(), NativeAbi.CongestionObservation.SIZE), 8);
                for (int i = 0; i < rows.size(); ++i) {
                    var row = rows.get(i);
                    long at = (long) i * NativeAbi.CongestionObservation.SIZE;
                    data.set(JAVA_LONG, at + NativeAbi.CongestionObservation.ID, row.id());
                    NativeGeometry.writeBounds(data, at + NativeAbi.CongestionObservation.BOUNDS, row.bounds());
                    data.set(JAVA_FLOAT, at + NativeAbi.CongestionObservation.PRESSURE, row.pressure());
                    data.set(JAVA_DOUBLE, at + NativeAbi.CongestionObservation.SECONDS, row.seconds());
                }
                nativeFunctions()
                        .congestion()
                        .congestionCollect(
                                value, stamp.domain(), stamp.source(), stamp.revision(), seconds, data, rows.size());
                return this;
            }
        });
    }
    /** Captures costs at the current clock. Refresh this identity before new planning batches.
     * @return independently owned native policy */
    public RetainedQueryPolicy capture() {
        return capture(null);
    }
    /**
     * Adds congestion after an existing native policy.
     * @param base optional retained policy
     * @return owned composition
     */
    public RetainedQueryPolicy capture(RetainedQueryPolicy base) {
        return withBorrowedHandle(value -> {
            if (base != null) requireSameLibrary(base);
            var operations = EnumSet.of(QueryPolicyOperation.TRAVERSAL_COST);
            if (base != null) operations.addAll(base.operations());
            return NativeHandles.create(
                    arena -> {
                        var output = arena.allocate(ADDRESS);
                        if (base == null)
                            nativeFunctions().congestion().congestionCapture(value, MemorySegment.NULL, output);
                        else
                            base.borrow(nativeFunctions(), handle -> {
                                nativeFunctions().congestion().congestionCapture(value, handle, output);
                                return null;
                            });
                        return output.get(ADDRESS, 0);
                    },
                    handle -> new RetainedQueryPolicy(nativeFunctions(), handle, operations),
                    nativeFunctions().policy()::queryPolicyDestroy);
        });
    }
    /**
     * Returns one coherent list; pressure has decayed to the captured clock.
     * @return immutable observations
     */
    public List<CongestionObservation> observations() {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                // Allocate the configured bound once; no count/copy race with concurrent updates.
                var output = arena.allocate(Math.multiplyExact(capacity, NativeAbi.CongestionObservation.SIZE), 8);
                var count = arena.allocate(JAVA_LONG);
                nativeFunctions().congestion().congestionObservations(value, output, capacity, count);
                var rows = new ArrayList<CongestionObservation>();
                for (long i = 0; i < count.get(JAVA_LONG, 0); ++i) {
                    long at = i * NativeAbi.CongestionObservation.SIZE;
                    rows.add(new CongestionObservation(
                            output.get(JAVA_LONG, at + NativeAbi.CongestionObservation.ID),
                            NativeGeometry.readBounds(output, at + NativeAbi.CongestionObservation.BOUNDS),
                            output.get(JAVA_FLOAT, at + NativeAbi.CongestionObservation.PRESSURE),
                            output.get(JAVA_DOUBLE, at + NativeAbi.CongestionObservation.SECONDS)));
                }
                return List.copyOf(rows);
            }
        });
    }
}
