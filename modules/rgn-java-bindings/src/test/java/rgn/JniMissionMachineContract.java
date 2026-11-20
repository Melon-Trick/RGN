// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.runtime.NativeLibrary;
import rgn.mission.MissionCondition;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionCondition.Truth;
import rgn.mission.MissionEvent;
import rgn.mission.MissionFact;
import rgn.mission.MissionFact.Write;
import rgn.mission.MissionInstance;
import rgn.mission.MissionInstance.Observation;
import rgn.mission.MissionInstance.ObservationView;
import rgn.mission.MissionInstance.Outcome;
import rgn.mission.MissionInstance.PostStatus;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.MissionValue.Kind;
import rgn.mission.StateMachine;
import rgn.mission.StateMachine.Entry;
import rgn.mission.StateMachine.History;
import rgn.mission.StateMachine.Match;
import rgn.mission.StateMachine.StateId;
import rgn.mission.StateMachine.Transition;

public final class JniMissionMachineContract {
    private static final long WORK = 4096, BYTES = 16384, REVISION = Long.MIN_VALUE;
    private static final StateMachine.Limits DEFINITION =
        new StateMachine.Limits(16, 16, 16, 32, 8, BYTES, 3, 8, 0, 0, 0, 0);
    private static final MissionInstance.Limits INSTANCE =
        new MissionInstance.Limits(2, BYTES, BYTES, 8, 0);
    private static final StateId START = new StateId(Long.MIN_VALUE), RUN = new StateId(2),
                                END = new StateId(3), ROOT = new StateId(4), OUTSIDE = new StateId(5);
    private static final MissionEvent.Id SIGNAL = new MissionEvent.Id(-1),
                                         TIMER = new MissionEvent.Id(2),
                                         LEAVE = new MissionEvent.Id(3),
                                         RETURN = new MissionEvent.Id(4),
                                         MEASURE = new MissionEvent.Id(5);
    private static final MissionFact.Id COUNT = new MissionFact.Id(-3),
                                        ENABLED = new MissionFact.Id(2),
                                        SAMPLE = new MissionFact.Id(3),
                                        UNIT = new MissionFact.Id(4);
    private static final Predicate PREDICATE = new Predicate(17);
    private static final Observation UNGUARDED = (predicate, view, context) -> {
        throw new AssertionError("Unexpected observation of " + predicate);
    };

    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }

    private static StateMachine.Builder builder() {
        return StateMachine.builder(REVISION, DEFINITION, WORK, BYTES);
    }

    private static StateMachine ready(StateMachine.Builder builder) {
        var built = builder.build();
        require(built.status() == MissionStatus.READY, "Machine build " + built.status());
        return built.definition().orElseThrow();
    }

    private static MissionInstance open(StateMachine machine, long timeNanos) {
        var opened = machine.open(INSTANCE, WORK, timeNanos, OptionalLong.empty());
        require(opened.status() == MissionStatus.READY, "Instance open " + opened.status());
        return opened.instance().orElseThrow();
    }

    private static MissionCondition guard() {
        try (var builder = MissionCondition.builder(new MissionCondition.Limits(2, 2, BYTES),
                                                     WORK)) {
            return builder.test(PREDICATE).build().condition().orElseThrow();
        }
    }

    private static void post(MissionInstance instance, MissionEvent.Id id, MissionValue payload) {
        require(instance.post(new MissionEvent(id, payload), WORK) == PostStatus.ACCEPTED,
                "Accept " + id);
    }

    private static void schema() {
        try (var builder = builder()) {
            var duplicate = builder.initial(START).state(START, false)
                .event(SIGNAL, Kind.BOOLEAN).event(SIGNAL, Kind.UNIT).build();
            require(duplicate.status() == MissionStatus.INVALID_INPUT &&
                        duplicate.definition().isEmpty(), "Duplicate event schema");
        }
        try (var builder = builder();
             var machine = ready(builder.initial(START).state(START, false).state(END, true)
                 .event(MEASURE, Kind.REAL).fact(SAMPLE, Kind.REAL, Optional.empty())
                 .fact(UNIT, Kind.UNIT, Optional.of(MissionValue.unit()))
                 .transition(new Transition(START, MEASURE, END, 1,
                     Optional.of(new Match(Optional.empty(), MissionValue.real(0.0))),
                     Optional.empty(), Entry.INITIAL)));
             var instance = open(machine, 0)) {
            require(machine.revision() == REVISION && instance.snapshot().revision() == REVISION &&
                        instance.snapshot().state().equals(START), "All native identity bits survive");
            var reading = instance.fact(SAMPLE, WORK);
            require(reading.status() == MissionStatus.READY && reading.value().isEmpty(),
                    "Absent fact is distinct from a present unit");
            require(instance.fact(UNIT, WORK).value().orElseThrow() == MissionValue.unit(),
                    "Present unit");
            require(instance.setFact(Write.set(SAMPLE, MissionValue.real(Double.NEGATIVE_INFINITY)),
                                     WORK) == MissionStatus.INVALID_INPUT,
                    "Nonfinite fact rejected");
            require(instance.post(new MissionEvent(MEASURE, MissionValue.integer(0)), WORK) ==
                        PostStatus.INVALID_INPUT &&
                    instance.post(new MissionEvent(MEASURE, MissionValue.real(Double.NaN)), WORK) ==
                        PostStatus.INVALID_INPUT, "No type coercion or NaN event");
            require(instance.setFact(Write.set(SAMPLE, MissionValue.real(2.125)), WORK) ==
                        MissionStatus.READY &&
                    instance.fact(SAMPLE, WORK).value().orElseThrow().equals(MissionValue.real(2.125)),
                    "Read exact finite scalar");
            require(instance.setFact(Write.clear(SAMPLE), WORK) == MissionStatus.READY &&
                        instance.fact(SAMPLE, WORK).value().isEmpty(), "Clear a declared fact");
            post(instance, MEASURE, MissionValue.real(-0.0));
            require(instance.advance(1, UNGUARDED, WORK).state().equals(END),
                    "Native real equality treats signed zeros as equal");
        }
    }

    private static void transitions() {
        try (var guard = guard(); var builder = builder();
             var machine = ready(builder.initial(START).state(START, false).state(RUN, false)
                 .state(END, true).event(SIGNAL, Kind.INTEGER)
                 .fact(COUNT, Kind.INTEGER, Optional.of(MissionValue.integer(Long.MIN_VALUE)))
                 .transition(new Transition(START, SIGNAL, END, 1, Optional.empty(),
                     Optional.empty(), Entry.INITIAL))
                 .transition(new Transition(START, SIGNAL, RUN, 2,
                     Optional.of(new Match(Optional.empty(), MissionValue.integer(7))),
                     Optional.of(guard), Entry.INITIAL),
                     Write.set(COUNT, MissionValue.integer(Long.MAX_VALUE))));
             var instance = open(machine, 0)) {
            post(instance, SIGNAL, MissionValue.integer(7));
            var blocked = instance.advance(3, (predicate, view, context) -> {
                require(predicate.equals(PREDICATE) && view.input().state().equals(START) &&
                            view.input().event().value().equals(MissionValue.integer(7)) &&
                            view.input().timeNanos() == 3 &&
                            view.fact(COUNT).value().orElseThrow().equals(
                                MissionValue.integer(Long.MIN_VALUE)),
                        "Guard sees the old facts and selected event");
                return Reading.observed(Truth.UNKNOWN);
            }, WORK);
            require(blocked.status() == MissionStatus.WAITING_FOR_OBSERVATION &&
                        blocked.outcome() == Outcome.BLOCKED &&
                        blocked.transition().orElseThrow() == 1 &&
                        blocked.event().orElseThrow().equals(SIGNAL) &&
                        instance.snapshot().queuedEvents() == 1,
                    "Higher priority unknown guard retains the event");
            var transitioned = instance.advance(4, (predicate, view, context) ->
                Reading.observed(Truth.TRUE), WORK);
            require(transitioned.outcome() == Outcome.TRANSITIONED &&
                        transitioned.state().equals(RUN) &&
                        instance.fact(COUNT, WORK).value().orElseThrow().equals(
                            MissionValue.integer(Long.MAX_VALUE)) &&
                        instance.snapshot().queuedEvents() == 0, "Atomic native transition");
            try (var fallback = open(machine, 0)) {
                post(fallback, SIGNAL, MissionValue.integer(8));
                require(fallback.advance(1, UNGUARDED, WORK).state().equals(END),
                        "Mismatched event payload bypasses the higher priority guard");
            }
        }
    }

    private static void hierarchy() {
        try (var guard = guard(); var builder = builder();
             var machine = ready(builder.initial(ROOT)
                 .compound(ROOT, START, History.DEEP, Optional.empty())
                 .child(ROOT, START, false).child(ROOT, RUN, true).state(OUTSIDE, false)
                 .event(TIMER, Kind.UNIT).event(LEAVE, Kind.UNIT).event(RETURN, Kind.UNIT)
                 .after(START, TIMER, 5)
                 .transition(new Transition(START, TIMER, RUN, 0, Optional.empty(),
                     Optional.of(guard), Entry.INITIAL))
                 .transition(new Transition(ROOT, LEAVE, OUTSIDE))
                 .transition(new Transition(OUTSIDE, RETURN, ROOT, 0, Optional.empty(),
                     Optional.empty(), Entry.HISTORY)));
             var instance = open(machine, 100)) {
            require(instance.snapshot().nextDeadlineNanos().orElseThrow() == 105 &&
                        instance.snapshot().activeTimers() == 1, "Timer armed on entry");
            require(instance.advance(104, UNGUARDED, WORK).outcome() == Outcome.IDLE,
                    "No timer fires before the deadline");
            post(instance, LEAVE, MissionValue.unit());
            var pending = instance.advance(105, (predicate, view, context) -> {
                require(view.input().timer().orElseThrow() == 0, "Timer projection to callback");
                return Reading.observed(Truth.UNKNOWN);
            }, WORK);
            require(pending.timer().orElseThrow() == 0 &&
                        pending.status() == MissionStatus.WAITING_FOR_OBSERVATION &&
                        instance.snapshot().queuedEvents() == 1, "Due timer retains precedence");
            require(instance.advance(105, (predicate, view, context) ->
                        Reading.observed(Truth.TRUE), WORK).state().equals(RUN) &&
                        !instance.snapshot().terminal(), "Terminal child leaves ancestor active");
            require(instance.advance(106, UNGUARDED, WORK).state().equals(OUTSIDE) &&
                        instance.snapshot().nextDeadlineNanos().isEmpty(),
                    "Ancestor transition clears its active descendants");
            post(instance, RETURN, MissionValue.unit());
            require(instance.advance(106, UNGUARDED, WORK).state().equals(RUN),
                    "Deep history resumes the visited leaf");
            require(instance.advance(104, UNGUARDED, WORK).status() == MissionStatus.INVALID_INPUT,
                    "Regressing host time is refused");
        }
    }

    private static void resources() {
        try (var staging = StateMachine.builder(REVISION, DEFINITION, WORK, 0)) {
            var result = staging.initial(START).state(START, false).state(RUN, false)
                .event(SIGNAL, Kind.UNIT).fact(COUNT, Kind.INTEGER, Optional.empty())
                .transition(new Transition(START, SIGNAL, RUN), Write.set(COUNT, MissionValue.integer(1)))
                .build();
            require(result.status() == MissionStatus.MEMORY_LIMIT && result.definition().isEmpty(),
                    "Staging refuses before publication");
        }
        try (var precedence = StateMachine.builder(REVISION, DEFINITION, WORK, 0)) {
            var result = precedence.after(START, TIMER, 0).transition(
                new Transition(START, SIGNAL, RUN), new Write[9]).build();
            require(result.status() == MissionStatus.INVALID_INPUT,
                    "Earlier native setup refusal keeps precedence over staging");
        }
        try (var sealed = StateMachine.builder(REVISION, DEFINITION, WORK, 0);
             var machine = ready(sealed.initial(START).state(START, false))) {
            require(sealed.transition(new Transition(START, SIGNAL, RUN), new Write[9])
                        .build().status() == MissionStatus.INVALID_INPUT,
                    "Sealed builder refuses before reading another declaration");
        }
        try (var builder = builder();
             var machine = ready(builder.initial(START).state(START, false).state(RUN, false)
                 .event(SIGNAL, Kind.UNIT).transition(new Transition(START, SIGNAL, RUN)));
             var instance = open(machine, 0)) {
            post(instance, SIGNAL, MissionValue.unit());
            post(instance, SIGNAL, MissionValue.unit());
            require(instance.post(new MissionEvent(SIGNAL, MissionValue.unit()), WORK) ==
                        PostStatus.QUEUE_FULL, "Bounded event queue");
            var denied = instance.advance(1, UNGUARDED, 0);
            require(denied.status() == MissionStatus.WORK_LIMIT &&
                        instance.snapshot().queuedEvents() == 2 &&
                        instance.snapshot().state().equals(START), "Work refusal preserves state");
            require(instance.advance(1, UNGUARDED, WORK).state().equals(RUN) &&
                        instance.snapshot().queuedEvents() == 1, "Explicit retry handles one input");
        }
    }

    private static void ownership() {
        try (var builder = builder(); var guard = guard();
             var machine = ready(builder.initial(START).state(START, false).state(RUN, false)
                 .event(SIGNAL, Kind.UNIT).fact(ENABLED, Kind.BOOLEAN, Optional.empty())
                 .transition(new Transition(START, SIGNAL, RUN, 0, Optional.empty(),
                     Optional.of(guard), Entry.INITIAL)));
             var first = open(machine, 0); var second = open(machine, 0)) {
            machine.close();
            guard.close();
            require(first.setFact(Write.set(ENABLED, MissionValue.bool(true)), WORK) ==
                        MissionStatus.READY && second.fact(ENABLED, WORK).value().isEmpty(),
                    "Instances hold isolated facts and share the released definition");
            post(first, SIGNAL, MissionValue.unit());
            var thrown = new IllegalStateException("Host observation unavailable");
            var failed = first.advance(2, (predicate, view, context) -> { throw thrown; }, WORK);
            require(failed.status() == MissionStatus.CALLBACK_FAILURE &&
                        failed.cause().orElseThrow() == thrown &&
                        first.snapshot().queuedEvents() == 1, "Cause and pending event retained");
            var view = new AtomicReference<ObservationView>();
            var expected = first.advance(3, (predicate, observed, context) -> {
                view.set(observed);
                require(observed.fact(ENABLED).value().orElseThrow().equals(MissionValue.bool(true)),
                        "Borrowed fact reads from the selected instance");
                return Reading.observed(Truth.TRUE);
            }, WORK);
            require(expected.state().equals(RUN) && second.snapshot().state().equals(START),
                    "Retained graph and guard stay usable");
            try {
                view.get().fact(ENABLED);
                throw new AssertionError("Observation view outlived the callback");
            } catch (IllegalStateException expectedExpiration) {
                require(view.get() != null, "Captured loan expired");
            }
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
            case "schema" -> schema();
            case "transitions" -> transitions();
            case "hierarchy" -> hierarchy();
            case "resources" -> resources();
            case "ownership" -> ownership();
            default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI mission machine " + category + " passed");
    }
}
