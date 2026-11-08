// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.entity.Player;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.PlayerJumpPrediction.Trace;

/** Constructs the isolated test scene and captures the geometry for its jump. */
final class PlayerJumpTerrain {
    record Scene(int gapOffset, int gapColumns, int receptionHeight, boolean obstructed, double forwardMargin) {
        Scene {
            if (gapColumns < 0 || (receptionHeight != 0 && gapColumns == 0)
                || !Double.isFinite(forwardMargin) || forwardMargin < 0) {
                throw new IllegalArgumentException("Invalid jump scene geometry");
            }
        }
    }

    private PlayerJumpTerrain() {}

    static Terrain capture(Player player, Trace envelope, double tolerance, Scene scene, int maximumCells) {
        var world = player.getWorld();
        var start = envelope.initial().position();
        var last = envelope.steps().getLast().terminal().position();
        var body = player.getBoundingBox();
        var shape = Terrain.relative(body, start);
        var box = body.clone().expandDirectional(last.x() - start.x() + scene.forwardMargin(), envelope.rise(), 0)
            .expand(tolerance, 0, tolerance);
        int floor = (int) Math.floor(Math.nextDown(box.getMinY()));
        int lowerFloor = Math.addExact(floor, Math.min(scene.receptionHeight(), 0));
        var region = new Region((int) Math.floor(box.getMinX()), (int) Math.ceil(box.getMaxX()), lowerFloor,
            (int) Math.ceil(box.getMaxY()), (int) Math.floor(box.getMinZ()), (int) Math.ceil(box.getMaxZ()));
        region.cellCount(maximumCells);
        if (lowerFloor < world.getMinHeight() || region.ceiling() > world.getMaxHeight() || !region.loaded(world)) {
            throw new IllegalStateException("Jump scene requires loaded geometry");
        }
        int x = (int) Math.floor(start.x());
        int z = (int) Math.floor(start.z());
        var material = world.getBlockAt(x, floor, z).getType();
        if (scene.gapColumns() > 0) {
            int gapBegin = Math.addExact(x, scene.gapOffset());
            int gapEnd = Math.addExact(gapBegin, scene.gapColumns());
            if (gapBegin <= body.getMaxX() || gapEnd >= region.maxX()
                || scene.gapColumns() <= body.getWidthX()) {
                throw new IllegalStateException("Jump gap must fit inside capture, beyond the departure footprint");
            }
            if (scene.receptionHeight() == 0) {
                replaceLayer(world, region, gapBegin, gapEnd, floor, material, Material.AIR);
            } else if (scene.receptionHeight() == 1) {
                replaceLayer(world, region, gapBegin, gapEnd, floor, material, Material.AIR);
                replaceLayer(world, region, gapEnd, region.maxX(), floor + 1, Material.AIR, material);
                if (scene.obstructed()) {
                    replaceLayer(world, region, gapEnd, gapEnd + 1, floor + 2, Material.AIR, material);
                }
            } else if (scene.receptionHeight() == -1 && !scene.obstructed()) {
                replaceLayer(world, region, gapBegin, region.maxX(), floor, material, Material.AIR);
                replaceLayer(world, region, region.minX(), gapBegin, lowerFloor, Material.DIRT, material);
                replaceLayer(world, region, gapBegin, gapEnd, lowerFloor, Material.DIRT, Material.AIR);
                replaceLayer(world, region, gapEnd, region.maxX(), lowerFloor, Material.DIRT, material);
            } else {
                throw new IllegalStateException("Jump scene height is outside the stock full-block fixture");
            }
        }
        if (scene.obstructed() && scene.receptionHeight() == 0) {
            var landing = envelope.steps().get(envelope.landingTick() - 1).terminal().position();
            // Leave the top face of the receiving floor exposed. Placing
            // the obstruction at foot height can remove the support label
            // before the native body sweep has a chance to test collision.
            int obstructionY = floor + 2;
            if (obstructionY >= region.ceiling() || landing.y() + shape.maximum().y() <= obstructionY) {
                throw new IllegalStateException("The coplanar jump obstruction must intersect the landing body");
            }
            var block = world.getBlockAt((int) Math.floor(landing.x()), obstructionY, z);
            if (!block.getType().isAir()) {
                throw new IllegalStateException("Jump obstruction requires air at reception");
            }
            block.setType(material, false);
        }
        return Terrain.capture(world, region, material, shape, player.getEntityId(), maximumCells);
    }

    private static void replaceLayer(World world, Region region, int start, int end, int y,
                                     Material expected, Material replacement) {
        if (y < region.floor() || y >= region.ceiling()) {
            throw new IllegalStateException("Jump scene edits exceed the captured height");
        }
        for (int x = start; x < end; ++x) {
            for (int z = region.minZ(); z < region.maxZ(); ++z) {
                var block = world.getBlockAt(x, y, z);
                if (expected.isAir() ? !block.getType().isAir() : block.getType() != expected) {
                    throw new IllegalStateException("Jump scene requires the expected block at " + x + "," + y + "," + z);
                }
                block.setType(replacement, false);
            }
        }
    }
}
