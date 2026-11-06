// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.BooleanSupplier;
import rgn.GroundExecution;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;

/** Joins one RGN command to one host tick and its physical reading. */
final class TickJourney {
    private static final long SAMPLE_CREDITS = 16;

    interface Body {
        Reading read();
        void drive(double x, double z);
    }

    record Reading(long identity, Vec3 position, Bounds shape, Vec3 velocity,
                   boolean supported, boolean valid) {}

    private final GroundExecution execution;
    private final Terrain terrain;
    private final Body body;
    private final BooleanSupplier currentTerrain;
    private final int firstTick;
    private final int duration;
    private Observation observed;
    private Command pending;
    private int advances;
    private long calls;
    private long hostWork;
    private long liveReads;

    TickJourney(GroundExecution execution, Terrain terrain, Body body,
                BooleanSupplier currentTerrain, Observation initial, int firstTick, int duration) {
        this.execution = execution;
        this.terrain = terrain;
        this.body = body;
        this.currentTerrain = currentTerrain;
        this.observed = initial;
        this.firstTick = firstTick;
        this.duration = duration;
    }

    Observation observed() { return observed; }
    boolean awaitingTick() { return pending != null; }
    int advances() { return advances; }
    long calls() { return calls; }
    long hostWork() { return hostWork; }
    long liveReads() { return liveReads; }

    void requestStop() {
        require(pending == null && length(observed.state().velocity()) > STOP_ERROR,
            "stop requires a settled moving observation");
        ++calls;
        execution.requestInterruption();
    }

    void start(int tick) {
        require(pending == null, "prior tick did not settle its command");
        require((long) tick - firstTick == observed.time() && observed.time() < duration,
            "unexpected start tick");
        var before = checkedReading();
        require(before.position().equals(observed.state().position()),
            "body moved outside the observed tick");
        var command = propose();
        if (command.kind() == CommandKind.BEGIN || command.kind() == CommandKind.TRANSITION) {
            boolean begin = command.kind() == CommandKind.BEGIN;
            var owner = Optional.of(command.execution());
            require(command.before().equals(observed)
                && (begin ? observed.owner().isEmpty() : observed.owner().equals(owner)),
                "phase authority does not match observed body");
            var claimed = next(before, observed.time(), observed.state().velocity(), owner);
            require(receipt(command, Disposition.APPLIED, Optional.of(claimed)).phase() == Phase.ACTIVE,
                "phase receipt refused");
            observed = claimed;
            command = propose();
        }
        dispatch(command);
    }

    GroundExecution.Report end(int tick) {
        require(pending != null, "no physical command at end of tick");
        var command = pending;
        try {
            require((long) tick - firstTick == observed.time(), "unexpected end tick");
            var after = checkedReading();
            var velocity = subtract(after.position(), observed.state().position());
            boolean release = command.finalAdvance() || command.kind() == CommandKind.INTERRUPT;
            if (release) {
                require(length(velocity) <= STOP_ERROR && horizontal(after.velocity()) <= STOP_ERROR,
                    "physical motion remains after release request: " + velocity + ", " + after.velocity());
            }
            var result = next(after, observed.time() + 1, velocity,
                release ? Optional.empty() : observed.owner());
            var report = receipt(command, Disposition.APPLIED, Optional.of(result));
            require(report.pendingSequence() == 0, "physical receipt remains unresolved: " + report);
            observed = result;
            pending = null;
            if (command.kind() == CommandKind.ADVANCE) {
                ++advances;
            }
            return report;
        } catch (RuntimeException | Error error) {
            unknown(command, error);
            throw error;
        }
    }

    private Command propose() {
        ++calls;
        var proposal = execution.propose(observed, 1);
        return proposal.command().orElseThrow(() -> new IllegalStateException("No command: " + proposal.report()));
    }

    private void dispatch(Command command) {
        Vec3 delta;
        try {
            require(command.before().equals(observed) && observed.owner().equals(Optional.of(command.execution())),
                "command does not match the observation and owner");
            var current = observed.state().position();
            var target = current;
            if (command.kind() == CommandKind.ADVANCE) {
                ++calls;
                var sampled = execution.samplePending(command.sequence(), observed.source(), SAMPLE_CREDITS);
                require(sampled.status() == Status.READY, "reference refused: " + sampled.status());
                hostWork += sampled.work();
                target = sampled.references().orElseThrow().end().position();
            } else {
                require(command.kind() == CommandKind.INTERRUPT, "unexpected physical command");
            }
            var clearance = terrain.swept(Terrain.between(current, target, terrain.shape()), terrain.cellCount());
            require(clearance.status() == Status.READY, "tick sweep: " + clearance.status());
            hostWork += clearance.work();
            delta = subtract(target, current);
            require(command.end() - command.begin() <= 1 && Math.abs(delta.y()) <= POSITION_ERROR,
                "unsupported controller step");
        } catch (RuntimeException | Error error) {
            try {
                receipt(command, Disposition.DECLINED, Optional.of(observed));
            } catch (RuntimeException | Error receiptError) {
                error.addSuppressed(receiptError);
            }
            throw error;
        }
        pending = command;
        try {
            body.drive(delta.x(), delta.z());
        } catch (RuntimeException | Error error) {
            unknown(command, error);
            throw error;
        }
    }

    private Reading checkedReading() {
        require(currentTerrain.getAsBoolean(), "live collision coverage changed");
        liveReads += terrain.cellCount();
        var reading = body.read();
        require(reading.valid() && reading.supported() && reading.identity() == observed.body()
            && terrain.coversShape(reading.shape()), "live body or support changed");
        return reading;
    }

    private Observation next(Reading reading, double time, Vec3 velocity, Optional<Revision> owner) {
        var state = new State(reading.position(), velocity, OptionalLong.of(Terrain.SUPPORT), 0);
        return new Observation(reading.identity(), observed.source(), observed.version() + 1, time, state, owner);
    }

    private GroundExecution.Report receipt(Command command, Disposition disposition,
                                           Optional<Observation> result) {
        ++calls;
        return execution.acknowledge(new Receipt(command.execution(), command.sequence(), disposition,
            disposition == Disposition.DECLINED ? Issue.DECLINED : Issue.NONE, Status.READY, result));
    }

    private void unknown(Command command, Throwable error) {
        try {
            receipt(command, Disposition.UNKNOWN, Optional.empty());
        } catch (RuntimeException | Error receiptError) {
            error.addSuppressed(receiptError);
        }
    }

    static Vec3 subtract(Vec3 a, Vec3 b) {
        return new Vec3(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
    }

    static double length(Vec3 value) {
        return Math.hypot(Math.hypot(value.x(), value.y()), value.z());
    }

    static double horizontal(Vec3 value) {
        return Math.hypot(value.x(), value.z());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
