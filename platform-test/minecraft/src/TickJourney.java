// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.Predicate;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;

/** Owns the command and receipts for one physically observed body. */
final class TickJourney {
    private static final long SAMPLE_CREDITS = 16;

    interface Body {
        Reading read();
        void drive(Vec3 delta);
    }

    interface Collision {
        boolean current();
        int cellCount();
        Bounds shape();
        boolean coversShape(Bounds actual);
        OptionalLong support();
        Validation swept(Bounds envelope, long work);

        default OptionalLong support(Reading reading) { return support(); }

        default Validation swept(Command command, Vec3 from, Vec3 to, Bounds envelope, long work) {
            return swept(envelope, work);
        }

        default Vec3 actuatorDelta(Command command, Vec3 delta) { return delta; }

        default Vec3 observedVelocity(Reading reading, Vec3 displacement) { return displacement; }
    }

    private record GroundCollision(Terrain terrain, Predicate<Terrain> live) implements Collision {
        public boolean current() { return live.test(terrain); }
        public int cellCount() { return terrain.cellCount(); }
        public Bounds shape() { return terrain.shape(); }
        public boolean coversShape(Bounds actual) { return terrain.coversShape(actual); }
        public OptionalLong support() { return OptionalLong.of(Terrain.SUPPORT); }
        public Validation swept(Bounds envelope, long work) { return terrain.swept(envelope, work); }
    }

    record Reading(long identity, Vec3 position, Bounds shape, Vec3 velocity,
                   boolean supported, boolean valid) {}
    record Step(Vec3 delta, Bounds sweep) {}
    record Prepared(Command command, Step step) {
        Bounds sweep() { return step.sweep(); }
    }

    private final MovementExecution execution;
    private final Body body;
    private final int firstTick;
    private final int duration;
    private final double timeOrigin;
    private Collision collision;
    private Revision collisionSource;
    private Observation observed;
    private Command pending;
    private long appliedSequence;
    private int advances;
    private int transitions;
    private long calls;
    private long hostWork;
    private long liveReads;

    TickJourney(MovementExecution execution, Terrain terrain, Body body,
                Predicate<Terrain> currentTerrain, Observation initial, int firstTick, int duration) {
        this(execution, new GroundCollision(terrain, currentTerrain), body, initial, firstTick, duration);
    }

    TickJourney(MovementExecution execution, Collision collision, Body body,
                Observation initial, int firstTick, int duration) {
        this.execution = execution;
        this.collision = collision;
        this.body = body;
        this.observed = initial;
        this.collisionSource = initial.source();
        this.timeOrigin = initial.time();
        this.firstTick = firstTick;
        this.duration = duration;
    }

    Observation observed() { return observed; }
    long appliedSequence() { return appliedSequence; }
    MovementExecution execution() { return execution; }
    boolean awaitingTick() { return pending != null; }
    int advances() { return advances; }
    int transitions() { return transitions; }
    long calls() { return calls; }
    long hostWork() { return hostWork; }
    long liveReads() { return liveReads; }

    void requestStop() {
        require(pending == null && length(observed.state().velocity()) > STOP_ERROR,
            "stop requires a settled moving observation");
        requestInterruption();
    }

    private void requestInterruption() {
        ++calls;
        var stop = execution.requestInterruption();
        require(stop.interruptionRequested() && stop.pendingSequence() == 0
            && stop.authority() == Authority.OWNED, "stop requires the existing authority");
    }

    void beginBraking(int tick, long sequence) {
        beforeTick(tick);
        require(sequence == appliedSequence, "braking proof used another receipt");
        requestInterruption();
        var command = propose();
        require(command.kind() == CommandKind.INTERRUPT && command.sequence() == sequence + 1
            && command.before().equals(observed) && observed.owner().equals(Optional.of(command.execution())),
            "interruption does not match the proved boundary");
        pending = command;
    }

    void reportUnknownBraking() {
        require(pending != null && pending.kind() == CommandKind.INTERRUPT, "no braking command");
        var report = receipt(pending, Disposition.UNKNOWN, Optional.empty());
        require(report.authority() == Authority.UNKNOWN && report.pendingSequence() == pending.sequence()
            && execution.propose(observed, 1).command().isEmpty(), "unknown braking could repeat an effect");
    }

