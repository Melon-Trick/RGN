// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import org.bukkit.Material;
import org.bukkit.entity.Player;
import rgn.minecraft.probe.PlayerJumpPrediction.Trace;

/** Constructs the isolated test scene and captures the geometry for its jump. */
final class PlayerJumpTerrain {
    private PlayerJumpTerrain() {}

    static Terrain capture(Player player, Trace envelope, double tolerance, int gapOffset, int gapColumns,
                           boolean obstructed, int maximumCells) {
        var world = player.getWorld();
        var start = envelope.initial().position();
        var last = envelope.steps().getLast().terminal().position();
        var body = player.getBoundingBox();
        var shape = Terrain.relative(body, start);
        var box = body.clone().expandDirectional(last.x() - start.x(), envelope.rise(), 0)
            .expand(tolerance, 0, tolerance);
        int floor = (int) Math.floor(Math.nextDown(box.getMinY()));
        var region = new Terrain.Region((int) Math.floor(box.getMinX()), (int) Math.ceil(box.getMaxX()), floor,
            (int) Math.ceil(box.getMaxY()), (int) Math.floor(box.getMinZ()), (int) Math.ceil(box.getMaxZ()));
        region.cellCount(maximumCells);
        if (floor < world.getMinHeight() || region.ceiling() > world.getMaxHeight() || !region.loaded(world)) {
            throw new IllegalStateException("Jump scene requires loaded geometry");
        }
        int x = (int) Math.floor(start.x());
        int z = (int) Math.floor(start.z());
        var material = world.getBlockAt(x, floor, z).getType();
        if (gapColumns > 0) {
            int gapBegin = Math.addExact(x, gapOffset);
            int gapEnd = Math.addExact(gapBegin, gapColumns);
            if (gapBegin <= body.getMaxX() || gapEnd >= region.maxX()
                || gapColumns <= body.getWidthX()) {
                throw new IllegalStateException("Jump gap must fit inside capture, beyond the departure footprint");
            }
            for (int cell = gapBegin; cell < gapEnd; ++cell) {
                for (int lateral = region.minZ(); lateral < region.maxZ(); ++lateral) {
                    var block = world.getBlockAt(cell, floor, lateral);
                    if (block.getType() != material) {
                        throw new IllegalStateException("Jump gap requires the expected floor material");
                    }
                    block.setType(Material.AIR, false);
                }
            }
        }
        if (obstructed) {
            var landing = envelope.steps().get(envelope.landingTick() - 1).terminal().position();
            var block = world.getBlockAt((int) Math.floor(landing.x()), floor + 1, z);
            if (!block.getType().isAir()) {
                throw new IllegalStateException("Jump obstruction requires air at reception");
            }
            block.setType(material, false);
        }
        return Terrain.capture(world, region, material, shape, player.getEntityId(), maximumCells);
    }
}
