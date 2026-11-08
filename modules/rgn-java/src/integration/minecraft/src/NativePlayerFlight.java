// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import org.bukkit.Material;
import org.bukkit.entity.Player;
import rgn.GroundExecution;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Event;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.PlayerFlightPrediction.Trace;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Revoke;

import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Paper proof and receipt for one sampled Creative flight and its neutral tail. */
final class NativePlayerFlight {
    enum Scenario { FREE, BLOCKED, MISSING, LOST }

    private record Limits(int cells, long work, long input, long trace, long phase, int observationLag) {
        static Limits load() {
            var limits = new Limits(Integer.getInteger("rgn.minecraft.player.flight-cells", 0),
                Long.getLong("rgn.minecraft.player.flight-work", 0),
                Long.getLong("rgn.minecraft.player.flight-input-bytes", 0),
                Long.getLong("rgn.minecraft.player.flight-trace-bytes", 0),
                Long.getLong("rgn.minecraft.player.phase-bytes", 0),
                Integer.getInteger("rgn.minecraft.player.flight-observation-lag", -1));
            require(limits.cells > 0 && limits.work > 0 && limits.input > 0 && limits.trace > 0 && limits.phase > 0
                && limits.observationLag >= 0,
                "Invalid flight fixture grants");
            return limits;
        }
    }

    private final Player player;
    private final Revision owner;
    private final VolumeTerrain terrain;
    private final Trace trace;
    private final Plan plan;
    private final GroundExecution execution;
    private final double uncertainty;
    private final double numericTolerance;
    private final int observationLag;
    private Observation observed;
    private Command pending;
    private int compared;
    private int paperKnot;
    private int deferredTicks;
    private double positionError;
    private double velocityError;

    NativePlayerFlight(Player player, Revision owner, Trace trace, Scenario scenario, PlayerGroundMotion motion) {
        this.player = player;
        this.owner = owner;
        this.trace = trace;
        uncertainty = motion.positionUncertainty();
        numericTolerance = motion.numericTolerance();
        var limits = Limits.load();
        observationLag = limits.observationLag;
        require(observationLag < trace.steps().size(), "Flight observation lag must fit inside the order");
        terrain = capture(player, trace, scenario, limits.cells, uncertainty);
        var source = new Revision(player.getWorld().getUID().getMostSignificantBits() | 1L, owner.revision());
        var initial = trace.initial();
        var terminal = trace.steps().getLast().terminal();
        int duration = trace.steps().size();
        var move = new SampledMove(new Revision(1, 1), initial, trace.steps(), Contact.ENDPOINT_SUPPORT,
            0, 0, limits.trace);
        var request = new GroundSequenceRequest(source, new Revision(2, owner.revision()), player.getEntityId(), ZERO,
            initial, terminal, List.of(), List.of(move),
            List.of(new GroundSequenceRequest.Phase(0, terminal, duration)),
            new GroundSequenceRequest.Settings(uncertainty, numericTolerance, 0, duration),
            new GroundSequenceRequest.Limits(limits.work, limits.input, 1, 1,
                limits.phase, limits.phase, limits.phase, limits.phase));
        try {
            plan = GroundPlanner.load(Path.of(System.getProperty("rgn.minecraft.native")))
                .prepare(request, new SampledVolume(terrain, move));
        } catch (IOException error) {
            throw new IllegalStateException("Cannot load native flight planning", error);
        }
        try {
            require((scenario == Scenario.FREE || scenario == Scenario.LOST) && terrain.current()
                && plan.phase(0).orElseThrow().terminal().equals(terminal), "Flight preparation disagrees with scene");
            execution = plan.admit(owner);
        } catch (RuntimeException | Error error) {
            plan.close();
            throw error;
        }
        observed = new Observation(player.getEntityId(), source, 1, 0, initial, Optional.empty());
    }

    private static VolumeTerrain capture(Player player, Trace trace, Scenario scenario, int cells, double uncertainty) {
        var world = player.getWorld();
        var initial = trace.initial().position();
        var terminal = trace.steps().getLast().terminal().position();
        var shape = Terrain.relative(player.getBoundingBox(), initial);
        // The +X/+Y test trace is monotone, including its neutral tail. Pad
        // each face by one cell so closed body contact stays inside coverage.
        var body = Terrain.between(initial, terminal, shape);
        var min = body.minimum();
        var max = body.maximum();
        int maxX = scenario == Scenario.MISSING ? floor(terminal.x()) : ceil(max.x() + uncertainty) + 1;
        var region = new Region(floor(min.x() - uncertainty) - 1, maxX,
            floor(min.y() - uncertainty) - 1, ceil(max.y() + uncertainty) + 1,
            floor(min.z() - uncertainty) - 1, ceil(max.z() + uncertainty) + 1);
        region.cellCount(cells);
        require(region.loaded(world), "Flight capture requires loaded chunks");
        if (scenario == Scenario.BLOCKED) {
            var obstruction = world.getBlockAt(floor(terminal.x()), floor(terminal.y()), floor(terminal.z()));
            require(obstruction.getType().isAir(), "Flight obstruction must be placed in air");
            obstruction.setType(Material.STONE, false);
        }
        var snapshot = BlockSnapshot.capture(world, region, Material.STONE, cells);
        return new VolumeTerrain(snapshot, () -> snapshot.current(world), ZERO, shape, player.getEntityId(), uncertainty);
    }

    long begin() {
        return propose(CommandKind.BEGIN).sequence();
    }

    long advance(Sample sample) {
        require(sample.position().equals(observed.state().position()), "Flight moved while the port was arming");
        acknowledge(sample, 0, Optional.of(owner), Event.BEGAN);
        var command = propose(CommandKind.ADVANCE);
        require(command.begin() == 0 && command.end() == trace.steps().size() && command.finalAdvance(),
            "Flight command does not cover the declared window");
        return command.sequence();
    }