    void finishBraking(int tick, Reading stopped) {
        require(pending != null && pending.kind() == CommandKind.INTERRUPT, "no braking command");
        require(horizontal(stopped.velocity()) <= STOP_ERROR, "Paper did not stop");
        var finalReading = next(stopped, timeAt(tick) + 1, Fixture.ZERO, Optional.empty());
        var report = receipt(pending, Disposition.APPLIED, Optional.of(finalReading));
        require(report.phase() == Phase.INTERRUPTED && report.authority() == Authority.FREE
            && report.pendingSequence() == 0 && report.arrival().isEmpty(), "braking did not release authority");
        observed = finalReading;
        pending = null;
    }

    void requestStopAfterEdit(Terrain replacement, Revision source) {
        require(pending == null, "prior tick did not settle its command");
        require(collision instanceof GroundCollision, "only Ground supports terrain replacement");
        var ground = (GroundCollision) collision;
        require(source.identity() == collisionSource.identity() && source.revision() > collisionSource.revision(),
            "edited collision source must advance the world revision");
        requestStop();
        collision = new GroundCollision(replacement, ground.live());
        collisionSource = source;
    }

    void start(int tick) {
        publish(prepare(tick));
    }

    Command proposeBegin(int tick) {
        beforeTick(tick);
        var command = propose();
        require(command.kind() == CommandKind.BEGIN && command.before().equals(observed),
            "group start needs an exact begin");
        return command;
    }

    void confirmBegin(Command command) {
        claim(command, checkedReading());
    }

    MovementExecution.Report decline(Command command) {
        return receipt(command, Disposition.DECLINED, Optional.of(observed));
    }

    void releaseDeclinedAtRest(int tick, Reading stopped) {
        require(pending == null && timeAt(tick) == observed.time()
            && stopped.position().equals(observed.state().position())
            && observed.state().velocity().equals(Fixture.ZERO)
            && horizontal(stopped.velocity()) <= STOP_ERROR,
            "only an observed stationary body can release without a physical stop");
        var command = propose();
        require(command.kind() == CommandKind.INTERRUPT && command.before().equals(observed)
            && observed.owner().equals(Optional.of(command.execution())),
            "declined effect did not request interruption of its owner");
        pending = command;
        finishBraking(tick, stopped);
    }

    private Reading beforeTick(int tick) {
        require(pending == null, "prior tick did not settle its command");
        require(timeAt(tick) == observed.time() && observed.time() - timeOrigin < duration,
            "unexpected start tick");
        var before = checkedReading();
        require(before.position().equals(observed.state().position()),
            "body moved outside the observed tick");
        return before;
    }

    Prepared prepare(int tick) {
        var before = beforeTick(tick);
        var command = propose();
        require(collisionSource.equals(observed.source()) || command.kind() == CommandKind.INTERRUPT,
            "a revised collision snapshot only permits the stop");
        if (command.kind() == CommandKind.BEGIN || command.kind() == CommandKind.TRANSITION) {
            claim(command, before);
            command = propose();
        }
        return prepareEffect(command);
    }

    private void claim(Command command, Reading before) {
        boolean begin = command.kind() == CommandKind.BEGIN;
        var owner = Optional.of(command.execution());
        require((begin || command.kind() == CommandKind.TRANSITION)
            && command.before().equals(observed) && before.position().equals(observed.state().position())
            && (begin ? observed.owner().isEmpty() : observed.owner().equals(owner)),
            "phase authority does not match observed body");
        var claimed = next(before, observed.time(), observed.state().velocity(), owner);
        require(receipt(command, Disposition.APPLIED, Optional.of(claimed)).phase() == Phase.ACTIVE,
            "phase receipt refused");
        if (!begin) {
            ++transitions;
        }
        observed = claimed;
    }

