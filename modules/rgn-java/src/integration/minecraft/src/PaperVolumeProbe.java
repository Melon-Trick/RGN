// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.logging.Level;
import com.destroystokyo.paper.event.server.ServerTickEndEvent;
import com.destroystokyo.paper.event.server.ServerTickStartEvent;
import org.bukkit.Bukkit;
import org.bukkit.Location;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.entity.Mannequin;
import org.bukkit.event.EventHandler;
import org.bukkit.event.Listener;
import org.bukkit.util.Vector;
import rgn.GroundRequest.Vec3;
import rgn.VolumePlanner;
import rgn.minecraft.probe.PaperVolumeJourney.Scenario;
import rgn.minecraft.probe.TickJourney.Body;
import rgn.minecraft.probe.TickJourney.Reading;

import static rgn.minecraft.probe.Fixture.STOP_ERROR;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Observes the physical port before using it to execute admitted Volume commands. */
final class PaperVolumeProbe implements Listener, Body {
    private enum Calibration { VOLUME_AXES, VOLUME_CONTACT, VOLUME_REST }

    private static final Vec3 START = new Vec3(7.5, 81, 8.5);
    private static final Vec3 AXES = new Vec3(.125, .125, -.125);
    private static final Vec3 TOWARD_WALL = new Vec3(.6, 0, 0);
    private static final int WALL_X = 8;
    private static final Scenario[] SCENARIOS = Scenario.values();

    private final PaperProbe plugin;
    private final World world;
    private final VolumePlanner planner;
    private Mannequin body;
    private Calibration calibration = Calibration.VOLUME_AXES;
    private Reading before;
    private int scenarioIndex;
    private PaperVolumeJourney journey;
    private int activeTick;
    private boolean done;

    PaperVolumeProbe(PaperProbe plugin) throws IOException {
        this.plugin = plugin;
        planner = VolumePlanner.load(Path.of(System.getProperty("rgn.minecraft.native")));
        world = Bukkit.getWorlds().getFirst();
        PaperProbe.requireMiscActivation(world);
        require(world.getPlayers().isEmpty(), "Volume probe requires an empty server");
        var region = PaperVolumeJourney.captureRegion();
        for (int x = region.minX() >> 4; x <= (region.maxX() - 1) >> 4; ++x) {
            for (int z = region.minZ() >> 4; z <= (region.maxZ() - 1) >> 4; ++z) {
                world.addPluginChunkTicket(x, z, plugin);
            }
        }
        plugin.getServer().getPluginManager().registerEvents(this, plugin);
    }

