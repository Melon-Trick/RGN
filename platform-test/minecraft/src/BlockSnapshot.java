// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.block.Block;
import org.bukkit.block.data.type.Slab;
import org.bukkit.block.data.type.Stairs;
import org.bukkit.util.BoundingBox;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Vec3;

/** Bounded collision capture shared by the Ground and Volume Paper fixtures. */
final class BlockSnapshot {
    record PartialCell(long firstSupport, List<Bounds> boxes) {}

    static final class CaptureFailure extends IllegalStateException {
        final Status status;

        CaptureFailure(Status status, String detail) {
            super(detail);
            this.status = status;
        }
    }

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
    private final Map<Integer, PartialCell> partial;

    private BlockSnapshot(Region region, Material solid, boolean[] cells, Map<Integer, PartialCell> partial) {
        this.region = region;
        this.solid = solid;
        this.cells = cells;
        this.partial = partial;
    }

    static BlockSnapshot capture(World world, Region region, Material solid, int maximumCells) {
        int count = region.cellCount(maximumCells);
        return capture(world, region, solid, count, -1);
    }

    static BlockSnapshot captureVolume(World world, Region region, Material solid, int maximumCells, int maximumBoxes) {
        if (maximumBoxes < 0) {
            throw new IllegalArgumentException("Negative shape box budget");
        }
        int count;
        try {
            count = region.cellCount(maximumCells);
        } catch (IllegalArgumentException error) {
            throw new CaptureFailure(Status.MEMORY_LIMIT, error.getMessage());
        }
        return capture(world, region, solid, count, maximumBoxes);
    }

    private static BlockSnapshot capture(World world, Region region, Material solid, int count, int remainingBoxes) {
        if (region.floor() < world.getMinHeight() || region.ceiling() > world.getMaxHeight() || !region.loaded(world)) {
            throw new CaptureFailure(Status.MISSING_DATA, "Terrain coverage requires loaded chunks");
        }
        var cells = new boolean[count];
        Map<Integer, PartialCell> partial = null;
        long nextSupport = (long) count + 1;
        int index = 0;
        for (int y = region.floor(); y < region.ceiling(); ++y) {
            for (int x = region.minX(); x < region.maxX(); ++x) {
                for (int z = region.minZ(); z < region.maxZ(); ++z) {
                    var block = world.getBlockAt(x, y, z);
                    var type = block.getType();
                    boolean filled = type == solid;
                    if (filled || air(type)) {
                        var boxes = block.getCollisionShape().getBoundingBoxes();
                        if (filled ? boxes.size() != 1 || !isUnit(boxes.iterator().next()) : !boxes.isEmpty()) {
                            throw new CaptureFailure(Status.UNSUPPORTED, "Unexpected collision shape at " + x + "," + y + "," + z);
                        }
                    } else {
                        if (remainingBoxes < 0 || !partialMaterial(block)) {
                            throw new CaptureFailure(Status.UNSUPPORTED, "Unexpected block material: " + type);
                        }
                        var boxes = block.getCollisionShape().getBoundingBoxes();
                        if (boxes.isEmpty()) {
                            throw new CaptureFailure(Status.UNSUPPORTED, "Partial block has no collision boxes: " + type);
                        }
                        if (boxes.size() > remainingBoxes) {
                            throw new CaptureFailure(Status.MEMORY_LIMIT, "Terrain capture exceeds its shape box budget");
                        }
                        var local = new ArrayList<Bounds>(boxes.size());
                        for (var box : boxes) {
                            if (!withinCell(box)) {
                                throw new CaptureFailure(Status.UNSUPPORTED, "Collision box leaves its owning block: " + type);
                            }
                            local.add(bounds(box));
                        }
                        if (partial == null) {
                            partial = new HashMap<>();
                        }
                        partial.put(index, new PartialCell(nextSupport, List.copyOf(local)));
                        nextSupport += local.size();
                        remainingBoxes -= local.size();
                    }
                    cells[index++] = filled;
                }
            }
        }
        // C cells and B partial boxes take O(C+B) work and retained storage.
        // Full and empty cells keep the compact array. Paper creates its own
        // per-block box collection before the retained box budget is checked.
        return new BlockSnapshot(region, solid, cells, partial == null ? Map.of() : partial);
    }

