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
import rgn.GroundExecution;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

import static rgn.minecraft.probe.Fixture.DURATION;
import static rgn.minecraft.probe.Fixture.GOAL;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.REGION;
import static rgn.minecraft.probe.Fixture.START;
import static rgn.minecraft.probe.Fixture.ZERO;

/** Disposable-server harness. Server owns motion and collision. */
public final class PaperProbe extends JavaPlugin implements Listener {
    private enum Case { ARRIVAL, BLOCKED, STOP }

    private static final Case[] CASES = Case.values();
    private static final Material SOLID = Material.STONE;
    private static final int STOP_AFTER = 32;
    private static final int SETTLE_LIMIT = 20;
    private static final int JOURNEY_LIMIT = 3 * DURATION;
    private static final double STOP_ERROR = .003;
    private static final long ACTUATION_CHECKS = REGION.area() * (REGION.ceiling() - REGION.floor());

    private GroundPlanner planner;
    private World world;
    private ArmorStand body;
    private Terrain terrain;
    private Plan plan;
    private GroundExecution execution;
    private Observation observed;
    private Command pending;
    private int scenario;
    private int setupTick;
    private int startTick;
    private int journeyTicks;
    private int advances;
    private long calls;
    private long hostWork;
    private long planWork;
    private long liveReads;
    private boolean done;

    @Override
    public void onEnable() {
        if (!Boolean.getBoolean("rgn.minecraft.probe")) {
            throw new IllegalStateException("This plugin belongs to the isolated RGN test server");
        }
        try {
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
            if (execution == null) {
                if (!body.isOnGround()) {
                    require(tick - setupTick <= SETTLE_LIMIT, "body did not settle on support");
                    return;
                }
                if (!prepare(tick)) {
                    return;
                }
            }
            require(tick - startTick < journeyTicks, "journey tick quota");
            require(pending == null, "prior tick did not settle its command");
            require(position().equals(observed.state().position()) && body.isOnGround(),
                "world tick changed the observed body before dispatch");
            require(currentTerrain() && terrain.coversShape(shape()),
                "live collision coverage changed");
            if (currentCase() == Case.STOP && advances == STOP_AFTER) {
                require(length(observed.state().velocity()) > STOP_ERROR, "stop requires moving body");
                ++calls;
                execution.requestInterruption();
            }
            Command command = propose();
            if (command.kind() == CommandKind.BEGIN || command.kind() == CommandKind.TRANSITION) {
                boolean begin = command.kind() == CommandKind.BEGIN;
                require(command.before().equals(observed)
                    && (begin ? observed.owner().isEmpty()
                        : observed.owner().equals(Optional.of(command.execution()))),
                    "phase authority does not match observed body");
                observed = observation(observed.version() + 1, observed.time(), observed.state().velocity(),
                    Optional.of(command.execution()));
                require(acknowledge(command).phase() == Phase.ACTIVE, "phase receipt refused");
                command = propose();
            }
            dispatch(command);
        } catch (RuntimeException | Error error) {
            fail(error);
        }
    }

