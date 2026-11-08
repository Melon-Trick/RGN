// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.OptionalLong;
import java.util.function.BooleanSupplier;
import rgn.GroundHost.Validation;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Vec3;
import rgn.VolumeHost;

/** Conservative local queries over one captured set of full collision blocks. */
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
    public Validation validate(long body, Phase phase, Bounds reference, long availableWork) {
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
        // At most C cells for the
        // covered box, one credit per inspected cell and O(1) scratch. Once
        // both states occur, further reads cannot change the classification.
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
                        free = true;
                    }
                    if (free && solid) {
                        return new Classification(Status.READY, Region.MIXED, used);
                    }
                }
            }
        }
        return new Classification(Status.READY, solid ? Region.BLOCKED : Region.FREE, used);
    }

    static Vec3 add(Vec3 a, Vec3 b) {
        return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
    }

    private static int cell(double coordinate) {
        return (int) Math.floor(coordinate);
    }
}