    MovementExecution.Report end(int tick) {
        require(pending != null, "no physical command at end of tick");
        var command = pending;
        try {
            require(timeAt(tick) == observed.time(), "unexpected end tick");
            var after = checkedReading();
            var velocity = subtract(after.position(), observed.state().position());
            boolean release = command.finalAdvance() || command.kind() == CommandKind.INTERRUPT;
            if (release) {
                double residual = after.supported() ? horizontal(after.velocity()) : length(after.velocity());
                require(length(velocity) <= STOP_ERROR && residual <= STOP_ERROR,
                    "physical motion remains after release request: " + velocity + ", " + after.velocity());
            }
            var result = next(after, observed.time() + 1, collision.observedVelocity(after, velocity),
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

    private double timeAt(int tick) {
        return timeOrigin + ((long) tick - firstTick);
    }

    private Command propose() {
        ++calls;
        var proposal = execution.propose(observed, 1);
        return proposal.command().orElseThrow(() -> new IllegalStateException("No command: " + proposal.report()));
    }

    private Prepared prepareEffect(Command command) {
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
            require(command.end() - command.begin() <= 1, "unsupported controller interval");
            var step = step(current, target);
            var clearance = collision.swept(command, current, target, step.sweep(), collision.cellCount());
            require(clearance.status() == Status.READY, "tick sweep: " + clearance.status());
            hostWork += clearance.work();
            return new Prepared(command, new Step(collision.actuatorDelta(command, step.delta()), step.sweep()));
        } catch (RuntimeException | Error error) {
            try {
                receipt(command, Disposition.DECLINED, Optional.of(observed));
            } catch (RuntimeException | Error receiptError) {
                error.addSuppressed(receiptError);
            }
            throw error;
        }
    }

    void publish(Prepared prepared) {
        var command = prepared.command();
        require(pending == null && command.before().equals(observed), "staged command is stale");
        pending = command;
        drive(prepared.step());
    }

    Step step(Vec3 current, Vec3 target) {
        var delta = subtract(target, current);
        require(collision.support().isEmpty() || Math.abs(delta.y()) <= POSITION_ERROR,
            "unsupported Ground controller step");
        return new Step(delta, Terrain.between(current, target, collision.shape()));
    }

    Status brakingClearance(Step step) {
        var low = step.sweep().minimum();
        var high = step.sweep().maximum();
        var envelope = new Bounds(new Vec3(low.x() - POSITION_ERROR, low.y(), low.z() - POSITION_ERROR),
            new Vec3(high.x() + POSITION_ERROR, high.y(), high.z() + POSITION_ERROR));
        var clearance = collision.swept(envelope, collision.cellCount());
        hostWork += clearance.work();
        return clearance.status();
    }

    void drive(Step step) {
        require(pending != null, "drive without a pending command");
        try {
            body.drive(step.delta());
        } catch (RuntimeException | Error error) {
            unknown(pending, error);
            throw error;
        }
    }

    Reading checkedReading() {
        require(collision.current(), "live collision coverage changed");
        liveReads += collision.cellCount();
        var reading = body.read();
        require(reading.valid() && reading.supported() == collision.support(reading).isPresent()
            && reading.identity() == observed.body() && collision.coversShape(reading.shape()),
            "live body or support changed");
        return reading;
    }

    private Observation next(Reading reading, double time, Vec3 velocity, Optional<Revision> owner) {
        var state = new State(reading.position(), velocity, collision.support(reading), observed.state().hostState());
        // A stop after an edit still compares against the last confirmed command
        // origin. Only the newly read physical outcome carries the new revision.
        return new Observation(reading.identity(), collisionSource, observed.version() + 1, time, state, owner);
    }

    private MovementExecution.Report receipt(Command command, Disposition disposition,
                                           Optional<Observation> result) {
        ++calls;
        var report = execution.acknowledge(new Receipt(command.execution(), command.sequence(), disposition,
            disposition == Disposition.DECLINED ? Issue.DECLINED : Issue.NONE, Status.READY, result));
        if (disposition == Disposition.APPLIED && report.pendingSequence() == 0) {
            appliedSequence = command.sequence();
        }
        return report;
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
