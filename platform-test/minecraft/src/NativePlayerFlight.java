// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Optional;
import org.bukkit.entity.Player;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.CaptureFailure;
import rgn.minecraft.probe.PlayerFlightProgram.Leg;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Revoke;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.search.SampledSearchRequest;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Paper proof and receipt under one native authority for the selected flight. */
final class NativePlayerFlight {
    enum Scenario {
        FREE, BLOCKED, MISSING, LOST, DIRECT, DETOUR, SEALED, ROUTE_MISSING, ROUTE_LOST, SLAB_PASS, SLAB_HIT;

        boolean searched() {
            return switch (this) {
                case DIRECT, DETOUR, SEALED, ROUTE_MISSING, ROUTE_LOST -> true;
                default -> false;
            };
        }

        boolean missing() { return this == MISSING || this == ROUTE_MISSING; }
        boolean lost() { return this == LOST || this == ROUTE_LOST; }
        boolean partial() { return this == SLAB_PASS || this == SLAB_HIT; }

        Status refusal() {
            return switch (this) {
                case BLOCKED, SLAB_HIT -> Status.COLLISION;
                case SEALED -> Status.NO_PATH;
                case MISSING, ROUTE_MISSING -> Status.MISSING_DATA;
                default -> Status.READY;
            };
        }

        int phases() { return this == DETOUR || this == ROUTE_LOST ? 3 : 1; }
    }

    static final class Refusal extends IllegalStateException {
        final Status status;

        Refusal(Status status, Throwable cause) {
            super("Native flight preparation: " + status, cause);
            this.status = status;
        }
    }

    private record Limits(int cells, long work, long input, long trace, long phase, int observationLag,
                          long sourceBytes, long searchBytes, int shapeBoxes) {
        static Limits load() {
            var limits = new Limits(Integer.getInteger("rgn.minecraft.player.flight-cells", 0),
                Long.getLong("rgn.minecraft.player.flight-work", 0),
                Long.getLong("rgn.minecraft.player.flight-input-bytes", 0),
                Long.getLong("rgn.minecraft.player.flight-trace-bytes", 0),
                Long.getLong("rgn.minecraft.player.phase-bytes", 0),
                Integer.getInteger("rgn.minecraft.player.flight-observation-lag", -1),
                Long.getLong("rgn.minecraft.player.flight-route-source-bytes", 0),
                Long.getLong("rgn.minecraft.player.flight-route-search-bytes", 0),
                Integer.getInteger("rgn.minecraft.player.flight-shape-boxes", 0));
            require(limits.cells > 0 && limits.work > 0 && limits.input > 0 && limits.trace > 0 && limits.phase > 0
                && limits.observationLag >= 0,
                "Invalid flight fixture grants");
            return limits;
        }
    }

    private final Player player;
    private final Revision owner;
    private final VolumeTerrain terrain;
    private final List<Leg> legs;
    private final NavigationPlan plan;
    private final MovementExecution execution;
    private final double uncertainty;
    private final double numericTolerance;
    private final int observationLag;
    private Observation observed;
    private Command pending;
    private int legIndex;
    private int compared;
    private int totalCompared;
    private int paperKnot;
    private int deferredTicks;
    private double positionError;
    private double velocityError;
    private double maximumObservedY;

