package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.query.corridor.CorridorGeometry;
import fr.vriege.beyondthestar.navigation.query.corridor.NavigationCorridorCell;
import fr.vriege.beyondthestar.navigation.world.TopologyPortal;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/** Complete owned path data, independent of native handles. Native creation validates structure,
 * not collision safety. Lists are immutable; identifiers preserve all 64 bits.
 *
 * @param summary route metrics and post-processing counters
 *
 * @param points complete waypoints
 *
 * @param samples clearance samples
 *
 * @param volumeRevisions volume provenance
 *
 * @param frameRevisions frame provenance
 *
 * @param portals portal occurrences
 *
 * @param spans shared topology selections
 *
 * @param discontinuities ordered provider-local links
 */
public record PathData(
        Summary summary,
        List<Point> points,
        List<Sample> samples,
        List<VolumeRevision> volumeRevisions,
        List<FrameRevision> frameRevisions,
        List<Portal> portals,
        List<Span> spans,
        List<Discontinuity> discontinuities) {
    /** Copies collections; native creation validates their geometric relationships. */
    public PathData {
        Objects.requireNonNull(summary);
        points = List.copyOf(points);
        samples = List.copyOf(samples);
        volumeRevisions = List.copyOf(volumeRevisions);
        frameRevisions = List.copyOf(frameRevisions);
        portals = List.copyOf(portals);
        spans = List.copyOf(spans);
        discontinuities = List.copyOf(discontinuities);
    }
    /** Configures a complete value without a terminal builder call.
     *
     * @param configure synchronous setup
     *
     * @return independent immutable value */
    public static PathData configure(Consumer<Setup> configure) {
        Setup setup = new Setup();
        Objects.requireNonNull(configure).accept(setup);
        return new PathData(
                setup.summary,
                setup.points,
                setup.samples,
                setup.revisions,
                setup.frames,
                setup.portals,
                setup.spans,
                setup.discontinuities);
    }
    /** Full waypoint metadata.
     *
     * @param position position
     *
     * @param voxel source voxel
     *
     * @param volume source volume
     *
     * @param direction travel direction
     *
     * @param facingDirection facing direction
     *
     * @param clearance available radius, possibly positive infinity
     *
     * @param curvature nonnegative curvature
     *
     * @param recommendedSpeed nonnegative speed
     *
     * @param referenceFrame frame identity */
    public record Point(
            Vec3 position,
            VoxelCoordinate voxel,
            long volume,
            Vec3 direction,
            Vec3 facingDirection,
            float clearance,
            float curvature,
            float recommendedSpeed,
            long referenceFrame) {
        /** Requires complete vector metadata. */
        public Point {
            Objects.requireNonNull(position);
            Objects.requireNonNull(voxel);
            Objects.requireNonNull(direction);
            Objects.requireNonNull(facingDirection);
        }
    }
    /** Clearance sample.
     *
     * @param center position
     *
     * @param voxel source voxel
     *
     * @param availableRadius available radius
     *
     * @param volume volume identity
     *
     * @param referenceFrame frame identity */
    public record Sample(Vec3 center, VoxelCoordinate voxel, float availableRadius, long volume, long referenceFrame) {
        /** Requires spatial data. */
        public Sample {
            Objects.requireNonNull(center);
            Objects.requireNonNull(voxel);
        }
    }
    /** Volume generation.
     *
     * @param volume identity
     *
     * @param revision generation */
    public record VolumeRevision(long volume, long revision) {}
    /** Frame generation and rigid transform.
     *
     * @param frame identity
     *
     * @param revision generation
     *
     * @param translation origin
     *
     * @param forward forward axis
     *
     * @param up up axis */
    public record FrameRevision(long frame, long revision, Vec3 translation, Vec3 forward, Vec3 up) {
        /** Requires complete transform data. */
        public FrameRevision {
            Objects.requireNonNull(translation);
            Objects.requireNonNull(forward);
            Objects.requireNonNull(up);
        }
    }
    /** Portal occurrence.
     *
     * @param from source node
     *
     * @param to destination node
     *
     * @param exit departure
     *
     * @param entry arrival
     *
     * @param traversalCost crossing cost
     *
     * @param userData opaque payload
     *
     * @param pathPoint waypoint index */
    public record Portal(
            long from, long to, Vec3 exit, Vec3 entry, float traversalCost, long userData, long pathPoint) {
        /** Uses the common topology portal contract.
         * @param portal directed connection
         * @param pathPoint path occurrence */
        public Portal(TopologyPortal portal, long pathPoint) {
            this(
                    portal.from(),
                    portal.to(),
                    portal.exit(),
                    portal.entry(),
                    portal.traversalCost(),
                    portal.userData(),
                    pathPoint);
        }
        /** Returns the common connection independent of its path occurrence.
         * @return topology portal */
        public TopologyPortal topology() {
            return new TopologyPortal(from, to, exit, entry, traversalCost, userData);
        }
        /** Requires endpoints. */
        public Portal {
            Objects.requireNonNull(exit);
            Objects.requireNonNull(entry);
        }
    }
    /** Explicit provider-local discontinuity.
     *
     * @param source build identity
     *
     * @param reference link identity
     *
     * @param entryPathPoint departure index
     *
     * @param exitPathPoint adjacent arrival index */
    public record Discontinuity(long source, long reference, long entryPathPoint, long exitPathPoint) {}
    /** Triangle indices into a full snapshot.
     *
     * @param a first vertex
     *
     * @param b second vertex
     *
     * @param c third vertex */
    public record Triangle(long a, long b, long c) {}
    /** Immutable snapshot, shareable between spans. No body clearance certificate is implied.
     *
     * @param domain navigation domain
     *
     * @param source build identity
     *
     * @param revision source generation
     *
     * @param referenceFrame frame identity
     *
     * @param frameRevision frame generation
     *
     * @param bakedAgentRadius baked radius
     *
     * @param bakedAgentHeight baked height
     *
     * @param bakedVerticalResolution raster resolution
     *
     * @param geometry surface or volume semantics
     *
     * @param vertices full vertex buffer
     *
     * @param triangles full triangle buffer
     *
     * @param cells ordered cells */
    public record Snapshot(
            long domain,
            long source,
            long revision,
            long referenceFrame,
            long frameRevision,
            float bakedAgentRadius,
            float bakedAgentHeight,
            float bakedVerticalResolution,
            CorridorGeometry geometry,
            List<Vec3> vertices,
            List<Triangle> triangles,
            List<NavigationCorridorCell> cells) {
        /** Copies collections without changing indices. */
        public Snapshot {
            Objects.requireNonNull(geometry);
            vertices = List.copyOf(vertices);
            triangles = List.copyOf(triangles);
            cells = List.copyOf(cells);
        }
    }
    /** Inclusive waypoint range backed by selected cells.
     *
     * @param snapshot retained value
     *
     * @param firstCell first selected cell
     *
     * @param cellCount selected count, or -1 for all remaining cells
     *
     * @param firstPathPoint first waypoint
     *
     * @param lastPathPoint last waypoint */
    public record Span(Snapshot snapshot, long firstCell, long cellCount, long firstPathPoint, long lastPathPoint) {
        /** Requires topology. */
        public Span {
            Objects.requireNonNull(snapshot);
        }
    }
    /** Post-processing work counters.
     *
     * @param rawPointCount initial count
     *
     * @param finalPointCount final count
     *
     * @param shortcutAttempts attempts
     *
     * @param acceptedShortcuts accepted shortcuts
     *
     * @param smoothingAttempts attempts
     *
     * @param acceptedSmoothSegments accepted smooth segments
     *
     * @param validationSamples sampled checks
     *
     * @param revertedToRawPath fallback used */
    public record PostProcess(
            long rawPointCount,
            long finalPointCount,
            long shortcutAttempts,
            long acceptedShortcuts,
            long smoothingAttempts,
            long acceptedSmoothSegments,
            long validationSamples,
            boolean revertedToRawPath) {
        /** No recorded post-processing. */
        public static final PostProcess EMPTY = new PostProcess(0, 0, 0, 0, 0, 0, 0, false);
    }
    /** Route metrics; counters are supplied, not recomputed during import.
     *
     * @param cost traversal cost
     *
     * @param length geometric length
     *
     * @param minimumClearance minimum available radius
     *
     * @param hierarchyLayer layer or -1 for absent
     *
     * @param expandedNodes search work
     *
     * @param lineOfSightChecks visibility work
     *
     * @param volumeRevision primary volume generation
     *
     * @param hierarchyExpandedNodes hierarchy work
     *
     * @param hierarchyFallback fallback used
     *
     * @param postProcess processing work */
    public record Summary(
            float cost,
            float length,
            float minimumClearance,
            int hierarchyLayer,
            long expandedNodes,
            long lineOfSightChecks,
            long volumeRevision,
            long hierarchyExpandedNodes,
            boolean hierarchyFallback,
            PostProcess postProcess) {
        /** Requires complete counters. */
        public Summary {
            Objects.requireNonNull(postProcess);
        }
        /** Empty route metrics. */
        public static final Summary EMPTY = new Summary(0, 0, 0, -1, 0, 0, 0, 0, false, PostProcess.EMPTY);
    }
    /** Fluent construction used by {@link #configure(Consumer)}. */
    public static final class Setup {
        private Summary summary = Summary.EMPTY;
        private List<Point> points = List.of();
        private List<Sample> samples = List.of();
        private List<VolumeRevision> revisions = List.of();
        private List<FrameRevision> frames = List.of();
        private List<Portal> portals = List.of();
        private List<Span> spans = List.of();
        private List<Discontinuity> discontinuities = List.of();

        private Setup() {}
        /** Sets metrics.
         * @param value metrics
         * @return this setup */
        public Setup summary(Summary value) {
            summary = Objects.requireNonNull(value);
            return this;
        }
        /** Sets waypoints.
         * @param value waypoints
         * @return this setup */
        public Setup points(List<Point> value) {
            points = List.copyOf(value);
            return this;
        }
        /** Sets clearance samples.
         * @param value samples
         * @return this setup */
        public Setup samples(List<Sample> value) {
            samples = List.copyOf(value);
            return this;
        }
        /** Sets volume provenance.
         * @param value generations
         * @return this setup */
        public Setup volumeRevisions(List<VolumeRevision> value) {
            revisions = List.copyOf(value);
            return this;
        }
        /** Sets frame provenance.
         * @param value generations
         * @return this setup */
        public Setup frameRevisions(List<FrameRevision> value) {
            frames = List.copyOf(value);
            return this;
        }
        /** Sets portals.
         * @param value crossings
         * @return this setup */
        public Setup portals(List<Portal> value) {
            portals = List.copyOf(value);
            return this;
        }
        /** Sets topology.
         * @param value selections
         * @return this setup */
        public Setup spans(List<Span> value) {
            spans = List.copyOf(value);
            return this;
        }
        /** Sets links.
         * @param value occurrences
         * @return this setup */
        public Setup discontinuities(List<Discontinuity> value) {
            discontinuities = List.copyOf(value);
            return this;
        }
    }
}
