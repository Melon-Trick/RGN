// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.OptionalDouble;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.entity.Player;
import org.bukkit.util.BoundingBox;

/** Live geometry for the flat, uniform ground model in the connected probe. */
final class PlayerGroundSurface {
    private PlayerGroundSurface() {}

    static OptionalDouble slipperiness(Player player, double range, int maximumCells) {
        return slipperiness(player.getWorld(), player.getBoundingBox().expand(range, 0, range), maximumCells);
    }

    static OptionalDouble slipperiness(World world, BoundingBox box, int maximumCells) {
        int minX = (int) Math.floor(box.getMinX());
        int maxX = (int) Math.floor(Math.nextDown(box.getMaxX()));
        int minZ = (int) Math.floor(box.getMinZ());
        int maxZ = (int) Math.floor(Math.nextDown(box.getMaxZ()));
        long width = (long) maxX - minX + 1;
        long depth = (long) maxZ - minZ + 1;
        if (width <= 0 || depth <= 0 || width > maximumCells / depth
            || maxX == Integer.MAX_VALUE || maxZ == Integer.MAX_VALUE) {
            return OptionalDouble.empty();
        }
        Material support = null;
        int y = (int) Math.floor(Math.nextDown(box.getMinY()));
        // O(C) floor checks for C columns under the expanded body, capped by
        // maximumCells. Storage is O(1); Paper's separate collision query has
        // work proportional to the bounded box and its collision candidates.
        for (int x = minX; x <= maxX; ++x) {
            for (int z = minZ; z <= maxZ; ++z) {
                if (!world.isChunkLoaded(x >> 4, z >> 4)) {
                    return OptionalDouble.empty();
                }
                var block = world.getBlockAt(x, y, z);
                var type = block.getType();
                var bounds = block.getBoundingBox();
                if (!type.isOccluding() || (support != null && support != type)
                    || bounds.getMinX() != x || bounds.getMaxX() != x + 1.0
                    || bounds.getMinZ() != z || bounds.getMaxZ() != z + 1.0
                    || bounds.getMaxY() != box.getMinY()) {
                    return OptionalDouble.empty();
                }
                support = type;
            }
        }
        return world.hasCollisionsIn(box) ? OptionalDouble.empty()
            : OptionalDouble.of(support.getSlipperiness());
    }
}
