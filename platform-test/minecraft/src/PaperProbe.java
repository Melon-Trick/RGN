// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import com.destroystokyo.paper.event.server.ServerTickEndEvent;
import com.destroystokyo.paper.event.server.ServerTickStartEvent;
import java.nio.file.Path;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.logging.Level;
import org.bukkit.Bukkit;
import org.bukkit.Location;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.entity.ArmorStand;
import org.bukkit.entity.Entity;
import org.bukkit.event.EventHandler;
import org.bukkit.event.Listener;
import org.bukkit.plugin.java.JavaPlugin;
import org.bukkit.util.Vector;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.TickJourney.Reading;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundSession.Input;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession.Departure;
import rgn.navigation.session.NavigationSession.PathStep;
import rgn.navigation.session.NavigationSession.StoppedDeparture;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.DURATION;
import static rgn.minecraft.probe.Fixture.GOAL;
import static rgn.minecraft.probe.Fixture.LIMITS;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.REGION;
import static rgn.minecraft.probe.Fixture.START;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.horizontal;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Disposable-server harness. Server owns motion and collision. */
public final class PaperProbe extends JavaPlugin implements Listener {
    private enum Case { ARRIVAL, BLOCKED, STOP, REPAIRED, CLOSED_IN_MOTION, RESUMED }

    private static final Case[] CASES = Case.values();
    private static final Material SOLID = Material.STONE;
    private static final int STOP_AFTER = 32;
    private static final int SETTLE_LIMIT = 20;
    private static final int JOURNEY_LIMIT = 3 * DURATION;
    private static final int WALL_X = 8;
    private static final int WALL_TOP = REGION.floor() + 2;
    private static final int PLANNING_SLICES = 128;
    private static final int PLANNING_STEP = 32;

    private final TickJourney.Body physical = new PaperBody();
    private GroundPlanner planner;
    private World world;
    private ArmorStand body;
    private Terrain terrain;
    private NavigationPlan plan;
    private GroundSession session;
    private TickJourney journey;
    private Observation stopped;
    private long resumedPhases;
    private int scenario;
    private int setupTick;
    private long planningCalls;
    private long planWork;
    private boolean done;

    @Override
    public void onEnable() {
        if (!Boolean.getBoolean("rgn.minecraft.probe")) {
            throw new IllegalStateException("This plugin belongs to the isolated RGN test server");
        }
        try {
            if (Boolean.getBoolean("rgn.minecraft.player.probe")) {
                new PlayerProbe(this);
                return;
            }
            if (Boolean.getBoolean("rgn.minecraft.group.probe")) {
                new PaperGroupProbe(this);
                return;
            }
            if (Boolean.getBoolean("rgn.minecraft.volume.probe")) {
                new PaperVolumeProbe(this);
                return;
            }
            if (Boolean.getBoolean("rgn.minecraft.mixed.probe")) {
                new PaperMixedProbe(this);
                return;
            }
            planner = GroundPlanner.load(Path.of(System.getProperty("rgn.minecraft.native")));
            getServer().getPluginManager().registerEvents(this, this);
        } catch (Exception | LinkageError error) {
            fail(error);
        }
    }

