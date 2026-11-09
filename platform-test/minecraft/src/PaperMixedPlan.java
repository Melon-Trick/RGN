// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.World;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.TickJourney.Reading;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.mixed.MixedPlanner;
import rgn.navigation.mixed.MixedRequest.Port;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;
import static rgn.minecraft.probe.Fixture.VELOCITY_ERROR;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.horizontal;
import static rgn.minecraft.probe.TickJourney.subtract;
import static rgn.minecraft.probe.VolumeTerrain.add;

/** One captured Paper world with supported, free and endpoint contact validation. */
final class PaperMixedPlan implements GroundHost, TickJourney.Collision {
    enum Scenario { MIXED_GUIDE, MIXED_OBSTRUCTED, MIXED_NO_SUPPORT }

    static final Vec3 START = new Vec3(3.5, 80, 8.5);
    private static final Region COVERAGE = new Region(2, 14, 79, 92, 3, 13);
    private static final int DURATION = Fixture.DURATION, PLAN_SLICES = 128, PLAN_SLICE = 32;
    private static final Vec3 ORIGIN = new Vec3(3, 83.25, 4);
    private static final Vec3 DEPARTURE = new Vec3(5.5, 80, 8.5);
    private static final Vec3 ARRIVAL = new Vec3(10.5, 80, 8.5);
    static final Vec3 GOAL = new Vec3(12.5, 80, 8.5);
    static final Vec3 CONTACT_REQUEST = new Vec3(0, -.05, 0);
    private static final Vec3 LIFT = new Vec3(0, 4, 0);
    private static final Bounds POINT = new Bounds(ZERO, ZERO);

    private final World world;
    private final BlockSnapshot snapshot;
    private final Terrain ground;
    private final VolumeTerrain volume;
    private final long body;
    private int portCollisions;

    PaperMixedPlan(World world, Reading reading) {
        this.world = world;
        body = reading.identity();
        snapshot = BlockSnapshot.capture(world, COVERAGE, Material.STONE, COVERAGE.cellCount(2048));
        ground = new Terrain(snapshot, reading.shape(), body);
        volume = new VolumeTerrain(snapshot, () -> snapshot.current(world), ORIGIN, reading.shape(),
            body, POSITION_ERROR);
    }

    static void setup(World world, Scenario scenario) {
        for (int y = COVERAGE.floor(); y < COVERAGE.ceiling(); ++y) {
            for (int x = COVERAGE.minX(); x < COVERAGE.maxX(); ++x) {
                for (int z = COVERAGE.minZ(); z < COVERAGE.maxZ(); ++z) {
                    boolean missing = scenario == Scenario.MIXED_NO_SUPPORT && x == 10 && z == 8;
                    boolean floor = y == COVERAGE.floor() && !missing;
                    boolean wall = x == 8 && y > COVERAGE.floor() && y < 83;
                    boolean obstruction = scenario == Scenario.MIXED_OBSTRUCTED && x == 5 && y == 82 && z == 8;
                    world.getBlockAt(x, y, z).setType(floor || wall || obstruction ? Material.STONE : Material.AIR, false);
                }
            }
        }
    }

    @Override
    public boolean current() { return snapshot.current(world); }

    @Override
    public int cellCount() { return snapshot.cellCount(); }

    @Override
    public Bounds shape() { return ground.shape(); }

    @Override
    public boolean coversShape(Bounds actual) { return ground.coversShape(actual); }

    @Override
    public OptionalLong support() { return OptionalLong.empty(); }

    @Override
    public OptionalLong support(Reading reading) {
        if (!reading.supported()) {
            return OptionalLong.empty();
        }
        long support = ground.supportAt(reading.position());
        return support == 0 ? OptionalLong.empty() : OptionalLong.of(support);
    }

    @Override
    public Validation swept(Bounds envelope, long work) {
        return new Validation(Status.UNSUPPORTED, 0);
    }

    @Override
    public Validation swept(Command command, Vec3 from, Vec3 to, Bounds envelope, long work) {
        return validate(body, command.phase(), Terrain.between(from, to, POINT), work);
    }

    @Override
    public Vec3 actuatorDelta(Command command, Vec3 delta) {
        // A slight downward request makes Paper report contact. The checked
        // floor plane clips it before the body can leave the proved envelope.
        return command.phase().contact() == Contact.CONTINUOUS_SUPPORT
            || command.phaseFinal() && command.phase().terminal().support().isPresent()
            ? add(delta, CONTACT_REQUEST) : delta;
    }

