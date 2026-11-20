// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.mission.NativeStateMachineBuilder;
import rgn.mission.MissionAction.Binding;
import rgn.mission.MissionAction.Output;
import rgn.mission.MissionEvent.Id;
import rgn.mission.MissionFact.Write;
import rgn.mission.MissionSubmachine.EventPort;
import rgn.mission.MissionSubmachine.OutputPort;
import rgn.mission.MissionValue.Kind;

/** Immutable mission definition shared by native instances. The Java owner is confined. */
public interface StateMachine extends AutoCloseable {
    record StateId(long value) {}
    enum History { NONE, SHALLOW, DEEP }
    enum Entry { INITIAL, HISTORY }

    record Limits(long maximumStates, long maximumEvents, long maximumFacts,
                  long maximumTransitions, long maximumWrites, long maximumBytes,
                  long maximumNesting, long maximumTimers, long maximumSubmachines,
                  long maximumPorts, long maximumActionBindings, long maximumActionOutputs) {
        public Limits {
            if (maximumStates < 0 || maximumEvents < 0 || maximumFacts < 0 ||
                maximumTransitions < 0 || maximumWrites < 0 || maximumBytes < 0 ||
                maximumNesting < 0 || maximumTimers < 0 || maximumSubmachines < 0 ||
                maximumPorts < 0 || maximumActionBindings < 0 || maximumActionOutputs < 0)
                throw new IllegalArgumentException("Negative mission definition limit");
        }
    }

    /** An empty source compares the input event payload. */
    record Match(Optional<MissionFact.Id> source, MissionValue expected) {
        public Match {
            Objects.requireNonNull(source);
            Objects.requireNonNull(expected);
        }
    }

    record Transition(StateId from, Id event, StateId to, int priority, Optional<Match> match,
                      Optional<MissionCondition> guard, Entry entry) {
        public Transition {
            Objects.requireNonNull(from);
            Objects.requireNonNull(event);
            Objects.requireNonNull(to);
            Objects.requireNonNull(match);
            Objects.requireNonNull(guard);
            Objects.requireNonNull(entry);
        }
        public Transition(StateId from, Id event, StateId to) {
            this(from, event, to, 0, Optional.empty(), Optional.empty(), Entry.INITIAL);
        }
    }

    record Build(MissionStatus status, Optional<StateMachine> definition) {}
    record Open(MissionStatus status, Optional<MissionInstance> instance) {}

    /** Input bytes bound the temporary JNI translation of one declaration. */
    static Builder builder(long revision, Limits limits, long work, long maximumInputBytes) {
        return NativeStateMachineBuilder.create(revision, limits, work, maximumInputBytes);
    }

    interface Builder extends AutoCloseable {
        Builder initial(StateId state);
        Builder state(StateId state, boolean terminal);
        Builder child(StateId parent, StateId state, boolean terminal);
        Builder compound(StateId state, StateId initialChild, History history,
                         Optional<StateId> parent);
        Builder event(Id event, Kind kind);
        Builder after(StateId owner, Id event, long delayNanos);
        Builder fact(MissionFact.Id fact, Kind kind, Optional<MissionValue> initial);
        Builder transition(Transition transition, Write... writes);
        Builder mount(MissionSubmachine submachine, EventPort[] inputs, OutputPort[] outputs);
        Builder act(Transition transition, Binding action, Output[] outputs, Write... writes);
        Build build();
        @Override void close();
    }

    long revision();
    Open open(MissionInstance.Limits limits, long work, long startNanos, OptionalLong actionOwner);
    @Override void close();
}
