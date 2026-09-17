package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.query.PathData.Discontinuity;
import fr.vriege.beyondthestar.navigation.query.PathData.FrameRevision;
import fr.vriege.beyondthestar.navigation.query.PathData.Point;
import fr.vriege.beyondthestar.navigation.query.PathData.Portal;
import fr.vriege.beyondthestar.navigation.query.PathData.PostProcess;
import fr.vriege.beyondthestar.navigation.query.PathData.Sample;
import fr.vriege.beyondthestar.navigation.query.PathData.Snapshot;
import fr.vriege.beyondthestar.navigation.query.PathData.Span;
import fr.vriege.beyondthestar.navigation.query.PathData.Summary;
import fr.vriege.beyondthestar.navigation.query.PathData.Triangle;
import fr.vriege.beyondthestar.navigation.query.PathData.VolumeRevision;
import fr.vriege.beyondthestar.navigation.query.corridor.CorridorGeometry;
import fr.vriege.beyondthestar.navigation.query.corridor.NavigationCorridorCell;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.IdentityHashMap;
import java.util.List;
import java.util.Map;
import java.util.function.BiConsumer;
import java.util.function.Function;

/** Complete Path value marshalling. No planning or geometry processing occurs here. */
public final class NativePathData {
    private NativePathData() {}

    private record Codec<T>(int size, BiConsumer<Cursor, T> write, Function<Cursor, T> read) {}

    private static <T> Codec<T> codec(int size, BiConsumer<Cursor, T> write, Function<Cursor, T> read) {
        return new Codec<>(size, write, read);
    }

