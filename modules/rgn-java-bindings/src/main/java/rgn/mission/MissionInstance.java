// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Optional;
import java.util.OptionalLong;
import rgn.mission.MissionAction.Phase;
import rgn.mission.MissionAction.Poll;
import rgn.mission.MissionAction.Receipt;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.StateMachine.StateId;
import rgn.support.QueryContext;

/** One confined instance of a native mission. Time is supplied in monotone nanoseconds. */
public interface MissionInstance extends AutoCloseable {
    enum Outcome { BLOCKED, IDLE, TERMINAL, IGNORED, TRANSITIONED }
    enum PostStatus { ACCEPTED, INVALID_INPUT, QUEUE_FULL, TERMINAL, BUSY, WORK_LIMIT }

    record Limits(long maximumQueuedEvents, long maximumBytes, long maximumScratchBytes,
                  long maximumActiveTimers, long maximumSubmachineDepth) {
        public Limits {
            if (maximumQueuedEvents < 0 || maximumBytes < 0 || maximumScratchBytes < 0 ||
                maximumActiveTimers < 0 || maximumSubmachineDepth < 0)
                throw new IllegalArgumentException("Negative mission instance limit");
        }
    }

    record Snapshot(StateId state, boolean terminal, long revision, long queuedEvents,
                    long residentBytes, long peakBytes, long activeTimers,
                    OptionalLong nextDeadlineNanos) {
        private Snapshot(StateId state, boolean terminal, long revision, long queuedEvents,
                         long residentBytes, long peakBytes, long activeTimers, long deadlineNanos) {
            this(state, terminal, revision, queuedEvents, residentBytes, peakBytes, activeTimers,
                 deadlineNanos < 0 ? OptionalLong.empty() : OptionalLong.of(deadlineNanos));
        }
    }

    record Step(Outcome outcome, MissionStatus status, StateId state, Optional<MissionEvent.Id> event,
                OptionalLong transition, MissionStatistics statistics, OptionalLong timer,
                long submachineDepth, Optional<Throwable> cause) {
        private Step(Outcome outcome, MissionStatus status, StateId state,
                     Optional<MissionEvent.Id> event, long transition, MissionStatistics statistics,
                     long timer, long submachineDepth, Optional<Throwable> cause) {
            this(outcome, status, state, event,
                 transition < 0 ? OptionalLong.empty() : OptionalLong.of(transition), statistics,
                 timer < 0 ? OptionalLong.empty() : OptionalLong.of(timer), submachineDepth, cause);
        }
    }

    record Input(StateId state, MissionEvent event, long timeNanos, OptionalLong timer,
                 long submachineDepth) {
        private Input(StateId state, MissionEvent event, long timeNanos, long timer,
                      long submachineDepth) {
            this(state, event, timeNanos, timer < 0 ? OptionalLong.empty() : OptionalLong.of(timer),
                 submachineDepth);
        }
    }

    /** Synchronous read-only loan over the selected native scope. */
    interface ObservationView {
        Input input();
        MissionFact.Reading fact(MissionFact.Id id);
    }

    @FunctionalInterface
    interface Observation {
        Reading read(Predicate predicate, ObservationView view, QueryContext context);
    }

    Snapshot snapshot();
    PostStatus post(MissionEvent event, long work);
    MissionFact.Reading fact(MissionFact.Id id, long work);
    MissionStatus setFact(MissionFact.Write write, long work);
    Step advance(long timeNanos, Observation observation, long work);
    Poll nextAction(long work);
    Phase actionPhase();
    MissionStatus receiveAction(Receipt receipt, long work);
    MissionStatus cancelAction(long work);
    MissionStatus resumeAction(long work);
    /** The instance remains open if an issued action awaits its terminal receipt. */
    @Override void close();
}