    boolean advancing() { return pending != null && pending.kind() == CommandKind.ADVANCE; }
    int duration() { return trace.steps().size(); }

    void verifyWorld(Sample sample) {
        Bounds actual = Terrain.relative(player.getBoundingBox(), sample.position());
        // O(C) live block reads for the C-cell capture and O(1) scratch.
        // Paper calls this once per server tick, not per client application.
        require(terrain.current() && terrain.coversShape(actual), "World or body changed during admitted flight");
    }

    // Each packet checks its client knot in O(1), plus at most L+1 Paper
    // positions for a configured lag of L ticks. No extra trace storage.
    void compare(Applied applied, Reading reading) {
        if (!advancing()) {
            require(length(applied.velocity()) <= numericTolerance
                && length(applied.displacement()) <= numericTolerance
                && reading.sample().position().equals(observed.state().position()), "Flight arming was not at rest");
            return;
        }
        require(applied.step() == compared + 1 && !reading.clientGroundFlag(), "Flight trace lost an airborne tick");
        var before = knot(compared);
        var next = knot(compared + 1);
        var displacement = subtract(next.position(), before.position());
        double velocity = length(subtract(applied.velocity(), next.velocity()));
        double stepError = length(subtract(applied.displacement(), displacement));
        require(velocity <= numericTolerance && stepError <= numericTolerance,
            "Flight sample " + applied.step() + " diverged: velocity=" + velocity + " displacement=" + stepError);
        matchPaper(applied.step(), reading.sample().position());
        velocityError = Math.max(velocityError, velocity);
        ++compared;
    }

    private State knot(int tick) {
        return tick == 0 ? trace.initial() : trace.steps().get(tick - 1).terminal();
    }

    private void matchPaper(int step, Vec3 position) {
        for (int tick = step; tick >= Math.max(paperKnot, step - observationLag); --tick) {
            double error = length(subtract(position, knot(tick).position()));
            if (error <= uncertainty) {
                paperKnot = tick;
                if (tick < step) {
                    ++deferredTicks;
                }
                positionError = Math.max(positionError, error);
                return;
            }
        }
        throw new IllegalStateException("Paper flight observation left the bounded trace at step " + step
            + " error=" + length(subtract(position, knot(step).position())));
    }

    String complete(Sample sample) {
        require(compared == duration()
            && length(subtract(sample.position(), trace.steps().getLast().terminal().position())) <= uncertainty,
            "Observed flight did not finish the declared trace");
        acknowledge(sample, duration(), Optional.empty(), Event.COMPLETED);
        require(execution.report().authority() == Authority.FREE
            && execution.report().arrival().orElseThrow().equals(observed), "Flight arrival must be observed");
        long work = execution.report().work();
        plan.close();
        var delta = subtract(sample.position(), trace.initial().position());
        return " ticks=" + compared + " dx=" + delta.x() + " dy=" + delta.y() + " positionError=" + positionError
            + " velocityError=" + velocityError + " deferredTicks=" + deferredTicks + " work=" + work;
    }

    void unresolved() {
        if (pending != null) {
            unknownReceipt();
        } else if (execution.report().authority() == Authority.FREE) {
            plan.close();
        } else {
            execution.requestInterruption();
        }
    }

    void loseFinalApplication(Revoke confirmation) {
        require(advancing() && compared == duration() - 1 && owner.equals(confirmation.owner())
            && pending.sequence() == confirmation.sequence(), "Wrong application missing from flight");
        var report = unknownReceipt();
        require(report.authority() == Authority.UNKNOWN && report.phase() == Phase.AWAITING_RECEIPT
            && report.issue() == Issue.OUTCOME_UNKNOWN && report.pendingSequence() == pending.sequence()
            && execution.propose(observed, duration()).command().isEmpty(),
            "Missing flight application did not retain its native authority");
    }

    String completeUnknown(Sample sample) {
        var report = execution.report();
        require(report.authority() == Authority.UNKNOWN && report.pendingSequence() == pending.sequence()
            && report.arrival().isEmpty() && length(subtract(sample.position(), trace.initial().position())) > uncertainty,
            "Physical rest must preserve the unknown outcome of a flight with effects");
        try {
            plan.close();
        } catch (PlanningException error) {
            if (error.report().status() == Status.AUTHORITY_UNRESOLVED) {
                return " sequence=" + pending.sequence() + " compared=" + compared;
            }
            throw error;
        }
        throw new IllegalStateException("Native plan closed with unresolved flight authority");
    }

    private GroundExecution.Report unknownReceipt() {
        return execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.UNKNOWN,
            Issue.NONE, Status.READY, Optional.empty()));
    }

    private Command propose(CommandKind kind) {
        pending = execution.propose(observed, duration()).command().orElseThrow();
        require(pending.kind() == kind, "Unexpected flight command");
        return pending;
    }

    private void acknowledge(Sample sample, int elapsed, Optional<Revision> holder, Event expected) {
        var state = new State(sample.position(), ZERO, observed.state().support(), observed.state().hostState());
        observed = new Observation(observed.body(), observed.source(), observed.version() + 1, elapsed, state, holder);
        var result = execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.APPLIED,
            Issue.NONE, Status.READY, Optional.of(observed)));
        pending = null;
        require(result.event() == expected, "Native flight receipt was refused: " + result);
    }

    private static int floor(double coordinate) { return (int) Math.floor(coordinate); }
    private static int ceil(double coordinate) { return (int) Math.ceil(coordinate); }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
