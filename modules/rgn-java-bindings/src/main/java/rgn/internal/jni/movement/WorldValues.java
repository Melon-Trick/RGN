// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import rgn.geometry.Bounds;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.navigation.execution.MovementExecution;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Shared host value conversion. The original native query scope owns work, expiry and thread. */
public final class WorldValues {
    private WorldValues() {}
    public static SteeringPhase.Locomotion locomotion(NativeWorldBindings.Locomotion value,
                                                      Revision frame) {
        var settings = value.settings().settings();
        var facing = settings.facing();
        return new SteeringPhase.Locomotion(
            value.observation(), frame, value.facing(), value.velocity(), value.angularVelocity(),
            value.terminalSpeedLimit(), value.duration(), settings.maximumSpeed(),
            settings.maximumAcceleration(), facing == null ? 0 : facing.maximumSpeed(),
            facing == null ? 0 : facing.maximumAcceleration());
    }
    public static MovementStatus debit(QueryContext context, long available, long used,
                                       Status status) {
        Objects.requireNonNull(status);
        if (used < 0 || used > available || !context.consume(used))
            return MovementStatus.WORK_LIMIT;
        return MovementValues.callback(status);
    }
    public static MovementWorld.Check proof(SteeringPhase.Proof proof,
                                            MovementTrajectory trajectory, long available,
                                            Revision source) {
        Objects.requireNonNull(proof);
        var status = debit(trajectory, available, proof.work(), proof.status());
        if (status != MovementStatus.READY)
            return new MovementWorld.Check(status,
                                           status == MovementStatus.REFUSED
                                               ? MovementValues.refusal(proof.status())
                                               : MovementRefusal.NONE,
                                           MovementCoverage.ENDPOINTS, source);
        var coverage = switch (Objects.requireNonNull(proof.coverage())) {
            case ENDPOINTS -> MovementCoverage.ENDPOINTS;
            case WHOLE_MOVEMENT -> MovementCoverage.WHOLE_MOVEMENT;
        };
        return new MovementWorld.Check(status, MovementRefusal.NONE, coverage, proof.source());
    }
    /** O(1) borrowed adapter; no new context, trajectory copy or authority. */
    public static SteeringPhase.Trajectory trajectory(MovementTrajectory value) {
        return new Trajectory(Objects.requireNonNull(value));
    }
    private static final class Trajectory implements SteeringPhase.Trajectory {
        private final MovementTrajectory value;
        Trajectory(MovementTrajectory value) { this.value = value; }
        private static RuntimeException publicFailure(RuntimeException error) {
            return error instanceof IllegalStateException || error instanceof WrongThreadException
                ? new IllegalStateException(
                      "The steering trajectory borrow has ended or belongs to another thread",
                      error)
                : error;
        }
        @Override
        public SteeringPhase.Query<MovementExecution.Reference> sample(double time) {
            try {
                var result = value.sample(time);
                return new SteeringPhase.Query<>(result.status(),
                                                 result.value().map(ExecutionValues::reference));
            } catch (RuntimeException error) {
                throw publicFailure(error);
            }
        }
        @Override
        public SteeringPhase.Query<Bounds> bounds(double begin, double end) {
            try {
                var result = value.bounds(begin, end);
                return new SteeringPhase.Query<>(result.status(), result.value());
            } catch (RuntimeException error) {
                throw publicFailure(error);
            }
        }
    }
}
