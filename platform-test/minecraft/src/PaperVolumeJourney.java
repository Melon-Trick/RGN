// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.World;
import rgn.VolumePlanner;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.TickJourney.Body;
import rgn.minecraft.probe.TickJourney.Reading;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;
import static rgn.minecraft.probe.Fixture.VELOCITY_ERROR;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;
import static rgn.minecraft.probe.VolumeTerrain.add;

/** The Paper port uses the same owner and receipts as Ground, with no support. */
final class PaperVolumeJourney implements AutoCloseable {
    enum Scenario { VOLUME_DETOUR, VOLUME_BLOCKED, VOLUME_UNKNOWN, VOLUME_QUOTA, VOLUME_STOP }

    private static final int SIDE = 16, FLOOR = 80, OFFSET = 8, PADDING = 2;
    private static final int WALL_BEGIN = 7, WALL_END = 9, WALL_TOP = 89;
    private static final int PHASE_TICKS = 120, STOP_TICK = 30, HOLD_TICKS = 3;
    private static final int PLAN_SLICES = 128, PLAN_SLICE = 32;
    private static final int VOLUME_CELLS = 1 << 16;
    private static final Vec3 ORIGIN = new Vec3(OFFSET, FLOOR, OFFSET);
    private static final Region COVERAGE = new Region(OFFSET - PADDING, OFFSET + SIDE + PADDING,
        FLOOR - PADDING, FLOOR + SIDE + PADDING, OFFSET - PADDING, OFFSET + SIDE + PADDING);
    private static final Vec3 START = new Vec3(2, 4, 8);
    private static final Vec3 GOAL = new Vec3(14, 4, 8);

    private final VolumePlanner planner;
    private final World world;
    private final Scenario scenario;
    private final Region coverage;
    private final Body port;
    private final Body local = new LocalBody();
    private NavigationPlan plan;
    private TickJourney journey;
    private Observation stopped;
    private int hold;
    private int effects;
    private double highest;
    private String evidence;

    PaperVolumeJourney(VolumePlanner planner, World world, Scenario scenario, Body port) {
        this.planner = planner;
        this.world = world;
        this.scenario = scenario;
        this.port = port;
        coverage = scenario == Scenario.VOLUME_UNKNOWN
            ? new Region(COVERAGE.minX(), OFFSET + SIDE - 1, COVERAGE.floor(), COVERAGE.ceiling(),
                COVERAGE.minZ(), COVERAGE.maxZ())
            : COVERAGE;
    }

    static Vec3 startPosition() { return add(START, ORIGIN); }

    static Region captureRegion() { return COVERAGE; }

    static void setup(World world, Scenario scenario) {
        int top = scenario == Scenario.VOLUME_BLOCKED ? COVERAGE.ceiling() : WALL_TOP;
        for (int x = COVERAGE.minX(); x < COVERAGE.maxX(); ++x) {
            for (int y = COVERAGE.floor(); y < COVERAGE.ceiling(); ++y) {
                for (int z = COVERAGE.minZ(); z < COVERAGE.maxZ(); ++z) {
                    boolean wall = scenario != Scenario.VOLUME_STOP
                        && x >= OFFSET + WALL_BEGIN && x < OFFSET + WALL_END && y < top;
                    world.getBlockAt(x, y, z).setType(wall ? Material.STONE : Material.AIR, false);
                }
            }
        }
    }

    void start(int tick) {
        if (journey == null && !admit(tick)) {
            return;
        }
        if (stopped != null) {
            return;
        }
        if (scenario == Scenario.VOLUME_STOP && journey.advances() == STOP_TICK) {
            journey.requestStop();
        }
        journey.start(tick);
    }

    void end(int tick) {
        if (evidence != null || journey == null) {
            return;
        }
        if (stopped != null) {
            var reading = journey.checkedReading();
            require(reading.position().equals(stopped.state().position()) && length(reading.velocity()) <= STOP_ERROR,
                "free body drifted after authority release");
            if (++hold == HOLD_TICKS) {
                evidence = suffix(stopped) + " hold_ticks=" + hold;
            }
            return;
        }
        if (!journey.awaitingTick()) {
            return;
        }
        var result = journey.end(tick);
        var observed = journey.observed();
        highest = Math.max(highest, observed.state().position().y() + FLOOR);
        if (result.phase() == Phase.COMPLETED) {
            require(scenario == Scenario.VOLUME_DETOUR && result.authority() == Authority.FREE
                && result.arrival().orElseThrow().equals(observed) && result.movementIndex() > 0
                && journey.transitions() == result.movementIndex() && highest > WALL_TOP
                && length(subtract(observed.state().position(), GOAL)) <= POSITION_ERROR,
                "expected observed Volume detour and arrival under the same owner");
            evidence = suffix(observed) + " max_y=" + highest + " phases=" + plan.report().phases();
        } else if (result.phase() == Phase.INTERRUPTED) {
            require(scenario == Scenario.VOLUME_STOP && result.authority() == Authority.FREE
                && result.arrival().isEmpty() && effects == STOP_TICK + 1,
                "expected observed interruption before the goal");
            stopped = observed;
        } else {
            require(result.phase() == Phase.ACTIVE && result.authority() == Authority.OWNED,
                "Volume command did not settle: " + result);
        }
    }

