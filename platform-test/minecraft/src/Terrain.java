// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.util.BoundingBox;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.State;
import rgn.navigation.ground.GroundHost;
import rgn.support.Status;

/** One bounded, loaded slab of the fixture's supported block materials. */
final class Terrain implements GroundHost {
    record Support(Status status, long id, long work) {}

    private static final Vec3 REST = new Vec3(0, 0, 0);
    static final long SUPPORT = 1;
    private final Region region;
    private final BlockSnapshot snapshot;
    private final Bounds shape;
    private final Bounds contactShape;
    private final long body;
    private final FloorSupports supports;
    private final List<Triangle> triangles;
    private final List<Bounds> obstacles;
    private long validationCalls;

    Terrain(BlockSnapshot snapshot, Bounds shape, long body) {
        this.snapshot = snapshot;
        this.region = snapshot.region();
        contactShape = shape;
        this.shape = horizontalEnvelope(region, shape);
        this.body = body;
        supports = snapshot.floorSupports();
        if (snapshot.hasPartial()) {
            triangles = List.of();
            obstacles = List.of();
            return;
        }
        var triangles = new ArrayList<Triangle>();
        var obstacles = new ArrayList<Bounds>();
        for (int y = region.floor(); y < region.ceiling(); ++y) {
            for (int x = region.minX(); x < region.maxX(); ++x) {
                for (int z = region.minZ(); z < region.maxZ(); ++z) {
                    if (!snapshot.filled(x, y, z)) {
                        continue;
                    }
                    if (y == region.floor()) {
                        topFace(triangles, x, y + 1, z);
                    } else {
                        obstacles.add(new Bounds(new Vec3(x, y, z), new Vec3(x + 1, y + 1, z + 1)));
                    }
                }
            }
        }
        this.triangles = List.copyOf(triangles);
        this.obstacles = List.copyOf(obstacles);
    }

    static Terrain capture(World world, Region region, Material solid, Bounds shape, long body) {
        return capture(world, region, solid, shape, body, Integer.MAX_VALUE);
    }

    static Terrain capture(World world, Region region, Material solid, Bounds shape, long body, int maximumCells) {
        return new Terrain(BlockSnapshot.capture(world, region, solid, maximumCells), shape, body);
    }

    static Terrain fromSnapshot(Region region, Material solid, Bounds shape, long body, boolean[] cells) {
        return new Terrain(BlockSnapshot.copy(region, solid, cells), shape, body);
    }

    private static void topFace(List<Triangle> triangles, int x, int y, int z) {
        var a = new Vec3(x, y, z);
        var b = new Vec3(x, y, z + 1);
        var c = new Vec3(x + 1, y, z + 1);
        var d = new Vec3(x + 1, y, z);
        triangles.add(new Triangle(a, b, c));
        triangles.add(new Triangle(a, c, d));
    }

    boolean current(World world) {
        return snapshot.current(world);
    }

    Bounds shape() {
        return shape;
    }

    Bounds bodyAt(Vec3 position, boolean conservative) {
        return between(position, position, conservative ? shape : contactShape);
    }

    boolean covers(Bounds box) {
        return snapshot.covers(box);
    }

    boolean filled(int x, int y, int z) {
        return snapshot.filled(x, y, z);
    }

    List<Bounds> partial(int x, int y, int z) {
        return snapshot.partial(x, y, z);
    }

    boolean coversShape(Bounds actual) {
        return actual.minimum().x() >= shape.minimum().x()
            && actual.maximum().x() <= shape.maximum().x()
            && actual.minimum().z() >= shape.minimum().z()
            && actual.maximum().z() <= shape.maximum().z()
            && actual.minimum().y() == shape.minimum().y()
            && actual.maximum().y() == shape.maximum().y();
    }

    private static Bounds horizontalEnvelope(Region region, Bounds shape) {
        // Covers rounding when Paper builds a world-space box and the
        // binding subtracts the reference position within this region.
        double x = 2 * Math.ulp(Math.max(Math.abs((double) region.minX()), Math.abs((double) region.maxX())));
        double z = 2 * Math.ulp(Math.max(Math.abs((double) region.minZ()), Math.abs((double) region.maxZ())));
        var low = shape.minimum();
        var high = shape.maximum();
        return new Bounds(new Vec3(low.x() - x, low.y(), low.z() - z),
            new Vec3(high.x() + x, high.y(), high.z() + z));
    }

    List<Triangle> triangles() {
        return triangles;
    }

    long validationCalls() {
        return validationCalls;
    }

    int cellCount() {
        return snapshot.cellCount();
    }

