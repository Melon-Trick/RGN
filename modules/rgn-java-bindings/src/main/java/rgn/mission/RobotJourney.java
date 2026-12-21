// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.execution.NavigationStop;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** One native destination. Keep the owner alive until the terminal receipt is settled. */
public interface RobotJourney extends AutoCloseable {
    enum Phase { PLANNING, MOVING, RECONCILING, STOPPING, SETTLING, ARRIVED, CANCELLED, FAILED }

    record Limits(Robot.Limits robot, long planBytes, long machineBytes, long actionBytes) {
        public Limits {
            Objects.requireNonNull(robot);
            if (planBytes < 0 || machineBytes < 0 || actionBytes < 0)
                throw new IllegalArgumentException("Negative journey quota");
        }
    }

    record Open(MissionStatus status, Optional<RobotJourney> journey, Optional<Throwable> cause) {}
    record Step(MissionStatus status, Phase phase, Event event, Status navigation,
                Optional<Command> command, Optional<Throwable> cause) {}

    /** Check manual priority at the effect and deduplicate by execution and sequence. */
    interface Target {
        Receipt submit(Command command, Optional<SampleResult> samples, QueryContext context);
        Receipt reconcile(Revision execution, long sequence, QueryContext context);
    }

    record Sampling(long work, long scratchBytes) {
        public Sampling {
            if (work < 0 || scratchBytes < 0)
                throw new IllegalArgumentException("Negative sampling quota");
        }
    }

    /** Per-call physical grant. When selected, sample only new advances. */
    record Actuation(Target target, long work, long scratchBytes, Optional<Sampling> sampling) {
        public Actuation {
            Objects.requireNonNull(target);
            Objects.requireNonNull(sampling);
            if (work < 0 || scratchBytes < 0)
                throw new IllegalArgumentException("Negative physical quota");
        }
    }

    Step tick(long nowNanos, Observation observation, double step, long work,
              Optional<Robot.Avoidance> avoidance);
    default Step tick(long nowNanos, Observation observation, double step, long work) {
        return tick(nowNanos, observation, step, work, Optional.empty());
    }
    /** Enable once before the first tick. Automatic targets keep ownership of delivery. */
    RobotTrace.Status startRecording(RobotTrace.Scenario scenario, RobotTrace.Limits limits);
    Step tickRecorded(long nowNanos, Observation observation, double step, long work,
                      Optional<Robot.Avoidance> avoidance, byte[] events);
    void missingTraceInput();
    RobotTrace.Capture capture();
    void cancel();
    boolean finished();
    Phase phase();
    MissionStatus failure();
    Optional<Robot.Navigation> navigation();
    Optional<NavigationStop> stopped(NavigationStop.Limits limits);
    Optional<Command> pendingMovement();
    SampleResult samplePending(long sequence, Revision source, long work, long scratchBytes);
    Robot.MovementUpdate receiveMovement(Receipt receipt, long work);
    /** An unsettled journey stays open. Cancel and keep ticking to confirmed release. */
    @Override void close();
}