    String evidence() { return evidence; }

    private boolean admit(int tick) {
        var reading = local.read();
        require(reading.valid() && !reading.supported() && reading.position().equals(START)
            && length(reading.velocity()) <= STOP_ERROR, "invalid initial Volume observation: " + reading);
        var source = new Revision(1, 1 + scenario.ordinal());
        var observation = new Observation(reading.identity(), source, 1, 0, state(START), Optional.empty());
        int captureSide = SIDE + 2 * PADDING;
        var snapshot = BlockSnapshot.capture(world, coverage, Material.STONE, captureSide * captureSide * captureSide);
        var terrain = new VolumeTerrain(snapshot, () -> snapshot.current(world), ORIGIN, reading.shape(),
            reading.identity(), POSITION_ERROR);
        var request = request(observation);
        Status status;
        try {
            plan = planner.open(request, terrain);
            var report = plan.report();
            for (int slice = 0; slice < PLAN_SLICES && report.status() == Status.PLANNING; ++slice) {
                report = plan.advance(PLAN_SLICE);
            }
            status = report.status();
        } catch (PlanningException error) {
            status = error.report().status();
        }
        var expected = switch (scenario) {
            case VOLUME_DETOUR, VOLUME_STOP -> Status.READY;
            case VOLUME_BLOCKED -> Status.NO_PATH;
            case VOLUME_UNKNOWN -> Status.MISSING_DATA;
            case VOLUME_QUOTA -> Status.MEMORY_LIMIT;
        };
        require(status == expected, "Volume " + scenario + ": got " + status + ", wanted " + expected);
        if (status != Status.READY) {
            require(effects == 0 && reading.equals(local.read()), "planning refusal moved the body");
            evidence = suffix(observation) + " refusal=" + status;
            return false;
        }
        var report = plan.report();
        require(report.duration() >= PHASE_TICKS && report.duration() <= report.phases() * PHASE_TICKS
            && report.duration() == (int) report.duration() && terrain.current() && reading.equals(local.read()),
            "invalid Volume plan duration or live snapshot");
        journey = new TickJourney(plan.admit(new Revision(2, 1)), terrain, local, observation, tick,
            (int) report.duration());
        return true;
    }

    private VolumeRequest request(Observation observation) {
        var move = new CubicMovement(new Revision(3, 1), .60, .05, 32, PHASE_TICKS, 32, PHASE_TICKS, 1, 0, 0,
            MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN);
        var settings = new VolumeRequest.Settings(SearchStrategy.A_STAR,
            new PreparationSettings(POSITION_ERROR, VELOCITY_ERROR, 0, 1));
        var preparation = new PreparationLimits(8_000_000, 1 << 18, 1, 64,
            1 << 18, 1 << 18, 1 << 18, 1 << 16);
        var limits = new VolumeRequest.Limits(preparation, 1 << 20, 1 << 22,
            scenario == Scenario.VOLUME_QUOTA ? 1 : VOLUME_CELLS, 1 << 20, 1 << 20, 1024,
            1024, 2048, 1 << 22, 1 << 20);
        var domain = new VolumeRequest.Domain(ORIGIN, new Bounds(ZERO, new Vec3(SIDE, SIDE, SIDE)), 3);
        return new VolumeRequest(observation.source(), new Revision(4, 1), observation.body(), domain, ZERO,
            observation.state(), state(GOAL), List.of(new VolumeRequest.Variant(ZERO, 0)),
            List.of(new VolumeRequest.Move(move, .05)), settings, limits);
    }

    private static State state(Vec3 position) {
        return new State(position, ZERO, OptionalLong.empty(), 0);
    }

    private String suffix(Observation observed) {
        return " tick=" + observed.time() + " position=" + add(observed.state().position(), ORIGIN)
            + " effects=" + effects;
    }

    @Override
    public void close() {
        if (plan != null) {
            plan.close();
            plan = null;
        }
    }

    private final class LocalBody implements Body {
        @Override
        public Reading read() {
            var value = port.read();
            return new Reading(value.identity(), subtract(value.position(), ORIGIN), value.shape(),
                value.velocity(), value.supported(), value.valid());
        }

        @Override
        public void drive(Vec3 delta) {
            port.drive(delta);
            ++effects;
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
