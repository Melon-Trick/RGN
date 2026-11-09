// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import com.destroystokyo.paper.event.server.ServerTickEndEvent;
import com.destroystokyo.paper.event.server.ServerTickStartEvent;
import java.io.IOException;
import java.nio.file.Path;
import java.util.Optional;
import java.util.logging.Level;
import org.bukkit.Bukkit;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.event.EventHandler;
import org.bukkit.event.Listener;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.PaperMixedPlan.Scenario;
import rgn.minecraft.probe.TickJourney.Reading;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.mixed.MixedPlanner;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.REGION;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Observes the actual contact boundary of the mixed Paper controller. */
final class PaperMixedProbe implements Listener {
    private enum ContactStep {
        MIXED_APPROACH(new Vec3(0, -.6, 0)),
        MIXED_CONTACT(new Vec3(0, -.6, 0)),
        MIXED_SUPPORT(new Vec3(.125, -.05, 0)),
        MIXED_LIFT(new Vec3(0, .125, 0));

        private final Vec3 delta;

        ContactStep(Vec3 delta) {
            this.delta = delta;
        }
    }

    private static final ContactStep[] STEPS = ContactStep.values();
    private static final Scenario[] SCENARIOS = Scenario.values();
    private static final double SUPPORT_HEIGHT = REGION.floor() + 1.0;
    private static final Vec3 START = new Vec3(5.5, SUPPORT_HEIGHT + 1, 8.5);
    private final PaperProbe plugin;
    private final World world;
    private final MixedPlanner planner;
    private PaperMannequin body;
    private Terrain terrain;
    private NavigationPlan guide;
    private TickJourney journey;
    private Observation departure;
    private Observation reception;
    private long lastReceipt;
    private Reading before;
    private int stage;
    private int activeTick;
    private long support;
    private boolean done;

    PaperMixedProbe(PaperProbe plugin) throws IOException {
        this.plugin = plugin;
        planner = MixedPlanner.load(Path.of(System.getProperty("rgn.minecraft.native")));
        world = Bukkit.getWorlds().getFirst();
        PaperProbe.requireMiscActivation(world);
        require(world.getPlayers().isEmpty(), "mixed probe requires an empty server");
        world.addPluginChunkTicket(0, 0, plugin);
        plugin.getServer().getPluginManager().registerEvents(this, plugin);
    }

    @EventHandler
    public void start(ServerTickStartEvent event) {
        if (done) {
            return;
        }
        try {
            require(Bukkit.isPrimaryThread() && before == null, "mixed calibration tick is out of order");
            if (stage >= STEPS.length) {
                if (journey != null) {
                    journey.start(event.getTickNumber());
                } else {
                    checkPlan(event.getTickNumber());
                }
                return;
            }
            if (body == null) {
                PaperProbe.buildArena(world, false);
                body = new PaperMannequin(world, START);
                var reading = body.read();
                terrain = Terrain.capture(world, REGION, Material.STONE, reading.shape(), reading.identity());
                return;
            }
            require(terrain.current(world), "mixed calibration terrain changed");
            before = body.read();
            activeTick = event.getTickNumber();
            body.drive(STEPS[stage].delta);
        } catch (RuntimeException | Error error) {
            finish(error);
        }
    }

    @EventHandler
    public void end(ServerTickEndEvent event) {
        if (done) {
            return;
        }
        try {
            if (journey != null) {
                endJourney(event.getTickNumber());
                return;
            }
            if (before == null) {
                return;
            }
            require(Bukkit.isPrimaryThread() && event.getTickNumber() == activeTick, "wrong mixed calibration tick");
            var after = body.read();
            var delta = subtract(after.position(), before.position());
            require(after.identity() == before.identity() && terrain.coversShape(after.shape()),
                "mixed calibration body changed");
            var step = STEPS[stage];
            switch (step) {
                case MIXED_APPROACH, MIXED_LIFT -> require(!after.supported()
                    && length(subtract(delta, step.delta)) <= STOP_ERROR, "free displacement differs from request");
                case MIXED_CONTACT, MIXED_SUPPORT -> {
                    require(after.supported() && after.position().y() == SUPPORT_HEIGHT
                        && Math.abs(after.velocity().y()) <= STOP_ERROR, "Paper did not observe physical contact: " + after);
                    long found = terrain.supportAt(after.position());
                    require(found != 0 && (support == 0 || support == found), "wrong calibrated support");
                    support = found;
                    if (step == ContactStep.MIXED_SUPPORT) {
                        require(delta.y() == 0 && Math.abs(delta.x() - step.delta.x()) <= STOP_ERROR,
                            "support command changed tangential movement");
                    }
                }
            }
            plugin.getLogger().info("RGN_MINECRAFT_PASS " + step + " tick=" + (stage + 1)
                + " position=" + after.position() + " displacement=" + delta + " velocity=" + after.velocity()
                + " supported=" + after.supported() + " support=" + (after.supported() ? support : 0));
            before = null;
            if (++stage == STEPS.length) {
                body.remove();
                body = null;
            }
        } catch (RuntimeException | Error error) {
            finish(error);
        }
    }