    private static final Codec<Vec3> VECTOR = codec(12, Cursor::vector, Cursor::vector);
    private static final Codec<Point> POINT = codec(
            NativeAbi.PathDataPoint.SIZE,
            (c, p) -> {
                c.vector(p.position());
                c.voxel(p.voxel());
                c.longValue(p.volume());
                c.vector(p.direction());
                c.vector(p.facingDirection());
                c.floatValue(p.clearance());
                c.floatValue(p.curvature());
                c.floatValue(p.recommendedSpeed());
                c.integer(0);
                c.longValue(p.referenceFrame());
            },
            c -> {
                var position = c.vector();
                var voxel = c.voxel();
                long volume = c.longValue();
                var direction = c.vector();
                var facing = c.vector();
                float radius = c.floatValue(), curvature = c.floatValue(), speed = c.floatValue();
                c.integer();
                return new Point(position, voxel, volume, direction, facing, radius, curvature, speed, c.longValue());
            });
    private static final Codec<Sample> SAMPLE = codec(
            NativeAbi.PathDataSample.SIZE,
            (c, p) -> {
                c.vector(p.center());
                c.voxel(p.voxel());
                c.floatValue(p.availableRadius());
                c.integer(0);
                c.longValue(p.volume());
                c.longValue(p.referenceFrame());
            },
            c -> {
                var center = c.vector();
                var voxel = c.voxel();
                float radius = c.floatValue();
                c.integer();
                return new Sample(center, voxel, radius, c.longValue(), c.longValue());
            });
    private static final Codec<VolumeRevision> REVISION = codec(
            NativeAbi.PathDataRevision.SIZE,
            (c, r) -> {
                c.longValue(r.volume());
                c.longValue(r.revision());
            },
            c -> new VolumeRevision(c.longValue(), c.longValue()));
    private static final Codec<FrameRevision> FRAME = codec(
            NativeAbi.PathDataFrame.SIZE,
            (c, r) -> {
                c.longValue(r.frame());
                c.longValue(r.revision());
                c.vector(r.translation());
                c.vector(r.forward());
                c.vector(r.up());
                c.integer(0);
            },
            c -> {
                var r = new FrameRevision(c.longValue(), c.longValue(), c.vector(), c.vector(), c.vector());
                c.integer();
                return r;
            });
    private static final Codec<Portal> PORTAL = codec(
            NativeAbi.PathDataPortal.SIZE,
            (c, p) -> {
                c.longValue(p.from());
                c.longValue(p.to());
                c.vector(p.exit());
                c.vector(p.entry());
                c.floatValue(p.traversalCost());
                c.integer(0);
                c.longValue(p.userData());
                c.longValue(p.pathPoint());
            },
            c -> {
                long from = c.longValue(), to = c.longValue();
                var exit = c.vector();
                var entry = c.vector();
                float cost = c.floatValue();
                c.integer();
                return new Portal(from, to, exit, entry, cost, c.longValue(), c.longValue());
            });
    private static final Codec<Discontinuity> LINK = codec(
            NativeAbi.PathDataDiscontinuity.SIZE,
            (c, d) -> {
                c.longValue(d.source());
                c.longValue(d.reference());
                c.longValue(d.entryPathPoint());
                c.longValue(d.exitPathPoint());
            },
            c -> new Discontinuity(c.longValue(), c.longValue(), c.longValue(), c.longValue()));
    private static final Codec<Triangle> TRIANGLE = codec(
            NativeAbi.Size.CORRIDOR_TRIANGLE,
            (c, t) -> {
                c.longValue(t.a());
                c.longValue(t.b());
                c.longValue(t.c());
            },
            c -> new Triangle(c.longValue(), c.longValue(), c.longValue()));
    private static final Codec<NavigationCorridorCell> CELL = codec(
            NativeAbi.Size.CORRIDOR_CELL,
            (c, v) -> {
                c.longValue(v.reference());
                c.longValue(v.firstVertex());
                c.longValue(v.boundaryVertexCount());
                c.longValue(v.vertexCount());
                c.longValue(v.firstTriangle());
                c.longValue(v.triangleCount());
                c.integer(v.transition() ? 1 : 0);
                c.integer(0);
            },
            c -> {
                var v = new NavigationCorridorCell(
                        c.longValue(),
                        c.longValue(),
                        c.longValue(),
                        c.longValue(),
                        c.longValue(),
                        c.longValue(),
                        c.integer() != 0);
                c.integer();
                return v;
            });
    private static final Codec<Snapshot> SNAPSHOT = codec(
            NativeAbi.PathDataSnapshot.SIZE,
            (c, s) -> {
                c.longValue(s.domain());
                c.longValue(s.source());
                c.longValue(s.revision());
                c.longValue(s.referenceFrame());
                c.longValue(s.frameRevision());
                c.floatValue(s.bakedAgentRadius());
                c.floatValue(s.bakedAgentHeight());
                c.floatValue(s.bakedVerticalResolution());
                c.integer(s.geometry().ordinal());
                c.array(s.vertices(), VECTOR);
                c.array(s.triangles(), TRIANGLE);
                c.array(s.cells(), CELL);
            },
            c -> new Snapshot(
                    c.longValue(),
                    c.longValue(),
                    c.longValue(),
                    c.longValue(),
                    c.longValue(),
                    c.floatValue(),
                    c.floatValue(),
                    c.floatValue(),
                    CorridorGeometry.fromNative(c.integer()),
                    c.array(VECTOR),
                    c.array(TRIANGLE),
                    c.array(CELL)));
    private static final Codec<Span> SPAN = codec(
            NativeAbi.PathDataSpan.SIZE,
            (c, s) -> {
                c.address(c.context.snapshots.computeIfAbsent(s.snapshot(), key -> {
                    var memory = c.context.arena.allocate(SNAPSHOT.size, 8);
                    SNAPSHOT.write.accept(new Cursor(memory, c.context), key);
                    return memory;
                }));
                c.longValue(s.firstCell());
                c.longValue(s.cellCount());
                c.longValue(s.firstPathPoint());
                c.longValue(s.lastPathPoint());
            },
            c -> {
                var pointer = c.address();
                var snapshot = c.context.captured.computeIfAbsent(
                        pointer.address(),
                        key -> SNAPSHOT.read.apply(new Cursor(capturedBuffer(pointer, SNAPSHOT.size), c.context)));
                return new Span(snapshot, c.longValue(), c.longValue(), c.longValue(), c.longValue());
            });

    private static void writeSummary(Cursor c, Summary s) {
        c.floatValue(s.cost());
        c.floatValue(s.length());
        c.floatValue(s.minimumClearance());
        c.integer(s.hierarchyLayer());
        c.longValue(s.expandedNodes());
        c.longValue(s.lineOfSightChecks());
        c.longValue(s.volumeRevision());
        c.longValue(s.hierarchyExpandedNodes());
        c.integer(s.hierarchyFallback() ? 1 : 0);
        c.integer(0);
        var p = s.postProcess();
        c.longValue(p.rawPointCount());
        c.longValue(p.finalPointCount());
        c.longValue(p.shortcutAttempts());
        c.longValue(p.acceptedShortcuts());
        c.longValue(p.smoothingAttempts());
        c.longValue(p.acceptedSmoothSegments());
        c.longValue(p.validationSamples());
        c.longValue(p.revertedToRawPath() ? 1 : 0);
    }

    private static Summary readSummary(Cursor c) {
        float cost = c.floatValue(), length = c.floatValue(), radius = c.floatValue();
        int layer = c.integer();
        long expanded = c.longValue(), los = c.longValue(), revision = c.longValue(), hierarchy = c.longValue();
        boolean fallback = c.integer() != 0;
        c.integer();
        var post = new PostProcess(
                c.longValue(),
                c.longValue(),
                c.longValue(),
                c.longValue(),
                c.longValue(),
                c.longValue(),
                c.longValue(),
                c.longValue() != 0);
        return new Summary(cost, length, radius, layer, expanded, los, revision, hierarchy, fallback, post);
    }

