// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.MissionAction.Binding;
import rgn.mission.MissionAction.Output;
import rgn.mission.MissionEvent.Id;
import rgn.mission.MissionFact;
import rgn.mission.MissionFact.Write;
import rgn.mission.MissionSubmachine;
import rgn.mission.MissionSubmachine.EventPort;
import rgn.mission.MissionSubmachine.OutputPort;
import rgn.mission.MissionValue;
import rgn.mission.MissionValue.Kind;
import rgn.mission.StateMachine.Build;
import rgn.mission.StateMachine.Builder;
import rgn.mission.StateMachine.History;
import rgn.mission.StateMachine.Limits;
import rgn.mission.StateMachine.StateId;
import rgn.mission.StateMachine.Transition;

public final class NativeStateMachineBuilder extends NativeOwner implements Builder {
    private NativeStateMachineBuilder(long handle) { super(handle); }

    public static Builder create(long revision, Limits limits, long work, long maximumInputBytes) {
        Objects.requireNonNull(limits);
        if (work < 0 || maximumInputBytes < 0)
            throw new IllegalArgumentException("Negative mission setup limit");
        return createValue(revision, limits, work, maximumInputBytes);
    }

    @Override
    public Builder initial(StateId state) {
        Objects.requireNonNull(state);
        long handle = enter();
        try {
            initialValue(handle, state.value());
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder state(StateId state, boolean terminal) {
        Objects.requireNonNull(state);
        long handle = enter();
        try {
            stateValue(handle, state.value(), terminal);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder child(StateId parent, StateId state, boolean terminal) {
        Objects.requireNonNull(parent);
        Objects.requireNonNull(state);
        long handle = enter();
        try {
            childValue(handle, parent.value(), state.value(), terminal);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder compound(StateId state, StateId initialChild, History history,
                            Optional<StateId> parent) {
        Objects.requireNonNull(state);
        Objects.requireNonNull(initialChild);
        Objects.requireNonNull(history);
        Objects.requireNonNull(parent);
        long handle = enter();
        try {
            compoundValue(handle, state.value(), initialChild.value(), history, parent.orElse(null));
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder event(Id event, Kind kind) {
        Objects.requireNonNull(event);
        Objects.requireNonNull(kind);
        long handle = enter();
        try {
            eventValue(handle, event.value(), kind);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder after(StateId owner, Id event, long delayNanos) {
        Objects.requireNonNull(owner);
        Objects.requireNonNull(event);
        long handle = enter();
        try {
            afterValue(handle, owner.value(), event.value(), delayNanos);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder fact(MissionFact.Id fact, Kind kind, Optional<MissionValue> initial) {
        Objects.requireNonNull(fact);
        Objects.requireNonNull(kind);
        Objects.requireNonNull(initial);
        long handle = enter();
        try {
            factValue(handle, fact.value(), kind, initial);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder transition(Transition transition, Write... writes) {
        Objects.requireNonNull(transition);
        Objects.requireNonNull(writes);
        long handle = enter();
        try {
            transitionValue(handle, transition, writes);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder mount(MissionSubmachine submachine, EventPort[] inputs, OutputPort[] outputs) {
        Objects.requireNonNull(submachine);
        Objects.requireNonNull(inputs);
        Objects.requireNonNull(outputs);
        long handle = enter();
        try {
            mountValue(handle, submachine, inputs, outputs);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Builder act(Transition transition, Binding action, Output[] outputs, Write... writes) {
        Objects.requireNonNull(transition);
        Objects.requireNonNull(action);
        Objects.requireNonNull(outputs);
        Objects.requireNonNull(writes);
        long handle = enter();
        try {
            actValue(handle, transition, action, outputs, writes);
            return this;
        } finally {
            leave();
        }
    }

    @Override
    public Build build() {
        long handle = enter();
        try {
            return buildValue(handle);
        } finally {
            leave();
        }
    }

    @Override
    protected void destroy(long handle) { destroyValue(handle); }

    private static native NativeStateMachineBuilder createValue(long revision, Limits limits,
                                                              long work, long maximumInputBytes);
    private static native void initialValue(long handle, long state);
    private static native void stateValue(long handle, long state, boolean terminal);
    private static native void childValue(long handle, long parent, long state, boolean terminal);
    private static native void compoundValue(long handle, long state, long initialChild,
                                            History history, StateId parent);
    private static native void eventValue(long handle, long event, Kind kind);
    private static native void afterValue(long handle, long owner, long event, long delayNanos);
    private static native void factValue(long handle, long fact, Kind kind,
                                        Optional<MissionValue> initial);
    private static native void transitionValue(long handle, Transition transition, Write[] writes);
    private static native void mountValue(long handle, MissionSubmachine submachine,
                                          EventPort[] inputs, OutputPort[] outputs);
    private static native void actValue(long handle, Transition transition, Binding binding,
                                         Output[] outputs, Write[] writes);
    private static native Build buildValue(long handle);
    private static native void destroyValue(long handle);
}