    @Override
    public Vec3 observedVelocity(Reading reading, Vec3 displacement) {
        if (!reading.supported()) {
            return displacement;
        }
        if (Math.abs(reading.velocity().y()) > STOP_ERROR) {
            throw new IllegalStateException("Paper contact retained vertical velocity");
        }
        // Displacement includes the fall before impact. The observed
        // post-impact normal velocity is the next Ground phase's boundary.
        return new Vec3(displacement.x(), reading.velocity().y(), displacement.z());
    }

    boolean hasArrivalSupport() { return ground.supportAt(ARRIVAL) != 0; }
    int portCollisions() { return portCollisions; }

    NavigationPlan open(MixedPlanner planner, Revision world) {
        var settings = new GroundRequest.Settings(SearchStrategy.A_STAR, 1, 1,
            POSITION_ERROR, VELOCITY_ERROR, 0, 1);
        var groundRequest = new GroundRequest(world, new Revision(2, 1), body, Fixture.mesh(ground, COVERAGE),
            ZERO, supported(START), supported(GOAL), List.of(Fixture.motion(DURATION)), settings, Fixture.LIMITS);
        var domain = new VolumeRequest.Domain(ORIGIN, new Bounds(ZERO, new Vec3(10, 6, 8)), 2);
        var air = new MixedRequest.Volume(domain, List.of(new VolumeRequest.Variant(ZERO, 0)),
            List.of(new VolumeRequest.Move(motion(3, EndpointSupport.FORBIDDEN), .05)),
            1 << 20, 1 << 20, 1024, 1 << 20, 1 << 20, 64);
        var request = new MixedRequest(groundRequest, air,
            new Port(supported(DEPARTURE), free(DEPARTURE), motion(4, EndpointSupport.ANY)),
            new Port(supported(ARRIVAL), free(ARRIVAL), motion(5, EndpointSupport.ANY)));
        return planner.open(request, this, volume::classify);
    }

    static void finishPlanning(NavigationPlan plan) {
        for (int i = 0; i < PLAN_SLICES && plan.report().status() == Status.PLANNING; ++i) {
            plan.advance(PLAN_SLICE);
        }
    }

    @Override
    public Sample sample(int polygon, Vec3 world, long work) {
        return ground.sample(polygon, world, work);
    }

    @Override
    public Validation validate(long identity, MovementPhase phase, Bounds world, long work) {
        if (identity != body) {
            return new Validation(Status.REFUSED, 0);
        }
        if (phase.contact() == Contact.CONTINUOUS_SUPPORT) {
            return ground.validateConnectedSupport(identity, phase, world, work);
        }
        var initial = phase.initial();
        var terminal = phase.terminal();
        var local = new Bounds(subtract(world.minimum(), ORIGIN), subtract(world.maximum(), ORIGIN));
        if (initial.support().isEmpty() && terminal.support().isEmpty()) {
            return volume.validate(identity, phase, local, work);
        }
        var supported = initial.support().isPresent() ? initial : terminal;
        if (initial.support().isPresent() == terminal.support().isPresent()
            || world.minimum().y() < Math.nextDown(supported.position().y())
            || horizontal(subtract(initial.position(), terminal.position())) > POSITION_ERROR) {
            return new Validation(Status.REFUSED, 0);
        }
        var contact = ground.supportAt(supported.position(), work);
        if (contact.status() != Status.READY || contact.id() != supported.support().orElseThrow()) {
            return new Validation(contact.status() == Status.READY ? Status.REFUSED : contact.status(), contact.work());
        }
        var low = add(world.minimum(), volume.shape().minimum());
        var high = add(world.maximum(), volume.shape().maximum());
        // Only the proved horizontal support plane clips the vertical margin.
        // All cells with interior overlap above it still draw one credit each.
        var envelope = new Bounds(subtract(new Vec3(low.x(), Math.max(low.y(), supported.position().y()), low.z()), ORIGIN),
            subtract(high, ORIGIN));
        var sweep = volume.sweptAtContact(envelope, work - contact.work());
        if (sweep.status() == Status.COLLISION) {
            ++portCollisions;
        }
        return new Validation(sweep.status(), contact.work() + sweep.work());
    }

    private State supported(Vec3 position) {
        long id = ground.supportAt(position);
        if (id == 0) {
            throw new IllegalStateException("No declared support at " + position);
        }
        return new State(position, ZERO, OptionalLong.of(id), 0);
    }

    private static State free(Vec3 port) {
        return new State(subtract(add(port, LIFT), ORIGIN), ZERO, OptionalLong.empty(), 0);
    }

    private static CubicMovement motion(long id, EndpointSupport endpoints) {
        return new CubicMovement(new Revision(id, 1), .6, .05, 12, DURATION, 12, DURATION,
            1, 0, 0, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT, endpoints);
    }
}