    NativePlayerFlight(Player player, Revision owner, Vec3 start, PlayerFlightPrediction prediction, int driveTicks,
                       int duration, Scenario scenario, PlayerGroundMotion motion) {
        this.player = player;
        this.owner = owner;
        maximumObservedY = start.y();
        uncertainty = motion.positionUncertainty();
        numericTolerance = motion.numericTolerance();
        var limits = Limits.load();
        observationLag = limits.observationLag;
        require(observationLag < duration, "Flight observation lag must fit inside the order");
        var program = PlayerFlightProgram.build(prediction, start, scenario, driveTicks, duration, limits.trace);
        try {
            terrain = program.capture(player, scenario, limits.cells, limits.shapeBoxes, uncertainty);
        } catch (CaptureFailure error) {
            throw new Refusal(error.status, error);
        }
        var source = new Revision(player.getWorld().getUID().getMostSignificantBits() | 1L, owner.revision());
        var initial = program.legs().getFirst().move().initial();
        var settings = new PreparationSettings(uncertainty, numericTolerance, 0, duration);
        var bounds = new PreparationLimits(limits.work, limits.input, program.legs().size(),
            program.legs().size(), limits.phase, limits.phase, limits.phase, limits.phase);
        try {
            var planner = MovementPreparation.load(Path.of(System.getProperty("rgn.minecraft.native")));
            plan = prepare(planner, program, source, scenario, settings, bounds, limits);
        } catch (IOException error) {
            throw new IllegalStateException("Cannot load native flight planning", error);
        } catch (PlanningException error) {
            throw new Refusal(error.report().status(), error);
        }
        try {
            var report = plan.report();
            if (report.status() != Status.READY) {
                throw new Refusal(report.status(), null);
            }
            require(scenario.refusal() == Status.READY && terrain.current() && report.phases() == scenario.phases(),
                "Flight preparation disagrees with scene");
            var selected = new ArrayList<Leg>(scenario.phases());
            for (int index = 0; index < scenario.phases(); ++index) {
                var phase = plan.phase(index).orElseThrow();
                // The fixture declares at most four model choices.
                var leg = program.legs().stream().filter(candidate -> candidate.move().model().equals(phase.model()))
                    .findFirst().orElseThrow();
                require(leg.move().initial().equals(phase.initial()) && leg.terminal().equals(phase.terminal())
                    && leg.ticks() == phase.duration(), "Flight selection changed its declared state or clock");
                selected.add(leg);
            }
            legs = List.copyOf(selected);
            execution = plan.admit(owner);
        } catch (RuntimeException | Error error) {
            plan.close();
            throw error;
        }
        observed = new Observation(player.getEntityId(), source, 1, 0, initial, Optional.empty());
    }

    private NavigationPlan prepare(MovementPreparation planner, PlayerFlightProgram program, Revision source, Scenario scenario,
                         PreparationSettings settings, PreparationLimits bounds, Limits limits) {
        var request = new Revision(2, owner.revision());
        var direct = program.legs().getFirst();
        if (!scenario.searched()) {
            return planner.prepare(new MovementSequenceRequest(source, request, player.getEntityId(), ZERO,
                direct.move().initial(), direct.terminal(), List.of(), List.of(direct.move()),
                List.of(new MovementSequenceRequest.Phase(0, direct.terminal(), direct.ticks())), settings, bounds),
                new SampledVolume(terrain, direct.move()));
        }
        var validators = new HashMap<Revision, SampledVolume>();
        var moves = program.legs().stream().map(Leg::move).toList();
        for (var move : moves) {
            validators.put(move.model(), new SampledVolume(terrain, move));
        }
        var nodes = program.nodes();
        var graph = new SampledSearchRequest(source, request, player.getEntityId(), ZERO, nodes, 0, nodes.size() - 1,
            moves, SearchStrategy.DIJKSTRA, settings, new SampledSearchRequest.Limits(bounds, nodes.size(), limits.sourceBytes,
                nodes.size(), moves.size() + 1, limits.searchBytes, limits.phase));
        var result = planner.open(graph, (body, phase, reference, available) -> {
            var validator = validators.get(phase.model());
            return validator == null ? new Validation(Status.REFUSED, 0)
                : validator.validate(body, phase, reference, available);
        });
        try {
            for (int slice = 0; slice <= nodes.size() && result.report().status() == Status.PLANNING; ++slice) {
                result.advance(1);
            }
            require(result.report().status() != Status.PLANNING, "Finite fixture search did not settle");
            return result;
        } catch (RuntimeException | Error error) {
            result.close();
            throw error;
        }
    }