    private void checkPlan(int tick) {
        var scenario = SCENARIOS[stage - STEPS.length];
        if (body == null) {
            PaperMixedPlan.setup(world, scenario);
            body = new PaperMannequin(world, PaperMixedPlan.START);
            if (scenario == Scenario.MIXED_GUIDE) {
                body.drive(PaperMixedPlan.CONTACT_REQUEST);
                return;
            }
        }
        var reading = body.read();
        var host = new PaperMixedPlan(world, reading);
        var source = new Revision(1, stage + 1);
        if (scenario == Scenario.MIXED_GUIDE) {
            startGuide(tick, reading, host, source);
            return;
        }
        String evidence;
        if (!host.hasArrivalSupport()) {
            require(scenario == Scenario.MIXED_NO_SUPPORT, "unexpected missing arrival support");
            evidence = " refusal=NO_SUPPORT effects=0";
        } else {
            Status status;
            try (var plan = host.open(planner, source)) {
                PaperMixedPlan.finishPlanning(plan);
                status = plan.report().status();
            } catch (PlanningException error) {
                status = error.report().status();
            }
            require(scenario == Scenario.MIXED_OBSTRUCTED && status != Status.READY && host.portCollisions() > 0,
                "unexpected mixed planning result for " + scenario + ": " + status
                    + ", port collisions=" + host.portCollisions());
            evidence = " status=" + status + " port_collisions=" + host.portCollisions()
                + " effects=0";
        }
        require(host.current() && reading.equals(body.read()), "mixed planning changed the world or the body");
        finishScenario(scenario, 0, reading.position(), evidence);
    }

    private void startGuide(int tick, Reading reading, PaperMixedPlan host, Revision source) {
        require(reading.supported() && host.support(reading).orElse(0) == Terrain.SUPPORT
            && reading.position().equals(PaperMixedPlan.START) && length(reading.velocity()) <= STOP_ERROR,
            "initial Paper support did not settle: " + reading);
        guide = host.open(planner, source);
        PaperMixedPlan.finishPlanning(guide);
        var report = guide.report();
        require(report.status() == Status.READY && report.duration() == (int) report.duration()
            && report.phases() >= 5 && host.current() && reading.equals(body.read()), "mixed guide refused: " + report);
        checkGuide(guide, report.phases());
        var observed = new Observation(reading.identity(), source, 1, 0,
            new State(reading.position(), ZERO, host.support(reading), 0), Optional.empty());
        journey = new TickJourney(guide.admit(new Revision(3, 1)), host, body, observed, tick, (int) report.duration());
        journey.start(tick);
    }

    private void endJourney(int tick) {
        var prior = journey.observed();
        var report = journey.end(tick);
        var observed = journey.observed();
        long key = journey.appliedSequence();
        require(observed.source().equals(prior.source()) && key > lastReceipt, "mixed tick used a stale receipt");
        lastReceipt = key;
        if (departure == null && observed.state().support().isEmpty()
            && observed.state().position().y() > PaperMixedPlan.START.y() + STOP_ERROR
            && observed.state().velocity().y() > 0) {
            departure = observed;
        } else if (prior.state().support().isEmpty() && observed.state().support().isPresent()) {
            require(departure != null && reception == null, "mixed guide did not land once after takeoff");
            reception = observed;
        }
        if (report.phase() != Phase.COMPLETED) {
            require(report.phase() == Phase.ACTIVE && report.authority() == Authority.OWNED, "mixed command refused: " + report);
            return;
        }
        require(report.authority() == Authority.FREE && report.arrival().orElseThrow().equals(observed)
            && length(subtract(observed.state().position(), PaperMixedPlan.GOAL)) <= POSITION_ERROR
            && departure != null && reception != null && departure.owner().equals(reception.owner())
            && departure.owner().isPresent() && reception.state().support().equals(observed.state().support())
            && journey.advances() == observed.time(), "mixed guide did not finish under one owner");
        String evidence = " phases=" + guide.report().phases() + " lift_tick=" + departure.time()
            + " lift_velocity=" + departure.state().velocity() + " reception_tick=" + reception.time()
            + " reception_velocity=" + reception.state().velocity() + " support=" + reception.state().support().orElseThrow()
            + " receipt=" + key + " effects=" + journey.advances();
        guide.close();
        guide = null;
        journey = null;
        finishScenario(Scenario.MIXED_GUIDE, observed.time(), observed.state().position(), evidence);
    }

    private void finishScenario(Scenario scenario, double tick, Vec3 position, String evidence) {
        plugin.getLogger().info("RGN_MINECRAFT_PASS " + scenario + " tick=" + tick + " position=" + position + evidence);
        body.remove();
        body = null;
        if (++stage == STEPS.length + SCENARIOS.length) {
            finish(null);
        }
    }

    private static void checkGuide(NavigationPlan plan, long count) {
        var prior = plan.phase(0).orElseThrow().initial();
        int lifts = 0;
        int receptions = 0;
        int free = 0;
        for (long index = 0; index < count; ++index) {
            var phase = plan.phase(index).orElseThrow();
            require(prior.equals(phase.initial()), "discontinuous mixed plan at phase " + index);
            boolean onEntry = phase.initial().support().isPresent();
            boolean onExit = phase.terminal().support().isPresent();
            if (onEntry && !onExit) {
                ++lifts;
            } else if (!onEntry && onExit) {
                ++receptions;
            } else if (!onEntry) {
                ++free;
            }
            prior = phase.terminal();
        }
        require(lifts == 1 && receptions == 1 && free > 0 && prior.support().isPresent(),
            "mixed plan must include both ports and an airborne leg");
    }

    private void finish(Throwable error) {
        done = true;
        try {
            if (body != null) {
                body.remove();
            }
            world.removePluginChunkTickets(plugin);
            if (error == null) {
                plugin.getLogger().info("RGN_MINECRAFT_DONE");
            } else {
                plugin.getLogger().log(Level.SEVERE, "RGN_MINECRAFT_FAIL", error);
            }
        } finally {
            Bukkit.shutdown();
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
