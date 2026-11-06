// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.nio.file.Path;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.logging.Level;
import com.destroystokyo.paper.event.server.ServerTickEndEvent;
import com.destroystokyo.paper.event.server.ServerTickStartEvent;
import org.bukkit.Bukkit;
import org.bukkit.Location;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.entity.ArmorStand;
import org.bukkit.event.EventHandler;
import org.bukkit.event.Listener;
import org.bukkit.plugin.java.JavaPlugin;
import org.bukkit.util.Vector;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.TickJourney.Reading;

import static rgn.minecraft.probe.Fixture.DURATION;
import static rgn.minecraft.probe.Fixture.GOAL;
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
    private enum Case { ARRIVAL, BLOCKED, STOP }

    private static final Case[] CASES = Case.values();
    private static final Material SOLID = Material.STONE;
    private static final int STOP_AFTER = 32;
    private static final int SETTLE_LIMIT = 20;
    private static final int JOURNEY_LIMIT = 3 * DURATION;

    private final TickJourney.Body physical = new PaperBody();
    private GroundPlanner planner;
    private World world;
    private ArmorStand body;
    private Terrain terrain;
    private Plan plan;
    private TickJourney journey;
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
                if (!body.isOnGround()) {
                    require(tick - setupTick <= SETTLE_LIMIT, "body did not settle on support");
                    return;
                }
                if (!prepare(tick)) {
                    return;
                }
            }
            if (currentCase() == Case.STOP && journey.advances() == STOP_AFTER) {
                journey.requestStop();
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
                require(currentCase() == Case.ARRIVAL && report.authority() == Authority.FREE
                    && report.arrival().orElseThrow().equals(observed)
                    && length(subtract(observed.state().position(), GOAL)) <= POSITION_ERROR,
                    "arrival receipt mismatch");
                finish(observed, report.work());
            } else if (report.phase() == Phase.INTERRUPTED) {
                require(currentCase() == Case.STOP && report.authority() == Authority.FREE
                    && journey.advances() == STOP_AFTER
                    && length(subtract(observed.state().position(), START)) > POSITION_ERROR,
                    "interruption receipt mismatch");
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
        for (int y = REGION.floor(); y < REGION.ceiling(); ++y) {
            for (int x = REGION.minX(); x < REGION.maxX(); ++x) {
                for (int z = REGION.minZ(); z < REGION.maxZ(); ++z) {
                    boolean wall = currentCase() == Case.BLOCKED && x == 8
                        && y <= REGION.floor() + 2;
                    world.getBlockAt(x, y, z).setType(y == REGION.floor() || wall ? SOLID
                        : Material.AIR, false);
                }
            }
        }
        body = world.spawn(new Location(world, START.x(), START.y(), START.z()), ArmorStand.class,
            stand -> {
                stand.setPersistent(false);
                stand.setInvulnerable(true);
                stand.setCanTick(true);
            });
        setupTick = tick;
    }

    @SuppressWarnings("removal")
    private static void requireMiscActivation(World world) {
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
        terrain = Terrain.capture(world, REGION, SOLID, reading.shape(), reading.identity());
        require(!terrain.triangles().isEmpty(), "empty collision surface");
        var revision = new Revision(1, scenario + 1);
        var state = new State(reading.position(), ZERO, OptionalLong.of(Terrain.SUPPORT), 0);
        var initial = new Observation(reading.identity(), revision, 1, 0, state, Optional.empty());
        plan = planner.open(Fixture.request(terrain, initial), terrain);
        ++planningCalls;
        for (int slice = 0; slice < 128 && plan.report().status() == Status.PLANNING; ++slice) {
            ++planningCalls;
            plan.advance(32);
        }
        planWork = plan.report().work();
        if (currentCase() == Case.BLOCKED) {
            require(plan.report().status() == Status.NO_PATH && terrain.validationCalls() > 0,
                "blocked scene: " + plan.report());
            require(physical.read().position().equals(START), "blocked scene moved");
            finish(initial, planWork);
            return false;
        }
        require(plan.report().status() == Status.READY && plan.report().phases() > 0
            && plan.report().duration() > 0 && plan.report().duration() <= JOURNEY_LIMIT
            && plan.report().duration() == Math.rint(plan.report().duration()),
            "fixture expected a bounded tick-aligned path: " + plan.report());
        int duration = (int) plan.report().duration();
        ++planningCalls;
        var execution = plan.admit(new Revision(reading.identity(), scenario + 1));
        journey = new TickJourney(execution, terrain, physical, () -> terrain.current(world),
            initial, tick, duration);
        return true;
    }

    private Case currentCase() {
        return CASES[scenario];
    }

    private void finish(Observation observed, long work) {
        plan.close();
        var velocity = physical.read().velocity();
        long calls = planningCalls + 1 + (journey == null ? 0 : journey.calls());
        long hostWork = journey == null ? 0 : journey.hostWork();
        long liveReads = journey == null ? 0 : journey.liveReads();
        getLogger().info("RGN_MINECRAFT_PASS " + currentCase() + " tick=" + observed.time()
            + " position=" + observed.state().position() + " box=" + terrain.shape() + " velocity=" + velocity
            + " calls=" + calls + " plan_work=" + planWork + " navigation_work=" + work
            + " host_work=" + hostWork + " live_block_reads=" + liveReads
            + " checks=" + terrain.validationCalls());
        body.remove();
        body = null;
        plan = null;
        journey = null;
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
            var location = body.getLocation();
            var point = new Vec3(location.getX(), location.getY(), location.getZ());
            var motion = body.getVelocity();
            var velocity = new Vec3(motion.getX(), motion.getY(), motion.getZ());
            return new Reading(body.getEntityId(), point, Terrain.relative(body.getBoundingBox(), point),
                velocity, body.isOnGround(), body.isValid() && body.getWorld().equals(world));
        }

        @Override
        public void drive(double x, double z) {
            body.setVelocity(new Vector(x, body.getVelocity().getY(), z));
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