    @EventHandler
    public void start(ServerTickStartEvent event) {
        if (done) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread(), "start outside server thread");
            int tick = event.getTickNumber();
            if (body == null) {
                setup(tick);
                return;
            }
            if (journey == null) {
                if (stopped != null) {
                    resumeAfterReopening(tick);
                } else if (!body.isOnGround()) {
                    require(tick - setupTick <= SETTLE_LIMIT, "body did not settle on support");
                    return;
                } else if (!prepare(tick)) {
                    return;
                }
            }
            if (currentCase() == Case.STOP && journey.advances() == STOP_AFTER) {
                journey.requestStop();
            } else if (closesWhileMoving() && stopped == null && journey.advances() == STOP_AFTER) {
                closeWhileMoving();
            }
            journey.start(tick);
        } catch (RuntimeException | Error error) {
            fail(error);
        }
    }

    @EventHandler
    public void end(ServerTickEndEvent event) {
        if (done || journey == null || !journey.awaitingTick()) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread(), "end outside server thread");
            var report = journey.end(event.getTickNumber());
            var observed = journey.observed();
            if (report.phase() == Phase.COMPLETED) {
                require((currentCase() == Case.ARRIVAL || currentCase() == Case.REPAIRED || currentCase() == Case.RESUMED)
                    && report.authority() == Authority.FREE
                    && report.arrival().orElseThrow().equals(observed)
                    && length(subtract(observed.state().position(), GOAL)) <= POSITION_ERROR,
                    "arrival receipt mismatch");
                if (currentCase() == Case.RESUMED) {
                    require(journey.transitions() == resumedPhases - 1
                        && observed.source().revision() > stopped.source().revision()
                        && observed.time() > stopped.time(), "resumed journey settled all physical junctions");
                }
                finish(observed, report.work());
            } else if (report.phase() == Phase.INTERRUPTED) {
                require((currentCase() == Case.STOP || closesWhileMoving())
                    && report.authority() == Authority.FREE && report.arrival().isEmpty()
                    && report.pendingSequence() == 0 && observed.owner().isEmpty()
                    && journey.advances() == STOP_AFTER
                    && length(subtract(observed.state().position(), START)) > POSITION_ERROR,
                    "interruption receipt mismatch");
                if (closesWhileMoving()) {
                    var blocked = settleRepair(Status.NO_PATH);
                    planWork = blocked.plan().work();
                    require(blocked.plan().status() == Status.NO_PATH && blocked.episode() == 2
                        && blocked.snapshotWorld().equals(observed.source())
                        && blocked.liveWorld().equals(observed.source())
                        && observed.time() == STOP_AFTER + 1
                        && length(observed.state().velocity()) <= STOP_ERROR
                        && terrain.bodyAt(observed.state().position(), true).maximum().x() < WALL_X,
                        "the revised route is blocked and the body stopped before the wall");
                }
                if (currentCase() == Case.RESUMED) {
                    stopped = observed;
                    journey = null;
                    return;
                }
                finish(observed, report.work());
            } else {
                require(report.phase() == Phase.ACTIVE,
                    "post-tick receipt rejected: " + report + ", observed=" + observed);
            }
        } catch (RuntimeException | Error error) {
            fail(error);
        }
    }

    private void setup(int tick) {
        world = Bukkit.getWorlds().getFirst();
        require(world.getPlayers().isEmpty(), "the test arena requires an empty server");
        requireMiscActivation(world);
        world.setChunkForceLoaded(0, 0, true);
        buildArena(world, currentCase() == Case.BLOCKED);
        body = spawnBody(world, START);
        setupTick = tick;
    }

    static void buildArena(World world, boolean blocked) {
        for (int y = REGION.floor(); y < REGION.ceiling(); ++y) {
            for (int x = REGION.minX(); x < REGION.maxX(); ++x) {
                for (int z = REGION.minZ(); z < REGION.maxZ(); ++z) {
                    boolean wall = blocked && x == WALL_X && y <= WALL_TOP;
                    world.getBlockAt(x, y, z).setType(y == REGION.floor() || wall ? SOLID
                        : Material.AIR, false);
                }
            }
        }
    }

    static ArmorStand spawnBody(World world, Vec3 point) {
        return world.spawn(new Location(world, point.x(), point.y(), point.z()), ArmorStand.class,
            stand -> {
                stand.setPersistent(false);
                stand.setInvulnerable(true);
                stand.setCanTick(true);
            });
    }

    @SuppressWarnings("removal")
    static void requireMiscActivation(World world) {
        // Paper 26.1.2 can throttle an older ArmorStand without nearby
        // players even in a force-loaded chunk. Read the pinned fixture's
        // effective per-world setting before constructing the arena.
        var settings = Bukkit.spigot().getSpigotConfig();
        String key = ".entity-activation-range.misc";
        int defaultRange = settings.getInt("world-settings.default" + key, -1);
        require(settings.getInt("world-settings." + world.getName() + key, defaultRange) == 0,
            "the isolated arena requires misc activation range 0");
    }

    private boolean prepare(int tick) {
        var reading = physical.read();
        require(reading.valid() && reading.supported() && horizontal(reading.velocity()) <= STOP_ERROR
            && reading.position().equals(START), "unexpected start");
        if (currentCase() == Case.REPAIRED) {
            return prepareRepair(tick, reading);
        }
        var revision = new Revision(1, scenario + 1);
        var initial = initial(reading, revision, 1);
        if (closesWhileMoving()) {
            admitSession(tick, initial, openSession(reading, initial));
            return true;
        }
        terrain = capture(reading);
        require(!terrain.triangles().isEmpty(), "empty collision surface");
        plan = planner.open(Fixture.request(terrain, initial), terrain);
        ++planningCalls;
        for (int slice = 0; slice < PLANNING_SLICES && plan.report().status() == Status.PLANNING; ++slice) {
            ++planningCalls;
            plan.advance(PLANNING_STEP);
        }
        planWork = plan.report().work();
        if (currentCase() == Case.BLOCKED) {
            require(plan.report().status() == Status.NO_PATH && terrain.validationCalls() > 0,
                "blocked scene: " + plan.report());
            require(physical.read().position().equals(START), "blocked scene moved");
            finish(initial, planWork);
            return false;
        }
        ++planningCalls;
        var execution = plan.admit(new Revision(reading.identity(), scenario + 1));
        begin(tick, initial, plan.report(), execution);
        return true;
    }

    private boolean prepareRepair(int tick, Reading reading) {
        if (session == null) {
            var initial = initial(reading, new Revision(1, scenario + 1), 1);
            openSession(reading, initial);
            changeWall(reading, true);
            settleRepair(Status.NO_PATH);
            require(session.phase(0).isEmpty(), "closure must retire the open plan");
            var refused = session.admit(new Revision(reading.identity(), scenario + 1), LIMITS.work());
            require(!refused.committed() && refused.execution().isEmpty(), "blocked plan cannot admit the body");
            ++planningCalls;
            return false;
        }
        require(terrain.current(world), "blocked snapshot changed between ticks");
        // prepare() has already observed the same stationary, supported body on a later tick.
        changeWall(reading, false);
        var reopened = settleRepair(Status.READY);
        var observed = initial(reading, reopened.liveWorld(), reopened.episode());
        admitSession(tick, observed, reopened);
        return true;
    }

    private NavigationSession.Report openSession(Reading reading, Observation initial) {
        terrain = capture(reading);
        var request = Fixture.request(terrain, initial);
        var input = new Input(request, new Revision(3, 1), new Revision(4, 1),
            LIMITS.searchBytes(), LIMITS.sourceStates());
        session = planner.openSession(input, IncrementalStrategy.D_STAR_LITE, terrain,
            (id, phase, bounds, work) -> terrain.validate(id, phase, bounds, work));
        ++planningCalls;
        var prepared = settleRepair(Status.READY);
        require(prepared.plan().phases() > 0, "initial passage is open");
        return prepared;
    }

    private void admitSession(int tick, Observation observed, NavigationSession.Report prepared) {
        var admission = session.admit(new Revision(observed.body(), scenario + (stopped == null ? 1 : 2)),
            LIMITS.work());
        ++planningCalls;
        require(admission.status() == Status.READY && admission.committed(), "route admission");
        planWork = prepared.plan().work();
        begin(tick, observed, prepared.plan(), session.execution());
    }

    private void closeWhileMoving() {
        var last = journey.observed();
        var reading = physical.read();
        require(!journey.awaitingTick() && last.owner().isPresent()
            && length(last.state().velocity()) > STOP_ERROR
            && reading.position().equals(last.state().position())
            && terrain.bodyAt(reading.position(), true).maximum().x() < WALL_X,
            "close the passage ahead of a settled moving body");
        var revised = changeWall(reading, true);
        journey.requestStopAfterEdit(terrain, revised.liveWorld());
    }

    private void resumeAfterReopening(int tick) {
        changeWall(physical.read(), false);
        var reopened = settleRepair(Status.READY);
        var reading = physical.read();
        require(terrain.current(world) && reading.valid() && reading.supported()
            && terrain.coversShape(reading.shape()) && reading.identity() == stopped.body()
            && reading.position().equals(stopped.state().position()) && horizontal(reading.velocity()) == 0,
            "new physical sample confirms the same stationary body");
        var state = new State(reading.position(), new Vec3(reading.velocity().x(), 0, reading.velocity().z()),
            OptionalLong.of(Terrain.SUPPORT), 0);
        require(state.equals(stopped.state()), "the physical stop is unchanged after reopening");
        var fresh = new Observation(reading.identity(), reopened.liveWorld(), stopped.version() + 1,
            stopped.time(), state, Optional.empty());
        var canonical = session.phase(0).orElseThrow().initial();
        var required = session.copyPathSteps(new PathStep[0], LIMITS.pathBytes());
        require(required.status() == Status.MEMORY_LIMIT && required.states() > 1
            && required.states() <= LIMITS.searchStates(), "bounded canonical path size");
        var path = new PathStep[Math.toIntExact(required.states())];
        var copied = session.copyPathSteps(path, LIMITS.pathBytes());
        require(copied.status() == Status.READY && copied.states() == path.length
            && copied.graph().equals(reopened.graph()) && copied.request().equals(reopened.request())
            && path[0].action().isEmpty() && path[1].action().isPresent(), "reopened path and incident action");
        var departure = new Departure(copied.source(), copied.graph(), copied.request(), next(copied.request()),
            path[0].state(), LIMITS.work());
        var stale = session.reanchorFromStop(new StoppedDeparture(departure, stopped, path[1].action()));
        require(!stale.committed() && stale.status() == Status.STALE, "closed-world stop cannot start the connector");
        var resumed = session.reanchorFromStop(new StoppedDeparture(departure, fresh, path[1].action()));
        require(resumed.committed() && resumed.status() == Status.READY, "resume with fresh observation: " + resumed);
        planningCalls += 4;
        var ready = settleRepair(Status.READY);
        var connector = session.phase(0).orElseThrow();
        require(!fresh.state().equals(canonical) && connector.initial().equals(fresh.state())
            && connector.terminal().equals(canonical)
            && ready.plan().phases() == reopened.plan().phases() + 1, "connector and canonical suffix are explicit");
        resumedPhases = ready.plan().phases();
        admitSession(tick, fresh, ready);
    }

    private NavigationSession.Report changeWall(Reading reading, boolean closed) {
        var before = session.report();
        var range = session.canonicalRange().orElseThrow();
        require(range.source().equals(before.source()) && range.states() > 1
            && range.states() <= LIMITS.sourceStates()
            && range.states() <= LIMITS.inputBytes() / Long.BYTES, "bounded canonical source");
        // O(N) IDs and bytes for N actual states of this small, fixed fixture.
        // Offering every endpoint covers both the disappearing and returning arcs.
        var changed = new long[Math.toIntExact(range.states())];
        for (int index = 0; index < changed.length; index++) {
            changed[index] = index;
        }
        for (int y = REGION.floor() + 1; y <= WALL_TOP; y++) {
            for (int z = REGION.minZ(); z < REGION.maxZ(); z++) {
                world.getBlockAt(WALL_X, y, z).setType(closed ? SOLID : Material.AIR, false);
            }
        }
        var replacement = capture(reading);
        require(replacement.triangles().equals(terrain.triangles()), "repair must preserve the source supports");
        terrain = replacement;
        var worldRevision = next(before.liveWorld());
        require(session.publishWorld(worldRevision) == Status.READY, "publish actual collision revision");
        var change = new Change(range.source(), before.graph(), next(before.graph()), next(before.request()),
            worldRevision, LIMITS.work(), LIMITS.inputBytes());
        var repair = session.repair(change, changed, replacement::validate);
        planningCalls += 3;
        require(repair.status() == Status.READY && repair.committed()
            && repair.session().episode() == before.episode() + 1
            && repair.session().graph().equals(change.toGraph())
            && repair.session().snapshotWorld().equals(worldRevision), "repair adoption: " + repair);
        return repair.session();
    }

    private NavigationSession.Report settleRepair(Status expected) {
        var report = session.report();
        for (int slice = 0; slice < PLANNING_SLICES && report.plan().status() == Status.PLANNING; ++slice) {
            ++planningCalls;
            report = session.advance(PLANNING_STEP);
        }
        require(report.plan().status() == expected, "expected " + expected + " after repair: " + report);
        return report;
    }

    private void begin(int tick, Observation observed, Report prepared, MovementExecution execution) {
        require(prepared.status() == Status.READY && prepared.phases() > 0 && prepared.duration() > 0
            && prepared.duration() <= JOURNEY_LIMIT && prepared.duration() == Math.rint(prepared.duration()),
            "fixture expected a bounded tick-aligned path: " + prepared);
        journey = new TickJourney(execution, terrain, physical, snapshot -> snapshot.current(world),
            observed, tick, (int) prepared.duration());
    }

    private Terrain capture(Reading reading) {
        return Terrain.capture(world, REGION, SOLID, reading.shape(), reading.identity());
    }

    private static Revision next(Revision revision) {
        return new Revision(revision.identity(), revision.revision() + 1);
    }

    private static Observation initial(Reading reading, Revision revision, long version) {
        var state = new State(reading.position(), ZERO, OptionalLong.of(Terrain.SUPPORT), 0);
        return new Observation(reading.identity(), revision, version, 0, state, Optional.empty());
    }

    private Case currentCase() {
        return CASES[scenario];
    }

    private boolean closesWhileMoving() {
        return currentCase() == Case.CLOSED_IN_MOTION || currentCase() == Case.RESUMED;
    }

    private void finish(Observation observed, long work) {
        String repairEvidence = "";
        if (session == null) {
            plan.close();
        } else {
            repairEvidence = " repair_episode=" + session.report().episode()
                + " canonical_states=" + session.canonicalRange().orElseThrow().states()
                + " advances=" + journey.advances() + " world_revision=" + observed.source().revision();
            session.close();
        }
        var velocity = physical.read().velocity();
        long calls = planningCalls + 1 + (journey == null ? 0 : journey.calls());
        long hostWork = journey == null ? 0 : journey.hostWork();
        long liveReads = journey == null ? 0 : journey.liveReads();
        getLogger().info("RGN_MINECRAFT_PASS " + currentCase() + " tick=" + observed.time()
            + " position=" + observed.state().position() + " box=" + terrain.shape() + " velocity=" + velocity
            + " calls=" + calls + " plan_work=" + planWork + " navigation_work=" + work
            + " host_work=" + hostWork + " live_block_reads=" + liveReads
            + " checks=" + terrain.validationCalls() + repairEvidence);
        body.remove();
        body = null;
        plan = null;
        session = null;
        journey = null;
        stopped = null;
        resumedPhases = 0;
        planningCalls = 0;
        if (++scenario == CASES.length) {
            world.setChunkForceLoaded(0, 0, false);
            getLogger().info("RGN_MINECRAFT_DONE");
            done = true;
            Bukkit.shutdown();
        }
    }

    private void fail(Throwable error) {
        done = true;
        getLogger().log(Level.SEVERE, "RGN_MINECRAFT_FAIL", error);
        Bukkit.shutdown();
    }

    private final class PaperBody implements TickJourney.Body {
        @Override
        public Reading read() {
            return readBody(world, body);
        }

        @Override
        public void drive(Vec3 delta) {
            driveBody(body, delta.x(), delta.z());
        }
    }

    static Reading readBody(World world, Entity body) {
        var location = body.getLocation();
        var point = new Vec3(location.getX(), location.getY(), location.getZ());
        var motion = body.getVelocity();
        var velocity = new Vec3(motion.getX(), motion.getY(), motion.getZ());
        return new Reading(body.getEntityId(), point, Terrain.relative(body.getBoundingBox(), point),
            velocity, body.isOnGround(), body.isValid() && body.getWorld().equals(world));
    }

    static void driveBody(ArmorStand body, double x, double z) {
        body.setVelocity(new Vector(x, body.getVelocity().getY(), z));
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
