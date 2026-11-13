// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.Optional;
import java.util.function.UnaryOperator;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.References;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.support.QueryContext;
import rgn.movement.HostMovementModel;

/** Deterministic test host. The planner's positions and velocities never become receipts directly. */
final class ExecutionDriver {
    /** Test model work is spent in the real callback context before publishing a value. */
    static <T> HostMovementModel.Result<T> modelResult(QueryContext context, Status status, T value,
                                                       long credits) {
        context.consume(credits);
        return new HostMovementModel.Result<>(status, value);
    }
    static final long SAMPLE_WORK = 16;
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final double BRAKE_ACCELERATION = 6;

    Observation current;
    int effects;
    boolean acceptRetarget;
    private Revision lastExecution;
    private long lastSequence;
    private MovementPhase replacement;

    ExecutionDriver(long body, Revision world, State start) {
        current = new Observation(body, world, 1, 0, start, Optional.empty());
    }

    void revise() {
        current = new Observation(
            current.body(),
            new Revision(current.source().identity(), current.source().revision() + 1),
            current.version() + 1, current.time(), current.state(), current.owner());
    }

    Receipt apply(Command command, References references) {
        return apply(command, references, UnaryOperator.identity());
    }

    Receipt apply(Command command, References references, UnaryOperator<State> observeContact) {
        if (command.kind() != CommandKind.INTERRUPT &&
            !command.before().source().equals(current.source())) {
            return new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                               Issue.MOVEMENT_FAILURE, Status.STALE, Optional.of(current));
        }
        if (!command.execution().equals(lastExecution)) {
            check(command.kind() == CommandKind.BEGIN && current.owner().isEmpty(),
                  "new effect sequence requires a released body");
            lastExecution = command.execution();
            lastSequence = 0;
        }
        check(command.sequence() > lastSequence, "effect key not previously applied");
        check(command.kind() == CommandKind.INTERRUPT ? command.before().body() == current.body()
                                                      : command.before().equals(current),
              "host compare before effect");
        var state = current.state();
        double time = current.time();
        var owner = Optional.of(command.execution());
        switch (command.kind()) {
        case RETARGET -> {
            if (!acceptRetarget) {
                lastSequence = command.sequence();
                return new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                                   Issue.MOVEMENT_FAILURE, Status.UNSUPPORTED,
                                   Optional.of(current));
            }
            check(current.owner().equals(owner) && command.phase().initial().equals(state) &&
                      command.phase().initialVelocityChange().equals(REST) && command.end() == 0,
                  "replacement installs without changing the observed body");
            replacement = command.phase();
        }
        case BEGIN -> {
            check(current.owner().isEmpty(), "begin with free owner");
            state = changeVelocity(state, command.phase().initialVelocityChange());
        }
        case TRANSITION -> {
            check(current.owner().equals(owner), "transition keeps owner");
            replacement = null;
            state = changeVelocity(state, command.phase().initialVelocityChange());
        }
        case ADVANCE -> {
            check(current.owner().equals(owner), "advance uses same owner");
            check(replacement == null || replacement.equals(command.phase()),
                  "advance uses accepted suffix");
            double dt = command.end() - command.begin();
            var a = references.begin().acceleration();
            var b = references.end().acceleration();
            // Fixed three-axis integration under linearly varying acceleration.
            var position = add(add(state.position(), scale(state.velocity(), dt)),
                               scale(add(scale(a, 2), b), dt * dt / 6));
            var velocity = add(state.velocity(), scale(add(a, b), dt / 2));
            if (command.phaseFinal())
                velocity = add(velocity, command.phase().terminalVelocityChange());
            state = observeContact.apply(
                new State(position, velocity, state.support(), state.hostState()));
            time += dt;
            if (command.finalAdvance()) {
                owner = Optional.empty();
                replacement = null;
            }
        }
        case INTERRUPT -> {
            check(current.owner().equals(owner), "braking uses same owner");
            replacement = null;
            var braking = new Braking(state);
            state = braking.terminal();
            time += braking.duration();
            owner = Optional.empty();
        }
        }
        lastSequence = command.sequence();
        ++effects;
        current = new Observation(current.body(), current.source(), current.version() + 1, time,
                                  state, owner);
        return new Receipt(command.execution(), command.sequence(), Disposition.APPLIED, Issue.NONE,
                           Status.READY, Optional.of(current), command.regionalRevision(),
                           command.regionalContinuation(), command.coordination(),
                           command.steeringBoundary());
    }

    private static State changeVelocity(State state, Vec3 change) {
        return new State(state.position(), add(state.velocity(), change), state.support(),
                         state.hostState());
    }

    record Braking(State start) {
        double duration() {
            var v = start.velocity();
            return Math.hypot(Math.hypot(v.x(), v.y()), v.z()) / BRAKE_ACCELERATION;
        }

        State terminal() {
            return new State(position(duration()), REST, start.support(), start.hostState());
        }

        Vec3 position(double time) {
            double duration = duration();
            double elapsed = Math.min(time, duration);
            double fraction = duration == 0 ? 0 : elapsed * (1 - elapsed / (2 * duration));
            return add(start.position(), scale(start.velocity(), fraction));
        }

        Bounds bounds(double begin, double end) {
            var a = position(begin);
            var b = position(end);
            return new Bounds(
                new Vec3(Math.min(a.x(), b.x()), Math.min(a.y(), b.y()), Math.min(a.z(), b.z())),
                new Vec3(Math.max(a.x(), b.x()), Math.max(a.y(), b.y()), Math.max(a.z(), b.z())));
        }
    }

    static References references(MovementExecution execution, Command command) {
        if (command.kind() != CommandKind.ADVANCE) {
            return null;
        }
        var sampled =
            execution.samplePending(command.sequence(), command.before().source(), SAMPLE_WORK);
        check(sampled.status() == Status.READY && sampled.work() > 0 &&
                  sampled.work() <= SAMPLE_WORK,
              "bounded host sampling");
        return sampled.references().orElseThrow();
    }

    static void expectRetained(NavigationPlan plan) { expectRetained(plan::close); }

    static void expectRetained(Runnable closeOwner) {
        try {
            closeOwner.run();
            throw new AssertionError("Released live execution authority");
        } catch (PlanningException error) {
            check(error.report().status() == Status.AUTHORITY_UNRESOLVED, "close status");
        }
    }

    private static Vec3 add(Vec3 a, Vec3 b) {
        return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
    }

    private static Vec3 scale(Vec3 value, double factor) {
        return new Vec3(value.x() * factor, value.y() * factor, value.z() * factor);
    }

    private static void check(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