    @EventHandler
    public void start(ServerTickStartEvent event) {
        if (done) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread(), "calibration must own the Paper tick");
            if (calibration == null) {
                startJourney(event.getTickNumber());
                return;
            }
            if (body == null) {
                setup();
                return;
            }
            before = read();
            activeTick = event.getTickNumber();
            drive(switch (calibration) {
                case VOLUME_AXES -> AXES;
                case VOLUME_CONTACT -> TOWARD_WALL;
                case VOLUME_REST -> ZERO;
            });
        } catch (RuntimeException | Error error) {
            fail(error);
        }
    }

    @EventHandler
    public void end(ServerTickEndEvent event) {
        if (done) {
            return;
        }
        try {
            if (calibration == null) {
                if (journey != null) {
                    journey.end(event.getTickNumber());
                    finishJourney();
                }
                return;
            }
            if (before == null) {
                return;
            }
            require(event.getTickNumber() == activeTick, "missing or delayed calibration tick");
            var after = read();
            var delta = subtract(after.position(), before.position());
            switch (calibration) {
                case VOLUME_AXES -> require(length(subtract(delta, AXES)) <= STOP_ERROR
                    && after.velocity().x() > 0 && after.velocity().y() > 0 && after.velocity().z() < 0,
                    "three-axis actuation differs from request: " + delta + ", " + after);
                case VOLUME_CONTACT -> {
                    double boundary = after.position().x() + after.shape().maximum().x();
                    require(delta.x() > STOP_ERROR && delta.x() < TOWARD_WALL.x() - STOP_ERROR
                        && Math.abs(boundary - WALL_X) <= STOP_ERROR
                        && delta.y() == 0 && delta.z() == 0 && Math.abs(after.velocity().x()) <= STOP_ERROR,
                        "Paper did not stop at the real wall: " + delta + ", " + after);
                }
                case VOLUME_REST -> require(length(delta) <= STOP_ERROR && length(after.velocity()) <= STOP_ERROR,
                    "free body did not hold position: " + after);
            }
            plugin.getLogger().info("RGN_MINECRAFT_PASS " + calibration + " tick=1 position=" + after.position()
                + " displacement=" + delta + " velocity=" + after.velocity() + " hitbox=" + after.shape());
            before = null;
            switch (calibration) {
                case VOLUME_AXES -> {
                    body.remove();
                    body = null;
                    calibration = Calibration.VOLUME_CONTACT;
                }
                case VOLUME_CONTACT -> calibration = Calibration.VOLUME_REST;
                case VOLUME_REST -> {
                    body.remove();
                    body = null;
                    calibration = null;
                }
            }
        } catch (RuntimeException | Error error) {
            fail(error);
        }
    }

    private void setup() {
        PaperProbe.buildArena(world, false);
        if (calibration == Calibration.VOLUME_CONTACT) {
            world.getBlockAt(WALL_X, 81, 8).setType(Material.STONE, false);
            world.getBlockAt(WALL_X, 82, 8).setType(Material.STONE, false);
        }
        spawn(START);
    }

    private void startJourney(int tick) {
        if (journey == null) {
            var scenario = SCENARIOS[scenarioIndex];
            PaperVolumeJourney.setup(world, scenario);
            spawn(PaperVolumeJourney.startPosition());
            journey = new PaperVolumeJourney(planner, world, scenario, this);
            return;
        }
        journey.start(tick);
        finishJourney();
    }

    private void finishJourney() {
        if (journey.evidence() == null) {
            return;
        }
        plugin.getLogger().info("RGN_MINECRAFT_PASS " + SCENARIOS[scenarioIndex] + journey.evidence());
        journey.close();
        journey = null;
        body.remove();
        body = null;
        if (++scenarioIndex == SCENARIOS.length) {
            shutdown();
        }
    }

    private void spawn(Vec3 position) {
        body = world.spawn(new Location(world, position.x(), position.y(), position.z()), Mannequin.class, mannequin -> {
            mannequin.setPersistent(false);
            mannequin.setInvulnerable(true);
            mannequin.setImmovable(false);
            mannequin.setGravity(false);
        });
    }

    @Override
    public Reading read() {
        var value = PaperProbe.readBody(world, body);
        require(value.valid() && !value.supported() && !body.hasGravity() && !body.isImmovable(),
            "Volume body is no longer in free space: " + value);
        return value;
    }

    @Override
    public void drive(Vec3 delta) {
        body.setVelocity(new Vector(delta.x(), delta.y(), delta.z()));
    }

    private void shutdown() {
        done = true;
        release();
        plugin.getLogger().info("RGN_MINECRAFT_DONE");
        Bukkit.shutdown();
    }

    private void fail(Throwable error) {
        done = true;
        try {
            release();
        } catch (RuntimeException | Error cleanup) {
            error.addSuppressed(cleanup);
        } finally {
            plugin.getLogger().log(Level.SEVERE, "RGN_MINECRAFT_FAIL", error);
            Bukkit.shutdown();
        }
    }

    private void release() {
        try {
            if (journey != null) {
                journey.close();
            }
        } finally {
            if (body != null) {
                body.remove();
            }
            world.removePluginChunkTickets(plugin);
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