    static BlockSnapshot copy(Region region, Material solid, boolean[] cells) {
        if (cells.length != region.cellCount(Integer.MAX_VALUE)) {
            throw new IllegalArgumentException("Collision snapshot size");
        }
        return new BlockSnapshot(region, solid, cells.clone(), Map.of());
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
        return cells[index(x, y, z)];
    }

    List<Bounds> partial(int x, int y, int z) {
        var cell = partialCell(x, y, z);
        return cell == null ? List.of() : cell.boxes();
    }

    boolean hasPartial() { return !partial.isEmpty(); }

    PartialCell partialCell(int x, int y, int z) {
        return partial.isEmpty() ? null : partial.get(index(x, y, z));
    }

    private int index(int x, int y, int z) {
        int depth = region.maxZ() - region.minZ();
        return (y - region.floor()) * region.area() + (x - region.minX()) * depth + z - region.minZ();
    }

    // O(C+B) live checks and O(1) scratch apart from Paper's per-block
    // collection. Material equality suffices for the full solid and air.
    boolean current(World world) {
        if (!region.loaded(world)) {
            return false;
        }
        int index = 0;
        for (int y = region.floor(); y < region.ceiling(); ++y) {
            for (int x = region.minX(); x < region.maxX(); ++x) {
                for (int z = region.minZ(); z < region.maxZ(); ++z) {
                    var block = world.getBlockAt(x, y, z);
                    var boxes = partial.isEmpty() ? null : partial.get(index);
                    var type = block.getType();
                    if (boxes != null ? !samePartial(block, boxes.boxes()) : cells[index] ? type != solid : !air(type)) {
                        return false;
                    }
                    ++index;
                }
            }
        }
        return true;
    }

    private static boolean isUnit(BoundingBox box) {
        return box.getMinX() == 0 && box.getMinY() == 0 && box.getMinZ() == 0
            && box.getMaxX() == 1 && box.getMaxY() == 1 && box.getMaxZ() == 1;
    }

    private static boolean air(Material type) {
        return type == Material.AIR || type == Material.CAVE_AIR || type == Material.VOID_AIR;
    }

    private static boolean partialMaterial(Block block) {
        return switch (block.getBlockData()) {
            case Slab slab -> !slab.isWaterlogged();
            case Stairs stairs -> !stairs.isWaterlogged();
            default -> false;
        };
    }

    private static boolean samePartial(Block block, List<Bounds> expected) {
        if (!partialMaterial(block)) {
            return false;
        }
        var actual = block.getCollisionShape().getBoundingBoxes();
        if (actual.size() != expected.size()) {
            return false;
        }
        int index = 0;
        for (var box : actual) {
            var saved = expected.get(index++);
            if (box.getMinX() != saved.minimum().x() || box.getMinY() != saved.minimum().y()
                || box.getMinZ() != saved.minimum().z() || box.getMaxX() != saved.maximum().x()
                || box.getMaxY() != saved.maximum().y() || box.getMaxZ() != saved.maximum().z()) {
                return false;
            }
        }
        return true;
    }

    private static boolean withinCell(BoundingBox box) {
        return box.getMinX() >= 0 && box.getMinY() >= 0 && box.getMinZ() >= 0
            && box.getMaxX() <= 1 && box.getMaxY() <= 1 && box.getMaxZ() <= 1
            && box.getMinX() < box.getMaxX() && box.getMinY() < box.getMaxY() && box.getMinZ() < box.getMaxZ();
    }

    private static Bounds bounds(BoundingBox box) {
        return new Bounds(new Vec3(box.getMinX(), box.getMinY(), box.getMinZ()),
            new Vec3(box.getMaxX(), box.getMaxY(), box.getMaxZ()));
    }
}