    public static MemorySegment write(Arena arena, PathData data) {
        var memory = NativeMemory.structure(arena, NativeAbi.PathData.SIZE);
        var c = new Cursor(memory, new Context(arena));
        c.offset = 8;
        writeSummary(c, data.summary());
        c.array(data.points(), POINT);
        c.array(data.samples(), SAMPLE);
        c.array(data.volumeRevisions(), REVISION);
        c.array(data.frameRevisions(), FRAME);
        c.array(data.portals(), PORTAL);
        c.array(data.spans(), SPAN);
        c.array(data.discontinuities(), LINK);
        return memory;
    }

    public static PathData capture(NativeFunctions runtime, MemorySegment path) {
        try (var arena = Arena.ofConfined()) {
            var memory = NativeMemory.structure(arena, NativeAbi.PathData.SIZE);
            var owner = runtime.pathCaptureData(path, memory, arena);
            try {
                var c = new Cursor(memory, new Context(arena));
                c.offset = 8;
                return new PathData(
                        readSummary(c),
                        c.array(POINT),
                        c.array(SAMPLE),
                        c.array(REVISION),
                        c.array(FRAME),
                        c.array(PORTAL),
                        c.array(SPAN),
                        c.array(LINK));
            } finally {
                runtime.pathDataDestroy(owner);
            }
        }
    }

    // Only buffers returned by the retained native capture reach this helper.
    @SuppressWarnings("restricted")
    private static MemorySegment capturedBuffer(MemorySegment pointer, long bytes) {
        if (pointer.address() == 0 || bytes < 0) throw new IllegalStateException("invalid captured path buffer");
        return pointer.reinterpret(bytes);
    }

    private static final class Context {
        final Arena arena;
        final Map<Snapshot, MemorySegment> snapshots = new IdentityHashMap<>();
        final Map<Long, Snapshot> captured = new HashMap<>();

        Context(Arena arena) {
            this.arena = arena;
        }
    }
    /** C natural alignment, checked against emitted native sizes and field offsets. */
    private static final class Cursor {
        final MemorySegment memory;
        final Context context;
        long offset;

        Cursor(MemorySegment memory, Context context) {
            this.memory = memory;
            this.context = context;
        }

        long next(int bytes) {
            offset = (offset + bytes - 1) & -bytes;
            long result = offset;
            offset += bytes;
            return result;
        }

        void longValue(long v) {
            memory.set(JAVA_LONG, next(8), v);
        }

        long longValue() {
            return memory.get(JAVA_LONG, next(8));
        }

        void integer(int v) {
            memory.set(JAVA_INT, next(4), v);
        }

        int integer() {
            return memory.get(JAVA_INT, next(4));
        }

        void floatValue(float v) {
            memory.set(JAVA_FLOAT, next(4), v);
        }

        float floatValue() {
            return memory.get(JAVA_FLOAT, next(4));
        }

        void address(MemorySegment v) {
            memory.set(ADDRESS, next(8), v);
        }

        MemorySegment address() {
            return memory.get(ADDRESS, next(8));
        }

        void vector(Vec3 v) {
            floatValue(v.x());
            floatValue(v.y());
            floatValue(v.z());
        }

        Vec3 vector() {
            return new Vec3(floatValue(), floatValue(), floatValue());
        }

        void voxel(VoxelCoordinate v) {
            integer(v.x());
            integer(v.y());
            integer(v.z());
        }

        VoxelCoordinate voxel() {
            return new VoxelCoordinate(integer(), integer(), integer());
        }

        <T> void array(List<T> values, Codec<T> codec) {
            longValue(values.size());
            if (values.isEmpty()) {
                address(MemorySegment.NULL);
                return;
            }
            var data = context.arena.allocate(Math.multiplyExact((long) values.size(), codec.size), 8);
            address(data);
            for (int i = 0; i < values.size(); i++)
                codec.write.accept(new Cursor(data.asSlice((long) i * codec.size, codec.size), context), values.get(i));
        }

        <T> List<T> array(Codec<T> codec) {
            int count = Math.toIntExact(longValue());
            var pointer = address();
            if (count < 0) throw new IllegalStateException("invalid native path count");
            if (count == 0) return List.of();
            var data = capturedBuffer(pointer, Math.multiplyExact((long) count, codec.size));
            var result = new ArrayList<T>(count);
            for (int i = 0; i < count; i++)
                result.add(codec.read.apply(new Cursor(data.asSlice((long) i * codec.size, codec.size), context)));
            return List.copyOf(result);
        }
    }
}
