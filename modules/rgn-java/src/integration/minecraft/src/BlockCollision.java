// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Vec3;

/** Axis-aligned motion against the full blocks in one captured terrain. */
final class BlockCollision {
    enum Axis {
        VERTICAL,
        FORWARD;

        Vec3 shift(Vec3 point, double distance) {
            return this == VERTICAL ? new Vec3(point.x(), point.y() + distance, point.z())
                : new Vec3(point.x() + distance, point.y(), point.z());
        }

        double at(Vec3 point) {
            return this == VERTICAL ? point.y() : point.x();
        }
    }

    record Travel(Status status, double distance, long work) {}

    private BlockCollision() {}

    static Travel clip(Terrain terrain, Axis axis, Bounds body, double requested, long availableWork) {
        var low = axis.shift(body.minimum(), Math.min(requested, 0));
        var high = axis.shift(body.maximum(), Math.max(requested, 0));
        if (!terrain.covers(new Bounds(low, high))) {
            return new Travel(Status.MISSING_DATA, 0, 0);
        }
        double minimum = axis.at(body.minimum());
        double maximum = axis.at(body.maximum());
        double allowed = requested;
        long used = 0;
        int maxX = cell(Math.nextDown(high.x()));
        int maxY = cell(Math.nextDown(high.y()));
        int maxZ = cell(Math.nextDown(high.z()));
        // C cells in this single-axis sweep. O(C) work, one credit per
        // cell and O(1) scratch. Exact face contact has no overlap volume.
        for (int x = cell(low.x()); x <= maxX; ++x) {
            for (int y = cell(low.y()); y <= maxY; ++y) {
                for (int z = cell(low.z()); z <= maxZ; ++z) {
                    if (used == availableWork) {
                        return new Travel(Status.WORK_LIMIT, 0, used);
                    }
                    ++used;
                    if (!terrain.filled(x, y, z)) {
                        continue;
                    }
                    int face = axis == Axis.VERTICAL ? y : x;
                    if (maximum <= face) {
                        allowed = Math.min(allowed, face - maximum);
                    } else if (minimum >= face + 1.0) {
                        allowed = Math.max(allowed, face + 1.0 - minimum);
                    } else {
                        return new Travel(Status.COLLISION, 0, used);
                    }
                }
            }
        }
        return new Travel(Status.READY, allowed, used);
    }

    private static int cell(double coordinate) {
        return (int) Math.floor(coordinate);
    }
}