    @EventHandler
    public void end(ServerTickEndEvent event) {
        if (done || pending == null) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread(), "end outside server thread");
            require(event.getTickNumber() - startTick == observed.time(), "tick sequence changed");
            require(currentTerrain() && body.isValid() && body.isOnGround() && terrain.coversShape(shape()),
                "applied tick lost body/support coverage");
            var velocity = subtract(position(), observed.state().position());
            var command = pending;
            boolean release = command.finalAdvance() || command.kind() == CommandKind.INTERRUPT;
            if (release) {
                require(length(velocity) <= STOP_ERROR && horizontal(rawVelocity()) <= STOP_ERROR,
                    "physical motion remains after release request: " + velocity + ", " + rawVelocity());
            }
            observed = observation(observed.version() + 1, observed.time() + 1, velocity,
                release ? Optional.empty() : observed.owner());
            pending = null;
            var report = acknowledge(command);
            if (command.kind() == CommandKind.ADVANCE) {
                ++advances;
            }
            if (report.phase() == Phase.COMPLETED) {
                require(currentCase() == Case.ARRIVAL && report.authority() == Authority.FREE
                    && report.arrival().orElseThrow().equals(observed)
                    && length(subtract(observed.state().position(), GOAL)) <= POSITION_ERROR,
                    "arrival receipt mismatch");
                finish(report.work());
            } else if (report.phase() == Phase.INTERRUPTED) {
                require(currentCase() == Case.STOP && report.authority() == Authority.FREE
                    && advances == STOP_AFTER && length(subtract(position(), START)) > POSITION_ERROR,
                    "interruption receipt mismatch");
                finish(report.work());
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
            });
        setupTick = tick;
    }

    private boolean prepare(int tick) {
        require(horizontal(rawVelocity()) <= STOP_ERROR && position().equals(START), "unexpected start");
        terrain = Terrain.capture(world, REGION, SOLID, shape(), body.getEntityId());
        require(!terrain.triangles().isEmpty(), "empty collision surface");
        observed = observation(1, 0, ZERO, Optional.empty());
        plan = planner.open(Fixture.request(terrain, observed), terrain);
        ++calls;
        for (int slice = 0; slice < 128 && plan.report().status() == Status.PLANNING; ++slice) {
            ++calls;
            plan.advance(32);
        }
        planWork = plan.report().work();
        if (currentCase() == Case.BLOCKED) {
            require(plan.report().status() == Status.NO_PATH && terrain.validationCalls() > 0,
                "blocked scene: " + plan.report());
            require(position().equals(START) && calls > 0 && advances == 0, "blocked scene moved");
            finish(planWork);
            return false;
        }
        require(plan.report().status() == Status.READY && plan.report().phases() > 0
            && plan.report().duration() > 0 && plan.report().duration() <= JOURNEY_LIMIT
            && plan.report().duration() == Math.rint(plan.report().duration()),
            "fixture expected a bounded tick-aligned path: " + plan.report());
        journeyTicks = (int) plan.report().duration();
        ++calls;
        execution = plan.admit(new Revision(body.getEntityId(), scenario + 1));
        startTick = tick;
        return true;
    }

    private Command propose() {
        ++calls;
        var proposal = execution.propose(observed, 1);
        return proposal.command().orElseThrow(() -> new IllegalStateException("No command: " + proposal.report()));
    }

    private void dispatch(Command command) {
        require(command.before().equals(observed) && observed.owner().equals(Optional.of(command.execution())),
            "command does not match the observation and owner");
        var target = observed.state().position();
        if (command.kind() == CommandKind.ADVANCE) {
            ++calls;
            var sampled = execution.samplePending(command.sequence(), source(), 16);
            require(sampled.status() == Status.READY, "reference refused: " + sampled.status());
            hostWork += sampled.work();
            target = sampled.references().orElseThrow().end().position();
        } else {
            require(command.kind() == CommandKind.INTERRUPT, "unexpected physical command");
        }
        var current = observed.state().position();
        var clearance = terrain.swept(Terrain.between(current, target, terrain.shape()), ACTUATION_CHECKS);
        require(clearance.status() == Status.READY, "tick sweep: " + clearance.status());
        hostWork += clearance.work();
        var delta = subtract(target, current);
        require(command.end() - command.begin() <= 1 && Math.abs(delta.y()) <= POSITION_ERROR,
            "unsupported controller step");
        // The server performs the move in its next world tick.
        body.setVelocity(new Vector(delta.x(), body.getVelocity().getY(), delta.z()));
        pending = command;
    }

    private GroundExecution.Report acknowledge(Command command) {
        ++calls;
        return execution.acknowledge(new Receipt(command.execution(), command.sequence(),
            Disposition.APPLIED, Issue.NONE, Status.READY, Optional.of(observed)));
    }

    private Observation observation(long version, double time, Vec3 velocity, Optional<Revision> owner) {
        var support = body.isOnGround() ? OptionalLong.of(Terrain.SUPPORT) : OptionalLong.empty();
        return new Observation(body.getEntityId(), source(), version, time,
            new State(position(), velocity, support, 0), owner);
    }

    private Revision source() {
        return new Revision(1, scenario + 1);
    }

    private Case currentCase() {
        return CASES[scenario];
    }

    private Vec3 position() {
        var location = body.getLocation();
        return new Vec3(location.getX(), location.getY(), location.getZ());
    }

    private Vec3 rawVelocity() {
        var velocity = body.getVelocity();
        return new Vec3(velocity.getX(), velocity.getY(), velocity.getZ());
    }

    private Bounds shape() {
        return Terrain.relative(body.getBoundingBox(), position());
    }

    private boolean currentTerrain() {
        if (!terrain.current(world)) {
            return false;
        }
        liveReads += ACTUATION_CHECKS;
        return true;
    }

    private void finish(long work) {
        plan.close();
        ++calls;
        getLogger().info("RGN_MINECRAFT_PASS " + currentCase() + " tick=" + observed.time()
            + " position=" + position() + " box=" + terrain.shape() + " velocity=" + rawVelocity()
            + " calls=" + calls + " plan_work=" + planWork + " navigation_work=" + work
            + " host_work=" + hostWork + " live_block_reads=" + liveReads
            + " checks=" + terrain.validationCalls());
        body.remove();
        body = null;
        plan = null;
        execution = null;
        advances = 0;
        calls = 0;
        hostWork = 0;
        liveReads = 0;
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

    private static Vec3 subtract(Vec3 a, Vec3 b) {
        return new Vec3(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
    }

    private static double length(Vec3 value) {
        return Math.hypot(Math.hypot(value.x(), value.y()), value.z());
    }

    private static double horizontal(Vec3 value) {
        return Math.hypot(value.x(), value.z());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
