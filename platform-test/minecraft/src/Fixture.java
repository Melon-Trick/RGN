// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

final class Fixture {
    static final Region REGION = new Region(2, 14, 79, 84, 3, 13);
    static final Vec3 START = new Vec3(4.5, 80, 8.5);
    static final Vec3 GOAL = new Vec3(10.5, 80, 8.5);
    static final Vec3 ZERO = new Vec3(0, 0, 0);
    static final Vec3 GRAVITY = new Vec3(0, -.08, 0);
    static final int DURATION = 120;
    static final double POSITION_ERROR = .015;
    static final double VELOCITY_ERROR = .012;
    static final double STOP_ERROR = .003;
    static final Limits LIMITS = new Limits(8_000_000, 1 << 18, 1 << 24, 1 << 22, 1 << 20, 1024,
        1 << 22, 1024, 2048, 1 << 22, 1 << 20, 1 << 18, 64, 1 << 20, 1 << 20, 1 << 18, 4);

    private Fixture() {}

    static CubicMovement motion(int duration) {
        return new CubicMovement(new Revision(1, 1), .10, .01, 12, duration, 12, duration,
            1, 0, 0, MovementMetric.SPATIAL, Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED);
    }

    static GroundRequest request(Terrain terrain, Observation observed) {
        var settings = new Settings(SearchStrategy.A_STAR, 1, 1, POSITION_ERROR, VELOCITY_ERROR, 0, 1);
        return new GroundRequest(observed.source(), new Revision(2, observed.source().revision()),
            observed.body(), mesh(terrain, REGION), GRAVITY, observed.state(),
            new State(GOAL, ZERO, OptionalLong.of(Terrain.SUPPORT), 0), List.of(motion(DURATION)), settings, LIMITS);
    }

    static Mesh mesh(Terrain terrain, Region region) {
        var frame = new Vec3(region.minX(), region.floor() + 1, region.minZ());
        var shape = terrain.shape();
        return new Mesh(terrain.triangles(), frame, Up.POSITIVE_Y,
            new Bounds(new Vec3(0, -1, 0), new Vec3(region.maxX() - region.minX(),
                region.ceiling() - frame.y(), region.maxZ() - region.minZ())), .25, .125,
            shape.maximum().y() - shape.minimum().y(),
            Math.max(shape.maximum().x() - shape.minimum().x(),
                shape.maximum().z() - shape.minimum().z()) / 2,
            .25, 1e-5, 45, 1.3F, 12, 0, 0, 6);
    }
}
