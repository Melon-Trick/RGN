// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.OptionalLong;
import java.util.function.BooleanSupplier;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.navigation.volume.VolumeHost;
import rgn.support.Status;

/** Conservative local queries over one captured set of collision blocks. */
final class VolumeTerrain implements VolumeHost, TickJourney.Collision {
    private final BlockSnapshot snapshot;
    private final BooleanSupplier current;
    private final Vec3 origin;
    private final Bounds shape;
    private final long body;

    VolumeTerrain(BlockSnapshot snapshot, BooleanSupplier current, Vec3 origin, Bounds hitbox, long body,
                  double trackingError) {
        this.snapshot = snapshot;
        this.current = current;
        this.origin = origin;
        this.body = body;
        var margin = new Vec3(trackingError, trackingError, trackingError);
        shape = new Bounds(TickJourney.subtract(hitbox.minimum(), margin), add(hitbox.maximum(), margin));
    }

    @Override
    public Bounds shape() { return shape; }

    @Override
    public int cellCount() { return snapshot.cellCount(); }

    @Override
    public boolean current() { return current.getAsBoolean(); }

    boolean owns(long candidate) { return body == candidate; }

    @Override
    public OptionalLong support() { return OptionalLong.empty(); }

    @Override
    public boolean coversShape(Bounds actual) {
        var low = shape.minimum();
        var high = shape.maximum();
        return actual.minimum().x() >= low.x() && actual.maximum().x() <= high.x()
            && actual.minimum().y() >= low.y() && actual.maximum().y() <= high.y()
            && actual.minimum().z() >= low.z() && actual.maximum().z() <= high.z();
    }

    @Override
    public Classification classify(Bounds bounds, long availableWork) {
        return scan(bounds, availableWork, true);
    }

    @Override
    public Validation validate(long body, MovementPhase phase, Bounds reference, long availableWork) {
        if (!owns(body) || phase.initial().support().isPresent() || phase.terminal().support().isPresent()) {
            return new Validation(Status.REFUSED, 0);
        }
        return sweptReference(reference, availableWork);
    }

    Validation sweptReference(Bounds reference, long availableWork) {
        return swept(bodyEnvelope(reference), availableWork);
    }

    boolean coversClosedReference(Bounds reference) {
        var box = bodyEnvelope(reference);
        var low = add(box.minimum(), origin);
        var high = add(box.maximum(), origin);
        var region = snapshot.region();
        // At a capture face the closed body can touch an uncaptured cell.
        return low.x() > region.minX() && high.x() < region.maxX()
            && low.y() > region.floor() && high.y() < region.ceiling()
            && low.z() > region.minZ() && high.z() < region.maxZ();
    }

    private Bounds bodyEnvelope(Bounds reference) {
        return new Bounds(add(reference.minimum(), shape.minimum()), add(reference.maximum(), shape.maximum()));
    }

    @Override
    public Validation swept(Bounds envelope, long availableWork) {
        return clearance(scan(envelope, availableWork, true));
    }

    Validation sweptAtContact(Bounds envelope, long availableWork) {
        return clearance(scan(envelope, availableWork, false));
    }

    private static Validation clearance(Classification query) {
        if (query.status() != Status.READY) {
            return new Validation(query.status(), query.work());
        }
        return new Validation(switch (query.region()) {
            case FREE -> Status.READY;
            case BLOCKED, MIXED -> Status.COLLISION;
            case UNKNOWN, MIXED_UNKNOWN -> Status.MISSING_DATA;
        }, query.work());
    }

    private Classification scan(Bounds local, long availableWork, boolean includeFaces) {
        var low = add(local.minimum(), origin);
        var high = add(local.maximum(), origin);
        if (!snapshot.covers(new Bounds(low, high))) {
            return new Classification(Status.READY, Region.UNKNOWN, 0);
        }
        var capture = snapshot.region();
        int minX = Math.max(capture.minX(), cell(includeFaces ? Math.nextDown(low.x()) : low.x()));
        int minY = Math.max(capture.floor(), cell(includeFaces ? Math.nextDown(low.y()) : low.y()));
        int minZ = Math.max(capture.minZ(), cell(includeFaces ? Math.nextDown(low.z()) : low.z()));
        int maxX = Math.min(capture.maxX() - 1, cell(includeFaces ? high.x() : Math.nextDown(high.x())));
        int maxY = Math.min(capture.ceiling() - 1, cell(includeFaces ? high.y() : Math.nextDown(high.y())));
        int maxZ = Math.min(capture.maxZ() - 1, cell(includeFaces ? high.z() : Math.nextDown(high.z())));
        boolean free = false;
        boolean solid = false;
        long used = 0;
        // At most C cells and B partial components, O(C+B) time with O(1)
        // scratch. Every cell and inspected component consumes one credit.
        for (int x = minX; x <= maxX; ++x) {
            for (int y = minY; y <= maxY; ++y) {
                for (int z = minZ; z <= maxZ; ++z) {
                    if (used == availableWork) {
                        return new Classification(Status.WORK_LIMIT, null, used);
                    }
                    ++used;
                    if (snapshot.filled(x, y, z)) {
                        solid = true;
                    } else {
                        boolean hit = false;
                        boolean covered = false;
                        var parts = snapshot.partial(x, y, z);
                        if (!parts.isEmpty()) {
                            var clippedLow = new Vec3(Math.max(0, low.x() - x), Math.max(0, low.y() - y),
                                Math.max(0, low.z() - z));
                            var clippedHigh = new Vec3(Math.min(1, high.x() - x), Math.min(1, high.y() - y),
                                Math.min(1, high.z() - z));
                            for (var part : parts) {
                                if (used == availableWork) {
                                    return new Classification(Status.WORK_LIMIT, null, used);
                                }
                                ++used;
                                if (intersects(part, clippedLow, clippedHigh, includeFaces)) {
                                    hit = true;
                                    if (contains(part, clippedLow, clippedHigh)) {
                                        covered = true;
                                        break;
                                    }
                                }
                            }
                        }
                        solid |= hit;
                        // A union may cover the clip even if no component
                        // contains it. Classify that conservatively as mixed.
                        free |= !covered;
                    }
                    if (free && solid) {
                        return new Classification(Status.READY, Region.MIXED, used);
                    }
                }
            }
        }
        return new Classification(Status.READY, solid ? Region.BLOCKED : Region.FREE, used);
    }

    private static boolean contains(Bounds part, Vec3 low, Vec3 high) {
        var a = part.minimum();
        var b = part.maximum();
        return a.x() <= low.x() && a.y() <= low.y() && a.z() <= low.z()
            && b.x() >= high.x() && b.y() >= high.y() && b.z() >= high.z();
    }

    private static boolean intersects(Bounds part, Vec3 low, Vec3 high, boolean includeFaces) {
        var a = part.minimum();
        var b = part.maximum();
        return includeFaces
            ? a.x() <= high.x() && b.x() >= low.x() && a.y() <= high.y() && b.y() >= low.y()
                && a.z() <= high.z() && b.z() >= low.z()
            : a.x() < high.x() && b.x() > low.x() && a.y() < high.y() && b.y() > low.y()
                && a.z() < high.z() && b.z() > low.z();
    }

    static Vec3 add(Vec3 a, Vec3 b) {
        return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
    }

    private static int cell(double coordinate) {
        return (int) Math.floor(coordinate);
    }
}
