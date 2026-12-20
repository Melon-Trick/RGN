// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.mission.NativeTrace;
import rgn.movement.Observation;
import rgn.support.Revision;

/** Optional native journey diagnostics. Input arrays are borrowed during each synchronous call. */
public final class RobotTrace {
    private RobotTrace() {}

    public enum Status {
        READY, COMPLETE, BYTE_LIMIT, MISSING_DATA, INVALID, UNSUPPORTED_VERSION,
        DECISION_MISMATCH, COMMAND_MISMATCH, RECEIPT_MISMATCH, TERMINAL_MISMATCH,
        WORK_LIMIT, SCENARIO_MISMATCH
    }

    /** The host schema defines both payloads and the events passed to each tick. */
    public record Scenario(Revision schema, Revision profile, Revision world, long body,
                           double metresPerUnit, double secondsPerTimeUnit,
                           byte[] configuration, byte[] geometry) {
        public Scenario {
            Objects.requireNonNull(schema);
            Objects.requireNonNull(profile);
            Objects.requireNonNull(world);
            Objects.requireNonNull(configuration);
            Objects.requireNonNull(geometry);
        }
    }

    /** Event scratch is separate from the retained recording. */
    public record Limits(int maximumBytes, int maximumEventBytes) {
        public Limits {
            if (maximumBytes < 0 || maximumEventBytes < 0 || maximumEventBytes > maximumBytes)
                throw new IllegalArgumentException("Invalid trace byte limits");
        }
    }

    public record Header(Status status, Optional<Scenario> scenario) {}
    public record Capture(Status status, byte[] bytes) {}

    /** A header alone does not establish a complete, matching replay. */
    public static Header inspect(byte[] bytes, int maximumBytes) {
        if (maximumBytes < 0)
            throw new IllegalArgumentException("Negative trace capacity");
        return NativeTrace.inspect(Objects.requireNonNull(bytes), maximumBytes);
    }

    public record Restored(boolean cancel, Optional<Robot.Avoidance> avoidance) {
        public Restored { Objects.requireNonNull(avoidance); }
        public Restored() { this(false, Optional.empty()); }
    }

    @FunctionalInterface
    public interface Restore {
        /** Restore only isolated host inputs. Empty means the recording cannot be reproduced. */
        Optional<Restored> beforeTick(long nowNanos, Observation observation, double step, byte[] events);
    }

    /** Grants are cumulative across replayed ticks and receipts, excluding journey setup. */
    public record Replay(byte[] bytes, Scenario expected, Limits limits,
                         long maximumWork, Restore restore) {
        public Replay {
            Objects.requireNonNull(bytes);
            Objects.requireNonNull(expected);
            Objects.requireNonNull(limits);
            Objects.requireNonNull(restore);
            if (maximumWork < 0)
                throw new IllegalArgumentException("Negative replay grant");
        }
    }

    /** Record zero denotes setup. A complete run also checks the terminal phase. */
    public record Report(Status status, long record, long receipts, long work,
                         MissionStatus opening, Optional<Throwable> cause) {}
}
