// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.Optional;
import java.util.function.UnaryOperator;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Receipt;
import rgn.GroundExecution.References;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

/** Deterministic test host. The planner's positions and velocities never become receipts directly. */
final class ExecutionDriver {
    static final long SAMPLE_WORK = 16;
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final double BRAKE_ACCELERATION = 6;

    Observation current;
    int effects;
    private Revision lastExecution;
    private long lastSequence;

    ExecutionDriver(long body, Revision world, State start) {
        current = new Observation(body, world, 1, 0, start, Optional.empty());
    }

    void revise() {
        current = new Observation(current.body(),
            new Revision(current.source().identity(), current.source().revision() + 1),
            current.version() + 1, current.time(), current.state(), current.owner());
    }

    Receipt apply(Command command, References references) {
        return apply(command, references, UnaryOperator.identity());
    }

    Receipt apply(Command command, References references, UnaryOperator<State> observeContact) {
        if (command.kind() != CommandKind.INTERRUPT
            && !command.before().source().equals(current.source())) {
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
        check(command.kind() == CommandKind.INTERRUPT
            ? command.before().body() == current.body() : command.before().equals(current),
            "host compare before effect");
        var state = current.state();
        double time = current.time();
        var owner = Optional.of(command.execution());
        switch (command.kind()) {
            case BEGIN -> check(current.owner().isEmpty(), "begin with free owner");
            case TRANSITION -> check(current.owner().equals(owner), "transition keeps owner");
            case ADVANCE -> {
                check(current.owner().equals(owner), "advance uses same owner");
                double dt = command.end() - command.begin();
                var a = references.begin().acceleration();
                var b = references.end().acceleration();
                // Fixed three-axis integration under linearly varying acceleration.
                var position = add(add(state.position(), scale(state.velocity(), dt)),
                    scale(add(scale(a, 2), b), dt * dt / 6));
                var velocity = add(state.velocity(), scale(add(a, b), dt / 2));
                state = observeContact.apply(new State(position, velocity, state.support(), state.hostState()));
                time += dt;
                if (command.finalAdvance()) {
                    owner = Optional.empty();
                }
            }
            case INTERRUPT -> {
                check(current.owner().equals(owner), "braking uses same owner");
                var velocity = state.velocity();
                double speed = Math.hypot(Math.hypot(velocity.x(), velocity.y()), velocity.z());
                double dt = speed / BRAKE_ACCELERATION;
                var position = add(state.position(), scale(velocity, dt / 2));
                state = new State(position, REST, state.support(), state.hostState());
                time += dt;
                owner = Optional.empty();
            }
        }
        lastSequence = command.sequence();
        ++effects;
        current = new Observation(current.body(), current.source(), current.version() + 1,
            time, state, owner);
        return new Receipt(command.execution(), command.sequence(), Disposition.APPLIED,
            Issue.NONE, Status.READY, Optional.of(current), command.regionalRevision(), command.regionalContinuation());
    }

    static References references(GroundExecution execution, Command command) {
        if (command.kind() != CommandKind.ADVANCE) {
            return null;
        }
        var sampled = execution.samplePending(command.sequence(), command.before().source(), SAMPLE_WORK);
        check(sampled.status() == Status.READY && sampled.work() > 0 && sampled.work() <= SAMPLE_WORK,
            "bounded host sampling");
        return sampled.references().orElseThrow();
    }

    static void expectRetained(Plan plan) {
        try {
            plan.close();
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
