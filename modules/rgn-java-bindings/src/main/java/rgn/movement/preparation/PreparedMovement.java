// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.preparation;

import java.util.Objects;
import java.util.Optional;
import rgn.movement.MovementModel;
import rgn.movement.MovementWorld;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.support.Status;

/** Native candidate with its model and live world. No execution authority or actuation. */
public interface PreparedMovement extends AutoCloseable {
    record Checks(double positionError, double velocityError) {}
    record Limits(long maximumHandleBytes, long maximumWireBytes, long maximumCallbackWireBytes,
                  long scratchBytes, long work) {
        public Limits {
            if (maximumHandleBytes < 0 || maximumWireBytes < 0 || maximumCallbackWireBytes < 0 ||
                scratchBytes < 0 || work < 0)
                throw new IllegalArgumentException("Negative preparation quota");
        }
    }
    record
        Request(MovementModel model, MovementModel.Request movement, Checks checks, Limits limits) {
        public Request {
            Objects.requireNonNull(model);
            Objects.requireNonNull(movement);
            Objects.requireNonNull(checks);
            Objects.requireNonNull(limits);
            Objects.requireNonNull(movement.initial());
            Objects.requireNonNull(movement.terminal());
        }
    }
    record Statistics(long work, long peakBytes) {}
    record
        Report(Status status, MovementStatus detail, MovementRefusal refusal,
               Optional<MovementModel.Candidate> candidate, Optional<MovementWorld.Check> bodyCheck,
               Statistics statistics, long handleBytes, long wireBytes) {}
    record Result(Report report, Optional<PreparedMovement> prepared, Optional<Throwable> cause) {}
    record SamplingLimits(long work, long scratchBytes, long maximumWireBytes) {
        public SamplingLimits {
            if (work < 0 || scratchBytes < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative sampling quota");
        }
    }
    record Sampling(Status status, MovementStatus detail, Optional<MovementModel.Sample> sample,
                    Statistics statistics, long wireBytes, Optional<Throwable> cause) {}
    final class PreparedException extends IllegalStateException {
        private final Status status;
        public PreparedException(Status status) {
            super("RGN prepared movement: " + status);
            this.status = status;
        }
        public Status status() { return status; }
    }
    /** Copies immutable preparation facts, without a new validation or grant. */
    Report inspect(long maximumWireBytes);
    /** Bounded sampling, not a new body validation or a command. */
    Sampling sample(double elapsed, SamplingLimits limits);
    @Override void close();
}