    @Override
    public Sample sample(int polygon, Vec3 point, long availableWork) {
        if (snapshot.hasPartial()) {
            return new Sample(Status.UNSUPPORTED, null, 0);
        }
        if (availableWork == 0) {
            return new Sample(Status.WORK_LIMIT, null, 0);
        }
        int x = block(point.x());
        int z = block(point.z());
        if (!inside(x, z)) {
            return new Sample(Status.ABSENT, null, 1);
        }
        var position = new Vec3(point.x(), region.floor() + 1 - shape.minimum().y(), point.z());
        long support = supports.at(floorIndex(x, z));
        var state = support == 0 ? null : new State(position, REST, OptionalLong.of(support), 0);
        return new Sample(state == null ? Status.ABSENT : Status.READY, state, 1);
    }

    Support supportAt(Vec3 position, long availableWork) {
        return supportAt(bodyAt(position, false), availableWork);
    }

    long supportAt(Vec3 position) {
        var support = supportAt(position, snapshot.cellCount());
        if (support.status() != Status.READY && support.status() != Status.ABSENT) {
            throw new IllegalStateException("Cannot resolve sampled ground contact: " + support.status());
        }
        return support.id();
    }

    Support supportAt(Bounds bodyBox, long availableWork) {
        if (availableWork <= 0) {
            return new Support(Status.WORK_LIMIT, 0, 0);
        }
        var low = bodyBox.minimum();
        var high = bodyBox.maximum();
        int minX = block(low.x());
        int maxX = block(Math.nextDown(high.x()));
        int minZ = block(low.z());
        int maxZ = block(Math.nextDown(high.z()));
        if (!covers(bodyBox)) {
            return new Support(Status.MISSING_DATA, 0, 1);
        }
        int layer = block(Math.nextDown(low.y()));
        boolean fullHeight = low.y() == layer + 1.0;
        if (!fullHeight && !snapshot.hasPartial()) {
            return new Support(Status.ABSENT, 0, 1);
        }
        if (layer < region.floor()) {
            return new Support(Status.MISSING_DATA, 0, 1);
        }
        long used = 0;
        long id = 0;
        // The footprint reads C cells and B partial components at the foot
        // layer. Expected O(C+B) work with sparse lookups and O(1) scratch.
        // Full-cell labels remain disjoint from component IDs.
        for (int x = minX; x <= maxX; ++x) {
            for (int z = minZ; z <= maxZ; ++z) {
                if (used == availableWork) {
                    return new Support(Status.WORK_LIMIT, 0, used);
                }
                ++used;
                int label = fullHeight ? supports.at(cellIndex(x, layer, z)) : 0;
                if (label != 0) {
                    if (id != 0 && id != label) {
                        return new Support(Status.REFUSED, 0, used);
                    }
                    id = label;
                }
                var partial = snapshot.partialCell(x, layer, z);
                if (partial != null) {
                    for (int index = 0; index < partial.boxes().size(); ++index) {
                        if (used == availableWork) {
                            return new Support(Status.WORK_LIMIT, 0, used);
                        }
                        ++used;
                        var part = partial.boxes().get(index);
                        if (layer + part.maximum().y() == low.y()
                            && x + part.minimum().x() < high.x() && x + part.maximum().x() > low.x()
                            && z + part.minimum().z() < high.z() && z + part.maximum().z() > low.z()) {
                            long support = partial.firstSupport() + index;
                            if (id != 0 && id != support) {
                                return new Support(Status.REFUSED, 0, used);
                            }
                            id = support;
                        }
                    }
                }
            }
        }
        return new Support(id == 0 ? Status.ABSENT : Status.READY, id, Math.max(1, used));
    }

    @Override
    public Validation validate(long body, MovementPhase phase, Bounds reference, long availableWork) {
        if (phase.initial().support().orElse(0) != SUPPORT) {
            ++validationCalls;
            return new Validation(Status.REFUSED, 0);
        }
        return validateSurface(body, phase, reference, availableWork, false);
    }

    Validation validateConnectedSupport(long body, MovementPhase phase, Bounds reference, long availableWork) {
        return validateSurface(body, phase, reference, availableWork, true);
    }

    private Validation validateSurface(long body, MovementPhase phase, Bounds reference, long availableWork,
                                       boolean checkLabels) {
        ++validationCalls;
        if (snapshot.hasPartial()) {
            return new Validation(Status.UNSUPPORTED, 0);
        }
        var support = phase.initial().support();
        if (body != this.body || phase.contact() != Contact.CONTINUOUS_SUPPORT || support.isEmpty()
            || !support.equals(phase.terminal().support())
            || phase.initial().position().y() != phase.terminal().position().y()) {
            return new Validation(Status.REFUSED, 0);
        }
        double supportHeight = region.floor() + 1.0;
        if (reference.minimum().y() + shape.minimum().y() < Math.nextDown(supportHeight)
            || reference.maximum().y() + shape.minimum().y() > Math.nextUp(supportHeight)) {
            return new Validation(Status.REFUSED, 0);
        }
        return swept(new Bounds(add(reference.minimum(), shape.minimum()),
            add(reference.maximum(), shape.maximum())), availableWork, checkLabels ? support : OptionalLong.empty());
    }

