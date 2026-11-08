// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import org.bukkit.Location;
import org.bukkit.World;
import org.bukkit.entity.Mannequin;
import org.bukkit.util.Vector;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.TickJourney.Body;
import rgn.minecraft.probe.TickJourney.Reading;

/** The Paper-controlled body used by the free-space and mixed fixtures. */
final class PaperMannequin implements Body {
    private final World world;
    private final Mannequin entity;

    PaperMannequin(World world, Vec3 position) {
        this.world = world;
        entity = world.spawn(new Location(world, position.x(), position.y(), position.z()), Mannequin.class, mannequin -> {
            mannequin.setPersistent(false);
            mannequin.setInvulnerable(true);
            mannequin.setImmovable(false);
            mannequin.setGravity(false);
        });
    }

    @Override
    public Reading read() {
        var value = PaperProbe.readBody(world, entity);
        if (!value.valid() || entity.hasGravity() || entity.isImmovable()) {
            throw new IllegalStateException("Paper body no longer matches the controller: " + value);
        }
        return value;
    }

    @Override
    public void drive(Vec3 delta) {
        entity.setVelocity(new Vector(delta.x(), delta.y(), delta.z()));
    }

    void remove() {
        entity.remove();
    }
}