    long begin() {
        return propose(CommandKind.BEGIN).sequence();
    }

    long advance(Sample sample) {
        require(sample.position().equals(observed.state().position()), "Flight moved while the port was arming");
        acknowledge(sample, observed.time(), Optional.of(owner), Event.BEGAN);
        var command = propose(CommandKind.ADVANCE);
        require(command.begin() == 0 && command.end() == duration() && command.phaseFinal()
            && command.finalAdvance() == finalLeg() && command.phase().model().equals(leg().move().model()),
            "Flight command does not cover the declared window");
        return command.sequence();
    }

    long transition(Sample sample) {
        require(advancing() && !finalLeg() && compared == duration()
            && sample.position().equals(leg().terminal().position()), "Flight junction needs exact observed rest");
        acknowledge(sample, observed.time() + duration(), Optional.of(owner), Event.ADVANCED);
        ++legIndex;
        compared = 0;
        paperKnot = 0;
        return propose(CommandKind.TRANSITION).sequence();
    }

    boolean advancing() { return pending != null && pending.kind() == CommandKind.ADVANCE; }
    boolean finalLeg() { return legIndex + 1 == legs.size(); }
    Leg leg() { return legs.get(legIndex); }
    int duration() { return leg().ticks(); }
    int phases() { return legs.size(); }
    double rise() { return maximumObservedY - legs.getFirst().move().initial().position().y(); }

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
        maximumObservedY = Math.max(maximumObservedY, reading.sample().position().y());
        velocityError = Math.max(velocityError, velocity);
        ++compared;
        ++totalCompared;
    }

    private State knot(int tick) {
        var move = leg().move();
        return tick == 0 ? move.initial() : move.steps().get(tick - 1).terminal();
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
        require(finalLeg() && compared == duration()
            && length(subtract(sample.position(), leg().terminal().position())) <= uncertainty,
            "Observed flight did not finish the declared trace");
        acknowledge(sample, observed.time() + duration(), Optional.empty(), Event.COMPLETED);
        require(execution.report().authority() == Authority.FREE
            && execution.report().arrival().orElseThrow().equals(observed), "Flight arrival must be observed");
        long work = execution.report().work();
        plan.close();
        var delta = subtract(sample.position(), legs.getFirst().move().initial().position());
        return " ticks=" + totalCompared + " dx=" + delta.x() + " dy=" + delta.y() + " positionError=" + positionError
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
        require(advancing() && finalLeg() && compared == duration() - 1 && owner.equals(confirmation.owner())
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
            && report.arrival().isEmpty()
            && length(subtract(sample.position(), legs.getFirst().move().initial().position())) > uncertainty,
            "Physical rest must preserve the unknown outcome of a flight with effects");
        try {
            plan.close();
        } catch (PlanningException error) {
            if (error.report().status() == Status.AUTHORITY_UNRESOLVED) {
                return " sequence=" + pending.sequence() + " compared=" + totalCompared;
            }
            throw error;
        }
        throw new IllegalStateException("Native plan closed with unresolved flight authority");
    }

    private MovementExecution.Report unknownReceipt() {
        return execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.UNKNOWN,
            Issue.NONE, Status.READY, Optional.empty()));
    }

    private Command propose(CommandKind kind) {
        pending = execution.propose(observed, duration()).command().orElseThrow();
        require(pending.kind() == kind, "Unexpected flight command");
        return pending;
    }

    private void acknowledge(Sample sample, double elapsed, Optional<Revision> holder, Event expected) {
        var state = new State(sample.position(), ZERO, observed.state().support(), observed.state().hostState());
        observed = new Observation(observed.body(), observed.source(), observed.version() + 1, elapsed, state, holder);
        var result = execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.APPLIED,
            Issue.NONE, Status.READY, Optional.of(observed)));
        pending = null;
        require(result.event() == expected, "Native flight receipt was refused: " + result);
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
