package fr.vriege.beyondthestar.navigation.tactical;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.planning.tactical.NativeTactical;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Consumer;

/** Owned tactical graph and build diagnostics. Ranking refuses live-source revision changes.
 * Reading retained regions remains valid after mutations or source-handle closure. */
@SuppressWarnings("exports")
public final class TacticalResult extends NativeResource {
    /** Infrastructure owner.
     * @param runtime native library
     * @param handle owned result
     * @hidden */
    public TacticalResult(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Exact native build outcome.
     * @param status construction status
     * @param volume source identity, zero for a failed empty build
     * @param revision generation
     * @param regionCount retained region count */
    public record Info(TacticalBuildStatus status, long volume, long revision, long regionCount) {}
    /** Native region and its ordered graph edges.
     * @param id unsigned region identity
     * @param bounds region bounds
     * @param center native center
     * @param voxelCount free cells represented
     * @param adjacent adjacent region identities
     * @param visible visible region identities, empty when visibility was disabled */
    public record Region(
            long id, Bounds3 bounds, Vec3 center, long voxelCount, List<Long> adjacent, List<Long> visible) {
        /** Copies edge lists. */
        public Region {
            adjacent = List.copyOf(adjacent);
            visible = List.copyOf(visible);
        }
    }
    /** Ranked native candidate.
     * @param region region identity
     * @param position native destination
     * @param score weighted native score
     * @param visibleObserverCount observers with line of sight */
    public record Candidate(long region, Vec3 position, float score, long visibleObserverCount) {}
    /** Reads immutable metadata.
     * @return native outcome */
    public Info info() {
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.TacticalInfo.SIZE);
            nativeFunctions().tactical().tacticalInfo(handle(), out);
            return new Info(
                    TacticalBuildStatus.values()[out.get(JAVA_INT, NativeAbi.TacticalInfo.STATUS)],
                    out.get(JAVA_LONG, NativeAbi.TacticalInfo.VOLUME),
                    out.get(JAVA_LONG, NativeAbi.TacticalInfo.REVISION),
                    out.get(JAVA_LONG, NativeAbi.TacticalInfo.REGION_COUNT));
        }
    }
    /** Reads construction diagnostics.
     * @return native message */
    public String message() {
        return NativeHandles.name(handle(), nativeFunctions().tactical()::tacticalMessage);
    }
    /** Reads one retained region.
     * @param index ordered region index
     * @return independent immutable value */
    public Region region(long index) {
        if (index < 0) throw new IndexOutOfBoundsException("negative region index");
        try (var arena = Arena.ofConfined()) {
            var out = NativeStructures.structure(arena, NativeAbi.TacticalRegion.SIZE);
            nativeFunctions().tactical().tacticalRegion(handle(), index, out);
            var bounds = NativeGeometry.readBounds(out, NativeAbi.TacticalRegion.BOUNDS);
            return new Region(
                    Integer.toUnsignedLong(out.get(JAVA_INT, NativeAbi.TacticalRegion.ID)),
                    bounds,
                    NativeGeometry.readVec3(out, NativeAbi.TacticalRegion.CENTER),
                    out.get(JAVA_LONG, NativeAbi.TacticalRegion.VOXEL_COUNT),
                    indices(arena, index, false, out.get(JAVA_LONG, NativeAbi.TacticalRegion.ADJACENT_COUNT)),
                    indices(arena, index, true, out.get(JAVA_LONG, NativeAbi.TacticalRegion.VISIBLE_COUNT)));
        }
    }
    /** Reads all retained regions.
     * @return immutable region list */
    public List<Region> regions() {
        int count = Math.toIntExact(info().regionCount());
        var out = new ArrayList<Region>(count);
        for (int i = 0; i < count; ++i) out.add(region(i));
        return List.copyOf(out);
    }

    private List<Long> indices(Arena arena, long index, boolean visible, long count) {
        int size = Math.toIntExact(count);
        var data = arena.allocate(count * JAVA_INT.byteSize(), JAVA_INT.byteAlignment());
        nativeFunctions().tactical().tacticalRegionIndices(handle(), index, visible ? 1 : 0, 0, count, data);
        var out = new ArrayList<Long>(size);
        for (int i = 0; i < size; ++i)
            out.add(Integer.toUnsignedLong(data.get(JAVA_INT, (long) i * JAVA_INT.byteSize())));
        return List.copyOf(out);
    }
    /** Scores native candidates against the retained source generation.
     * @param query observers, weights and output quota
     * @return ordered best candidates; stale generations throw NOT_READY */
    public List<Candidate> findBest(TacticalQuery query) {
        try (var arena = Arena.ofConfined()) {
            long capacity = Math.min(info().regionCount(), query.maximumResults());
            var out = arena.allocate(Math.multiplyExact(capacity, NativeAbi.TacticalCandidate.SIZE), 8);
            var actual = arena.allocate(JAVA_LONG);
            nativeFunctions()
                    .tactical()
                    .tacticalFindBest(handle(), NativeTactical.query(arena, query), out, capacity, actual);
            int size = Math.toIntExact(actual.get(JAVA_LONG, 0));
            var result = new ArrayList<Candidate>(size);
            for (int i = 0; i < size; ++i) {
                long offset = (long) i * NativeAbi.TacticalCandidate.SIZE;
                result.add(new Candidate(
                        Integer.toUnsignedLong(out.get(JAVA_INT, offset + NativeAbi.TacticalCandidate.REGION)),
                        NativeGeometry.readVec3(out, offset + NativeAbi.TacticalCandidate.POSITION),
                        out.get(JAVA_FLOAT, offset + NativeAbi.TacticalCandidate.SCORE),
                        out.get(JAVA_LONG, offset + NativeAbi.TacticalCandidate.VISIBLE_OBSERVER_COUNT)));
            }
            return List.copyOf(result);
        }
    }
    /** Configures native candidate scoring.
     * @param configure scoring builder
     * @return ordered native candidates */
    public List<Candidate> findBest(Consumer<TacticalQuerySetup> configure) {
        return findBest(TacticalQuery.configure(configure));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().tactical().tacticalDestroy(value);
    }
}
