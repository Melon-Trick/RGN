// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.util.BoundingBox;
import rgn.GroundRequest.Bounds;

/** Bounded collision capture shared by the Ground and Volume Paper fixtures. */
final class BlockSnapshot {
    record Region(int minX, int maxX, int floor, int ceiling, int minZ, int maxZ) {
        int area() {
            return (maxX - minX) * (maxZ - minZ);
        }

        int cellCount(int maximum) {
            long width = (long) maxX - minX;
            long height = (long) ceiling - floor;
            long depth = (long) maxZ - minZ;
            if (width <= 0 || height <= 0 || depth <= 0 || width > maximum / height / depth) {
                throw new IllegalArgumentException("Terrain capture exceeds its cell budget");
            }
            return (int) (width * height * depth);
        }

        boolean loaded(World world) {
            for (int x = minX >> 4; x <= (maxX - 1) >> 4; ++x) {
                for (int z = minZ >> 4; z <= (maxZ - 1) >> 4; ++z) {
                    if (!world.isChunkLoaded(x, z)) {
                        return false;
                    }
                }
            }
            return true;
        }
    }

    private final Region region;
    private final Material solid;
    private final boolean[] cells;

    private BlockSnapshot(Region region, Material solid, boolean[] cells) {
        this.region = region;
        this.solid = solid;
        this.cells = cells;
    }

    static BlockSnapshot capture(World world, Region region, Material solid, int maximumCells) {
        int count = region.cellCount(maximumCells);
        if (region.floor() < world.getMinHeight() || region.ceiling() > world.getMaxHeight() || !region.loaded(world)) {
            throw new IllegalStateException("Terrain coverage requires loaded chunks");
        }
        var cells = new boolean[count];
        int index = 0;
        for (int y = region.floor(); y < region.ceiling(); ++y) {
            for (int x = region.minX(); x < region.maxX(); ++x) {
                for (int z = region.minZ(); z < region.maxZ(); ++z) {
                    var block = world.getBlockAt(x, y, z);
                    var type = block.getType();
                    if (type != solid && !type.isAir()) {
                        throw new IllegalStateException("Unexpected block material: " + type);
                    }
                    var boxes = block.getCollisionShape().getBoundingBoxes();
                    boolean filled = type == solid;
                    if (filled ? boxes.size() != 1 || !isUnit(boxes.iterator().next()) : !boxes.isEmpty()) {
                        throw new IllegalStateException("Unexpected collision shape at " + x + "," + y + "," + z);
                    }
                    cells[index++] = filled;
                }
            }
        }
        // Capture owns the array directly. O(C) work and retained cells for
        // C blocks. Only the synthetic, caller-owned array needs a copy.
        return new BlockSnapshot(region, solid, cells);
    }

    static BlockSnapshot copy(Region region, Material solid, boolean[] cells) {
        if (cells.length != region.cellCount(Integer.MAX_VALUE)) {
            throw new IllegalArgumentException("Collision snapshot size");
        }
        return new BlockSnapshot(region, solid, cells.clone());
    }

    Region region() { return region; }
    int cellCount() { return cells.length; }

    FloorSupports floorSupports() {
        return new FloorSupports(region.maxX() - region.minX(), region.maxZ() - region.minZ(), cells);
    }

    boolean covers(Bounds box) {
        var low = box.minimum();
        var high = box.maximum();
        return low.x() >= region.minX() && high.x() <= region.maxX()
            && low.y() >= region.floor() && high.y() <= region.ceiling()
            && low.z() >= region.minZ() && high.z() <= region.maxZ();
    }

    boolean filled(int x, int y, int z) {
        int depth = region.maxZ() - region.minZ();
        return cells[(y - region.floor()) * region.area() + (x - region.minX()) * depth + z - region.minZ()];
    }

    // O(C) live lookups and O(1) scratch. Material equality certifies shape
    // equality for the full-block solid and air admitted by capture.
    boolean current(World world) {
        if (!region.loaded(world)) {
            return false;
        }
        int index = 0;
        for (int y = region.floor(); y < region.ceiling(); ++y) {
            for (int x = region.minX(); x < region.maxX(); ++x) {
                for (int z = region.minZ(); z < region.maxZ(); ++z) {
                    var type = world.getBlockAt(x, y, z).getType();
                    if (cells[index++] ? type != solid : !type.isAir()) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    private static boolean isUnit(BoundingBox box) {
        return box.getMinX() == 0 && box.getMinY() == 0 && box.getMinZ() == 0
            && box.getMaxX() == 1 && box.getMaxY() == 1 && box.getMaxZ() == 1;
    }
}