    Validation swept(Bounds envelope, long availableWork) {
        return swept(envelope, availableWork, OptionalLong.empty());
    }

    private Validation swept(Bounds envelope, long availableWork, OptionalLong support) {
        if (snapshot.hasPartial()) {
            return new Validation(Status.UNSUPPORTED, 0);
        }
        var low = envelope.minimum();
        var high = envelope.maximum();
        int minX = block(low.x());
        int maxX = block(Math.nextDown(high.x()));
        int minZ = block(low.z());
        int maxZ = block(Math.nextDown(high.z()));
        if (!inside(minX, minZ) || !inside(maxX, maxZ) || low.y() < region.floor()
            || high.y() > region.ceiling()) {
            return new Validation(Status.MISSING_DATA, 0);
        }
        long used = 0;
        for (int x = minX; x <= maxX; ++x) {
            for (int z = minZ; z <= maxZ; ++z) {
                if (used == availableWork) {
                    return new Validation(Status.WORK_LIMIT, used);
                }
                ++used;
                if (!floorAt(x, z) || support.isPresent() && supports.at(floorIndex(x, z)) != support.orElseThrow()) {
                    return new Validation(Status.REFUSED, used);
                }
            }
        }
        for (var obstacle : obstacles) {
            if (used == availableWork) {
                return new Validation(Status.WORK_LIMIT, used);
            }
            ++used;
            if (overlaps(envelope, obstacle)) {
                return new Validation(Status.COLLISION, used);
            }
        }
        return new Validation(Status.READY, used);
    }

    boolean owns(long body) {
        return this.body == body;
    }

    boolean coversReference(Bounds reference) {
        return covers(new Bounds(add(reference.minimum(), shape.minimum()),
            add(reference.maximum(), shape.maximum())));
    }

    private boolean inside(int x, int z) {
        return x >= region.minX() && x < region.maxX() && z >= region.minZ() && z < region.maxZ();
    }

    private boolean floorAt(int x, int z) {
        return snapshot.filled(x, region.floor(), z);
    }

    private int cellIndex(int x, int y, int z) {
        return (y - region.floor()) * region.area() + floorIndex(x, z);
    }

    private int floorIndex(int x, int z) {
        return (x - region.minX()) * (region.maxZ() - region.minZ()) + z - region.minZ();
    }

    static Bounds relative(BoundingBox box, Vec3 point) {
        return new Bounds(new Vec3(box.getMinX() - point.x(), box.getMinY() - point.y(),
            box.getMinZ() - point.z()), new Vec3(box.getMaxX() - point.x(),
            box.getMaxY() - point.y(), box.getMaxZ() - point.z()));
    }

    static Bounds between(Vec3 a, Vec3 b, Bounds shape) {
        var low = new Vec3(Math.min(a.x(), b.x()), Math.min(a.y(), b.y()), Math.min(a.z(), b.z()));
        var high = new Vec3(Math.max(a.x(), b.x()), Math.max(a.y(), b.y()), Math.max(a.z(), b.z()));
        return new Bounds(add(low, shape.minimum()), add(high, shape.maximum()));
    }

    static double gap(Bounds a, Bounds b) {
        double x = gap(a.minimum().x(), a.maximum().x(), b.minimum().x(), b.maximum().x());
        double y = gap(a.minimum().y(), a.maximum().y(), b.minimum().y(), b.maximum().y());
        double z = gap(a.minimum().z(), a.maximum().z(), b.minimum().z(), b.maximum().z());
        return Math.hypot(Math.hypot(x, y), z);
    }

    private static double gap(double a, double b, double c, double d) {
        return Math.max(0, Math.max(c - b, a - d));
    }

    private static Vec3 add(Vec3 a, Vec3 b) {
        return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
    }

    private static int block(double value) {
        return (int) Math.floor(value);
    }

    private static boolean overlaps(Bounds a, Bounds b) {
        return a.minimum().x() < b.maximum().x() && a.maximum().x() > b.minimum().x()
            && a.minimum().y() < b.maximum().y() && a.maximum().y() > b.minimum().y()
            && a.minimum().z() < b.maximum().z() && a.maximum().z() > b.minimum().z();
    }
}
