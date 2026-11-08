// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Vec3;

/** Axis-aligned motion against the captured full and partial blocks. */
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
        // C cells and B partial boxes in this single-axis sweep. Expected
        // O(C+B) work with sparse cell lookups, one credit per visited cell
        // and box, and O(1) scratch. Exact face contact has no overlap volume.
        for (int x = cell(low.x()); x <= maxX; ++x) {
            for (int y = cell(low.y()); y <= maxY; ++y) {
                for (int z = cell(low.z()); z <= maxZ; ++z) {
                    if (used == availableWork) {
                        return new Travel(Status.WORK_LIMIT, 0, used);
                    }
                    ++used;
                    int face = axis == Axis.VERTICAL ? y : x;
                    if (terrain.filled(x, y, z)) {
                        allowed = constrain(minimum, maximum, face, face + 1.0, allowed);
                        if (Double.isNaN(allowed)) {
                            return new Travel(Status.COLLISION, 0, used);
                        }
                        continue;
                    }
                    for (var part : terrain.partial(x, y, z)) {
                        if (used == availableWork) {
                            return new Travel(Status.WORK_LIMIT, 0, used);
                        }
                        ++used;
                        if (transverseOverlap(axis, body, part, x, y, z)) {
                            allowed = constrain(minimum, maximum, face + axis.at(part.minimum()),
                                face + axis.at(part.maximum()), allowed);
                            if (Double.isNaN(allowed)) {
                                return new Travel(Status.COLLISION, 0, used);
                            }
                        }
                    }
                }
            }
        }
        return new Travel(Status.READY, allowed, used);
    }

    private static double constrain(double minimum, double maximum, double low, double high, double allowed) {
        if (maximum <= low) {
            return Math.min(allowed, low - maximum);
        }
        return minimum >= high ? Math.max(allowed, high - minimum) : Double.NaN;
    }

    private static boolean transverseOverlap(Axis axis, Bounds body, Bounds part, int x, int y, int z) {
        return body.minimum().z() < z + part.maximum().z() && body.maximum().z() > z + part.minimum().z()
            && (axis == Axis.VERTICAL
                ? body.minimum().x() < x + part.maximum().x() && body.maximum().x() > x + part.minimum().x()
                : body.minimum().y() < y + part.maximum().y() && body.maximum().y() > y + part.minimum().y());
    }

    private static int cell(double coordinate) {
        return (int) Math.floor(coordinate);
    }
}
