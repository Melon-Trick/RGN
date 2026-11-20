// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.runtime.NativeLibrary;
import rgn.mission.MissionAction;
import rgn.mission.MissionAction.Command;
import rgn.mission.MissionAction.Order;
import rgn.mission.MissionAction.Phase;
import rgn.mission.MissionAction.Receipt;
import rgn.mission.MissionAction.ReceiptKind;
import rgn.mission.MissionAction.Schema;
import rgn.mission.MissionAction.Ticket;
import rgn.mission.MissionAction.Wait;
import rgn.mission.MissionActionPlan;
import rgn.mission.MissionActionRun;
import rgn.mission.MissionCondition;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionCondition.Truth;
import rgn.mission.MissionEvent;
import rgn.mission.MissionFact;
import rgn.mission.MissionInstance;
import rgn.mission.MissionInstance.Observation;
import rgn.mission.MissionInstance.PostStatus;
import rgn.mission.MissionStatus;
import rgn.mission.MissionSubmachine;
import rgn.mission.MissionValue;
import rgn.mission.MissionValue.Kind;
import rgn.mission.StateMachine;
import rgn.mission.StateMachine.Entry;
import rgn.mission.StateMachine.Match;
import rgn.mission.StateMachine.StateId;
import rgn.mission.StateMachine.Transition;

public final class JniMissionActionContract {
    private static final long WORK = 8192, BYTES = 32768;
    private static final MissionActionPlan.Limits PLAN =
        new MissionActionPlan.Limits(24, 8, 8, 16, BYTES);
    private static final MissionAction.Limits RUN = new MissionAction.Limits(3, BYTES);
    private static final MissionAction.Scope SCOPE = new MissionAction.Scope(-2, Long.MIN_VALUE);
    private static final MissionAction.Id SCAN = new MissionAction.Id(-1),
                                            SAMPLE = new MissionAction.Id(2),
                                            COMBINE = new MissionAction.Id(3);
    private static final MissionAction.Resource SENSOR = new MissionAction.Resource(1),
                                                  TOOL = new MissionAction.Resource(2);
    private static final StateId IDLE = new StateId(1), ACTIVE = new StateId(2),
                                FINAL = new StateId(3), PARENT = new StateId(4);
    private static final MissionEvent.Id LAUNCH = new MissionEvent.Id(1),
                                         SUCCESS = new MissionEvent.Id(2),
                                         FAILURE = new MissionEvent.Id(3),
                                         CANCELLED = new MissionEvent.Id(4),
                                         REQUEST = new MissionEvent.Id(5),
                                         COMPLETE = new MissionEvent.Id(6);
    private static final MissionFact.Id CHILD_RESULT = new MissionFact.Id(1),
                                        ROOT_RESULT = new MissionFact.Id(2);
    private static final MissionValue VALUE = MissionValue.integer(Long.MIN_VALUE);
    private static final StateMachine.Limits DEFINITION =
        new StateMachine.Limits(16, 16, 8, 16, 8, BYTES, 4, 8, 4, 8, 8, 8);
    private static final MissionInstance.Limits INSTANCE =
        new MissionInstance.Limits(2, BYTES, BYTES, 8, 2);
    private static final Observation UNGUARDED = (predicate, view, context) -> {
        throw new AssertionError("Unexpected predicate " + predicate);
    };

    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }

    private static MissionActionPlan single() {
        try (var builder = MissionActionPlan.builder(PLAN, WORK, BYTES)) {
            var built = builder.action(new Schema(SCAN, Kind.UNIT, Kind.INTEGER, true), SENSOR)
                .invoke(SCAN, MissionValue.unit()).build();
            require(built.status() == MissionStatus.READY, "Build native plan");
            return built.plan().orElseThrow();
        }
    }

    private static MissionActionRun open(MissionActionPlan plan) {
        var result = plan.open(SCOPE, RUN, WORK);
        require(result.status() == MissionStatus.READY, "Open native run");
        return result.run().orElseThrow();
    }

    private static Order order(MissionActionRun run, Command command) {
        var next = run.next(WORK);
        var order = next.order().orElseThrow();
        require(next.status() == MissionStatus.READY && order.command() == command,
                "Native order " + command);
        return order;
    }

    private static Receipt receipt(Ticket ticket, ReceiptKind kind) {
        return new Receipt(ticket, kind, Optional.empty());
    }

    private static Receipt succeeded(Ticket ticket, MissionValue value) {
        return new Receipt(ticket, ReceiptKind.SUCCEEDED, Optional.of(value));
    }

    private static void finish(MissionActionRun run, Order order, MissionValue value) {
        require(run.receive(receipt(order.ticket(), ReceiptKind.ACCEPTED), WORK) ==
                    MissionStatus.READY &&
                run.receive(succeeded(order.ticket(), value), WORK) == MissionStatus.READY,
                "Settle one correlated attempt");
    }

    private static void closeRefused(AutoCloseable owner) throws Exception {
        try {
            owner.close();
            throw new AssertionError("Outstanding receipt lost its owner");
        } catch (IllegalStateException expected) {
            require(expected.getMessage().contains("receipts"), "Outstanding receipt error");
        }
    }

    private static void schemas() {
        try (var invalid = MissionActionPlan.builder(PLAN, WORK, BYTES);
             var capped = MissionActionPlan.builder(PLAN, WORK, 0);
             var plan = single(); var run = open(plan)) {
            var schema = new Schema(SCAN, Kind.UNIT, Kind.INTEGER, true);
            require(invalid.action(schema).invoke(SCAN, MissionValue.bool(true)).build().status() ==
                        MissionStatus.INVALID_INPUT, "Input schema validated by the C++ plan");
            require(capped.action(schema, SENSOR).invoke(SCAN, MissionValue.unit()).build().status() ==
                        MissionStatus.MEMORY_LIMIT, "Resource staging is bounded");
            require(run.next(0).status() == MissionStatus.WORK_LIMIT && run.statistics().active() == 0,
                    "Work refusal cannot issue a ticket");
            var started = order(run, Command.START);
            require(started.action().equals(SCAN) && started.ticket().scope().equals(SCOPE),
                    "Action and scope preserve 64-bit identities");
            require(run.receive(receipt(started.ticket(), ReceiptKind.ACCEPTED), WORK) ==
                        MissionStatus.READY &&
                    run.receive(succeeded(started.ticket(), MissionValue.real(1)), WORK) ==
                        MissionStatus.INVALID_INPUT && run.statistics().active() == 1,
                    "Wrong output type cannot release a resource");
            require(run.receive(succeeded(started.ticket(), VALUE), WORK) == MissionStatus.READY &&
                        run.result(started.ticket().invocation()).orElseThrow().equals(VALUE),
                    "Typed result survives JNI");
        }
    }

    private static void receipts() throws Exception {
        try (var plan = single(); var run = open(plan)) {
            plan.close();
            var started = order(run, Command.START);
            closeRefused(run);
            require(run.cancel(WORK) == MissionStatus.READY && run.phase() == Phase.STOPPING,
                    "Cancel preserves the live claim");
            require(run.receive(receipt(started.ticket(), ReceiptKind.CANCELLED), WORK) ==
                        MissionStatus.INVALID_INPUT, "Stop order required before cancellation receipt");
            require(order(run, Command.STOP).ticket().equals(started.ticket()) &&
                        run.next(WORK).reason() == Wait.RECEIPT && run.resume(WORK) == MissionStatus.REFUSED,
                    "Stop addresses the exact original attempt");
            require(run.receive(receipt(started.ticket(), ReceiptKind.CANCELLED), WORK) ==
                        MissionStatus.READY && run.phase() == Phase.CANCELLED &&
                        run.statistics().active() == 0, "Terminal receipt releases the claim");
            require(run.resume(WORK) == MissionStatus.READY, "Configured resumption");
            var retry = order(run, Command.START);
            require(retry.ticket().attempt() != started.ticket().attempt() &&
                        retry.ticket().invocation() == started.ticket().invocation() &&
                        run.receive(receipt(started.ticket(), ReceiptKind.ACCEPTED), WORK) ==
                            MissionStatus.INVALID_INPUT, "Stale receipt cannot affect a new attempt");
            finish(run, retry, VALUE);
        }
    }

    private static void composition() {
        try (var builder = MissionActionPlan.builder(PLAN, WORK, BYTES);
             var plan = builder.action(new Schema(SCAN, Kind.UNIT, Kind.UNIT, true), SENSOR)
                 .action(new Schema(COMBINE, Kind.UNIT, Kind.UNIT, true), SENSOR, TOOL)
                 .action(new Schema(SAMPLE, Kind.UNIT, Kind.UNIT, true), TOOL)
                 .sequence().parallel().invoke(SCAN, MissionValue.unit())
                     .invoke(COMBINE, MissionValue.unit()).invoke(SAMPLE, MissionValue.unit()).end()
                 .invoke(SAMPLE, MissionValue.unit()).end().build().plan().orElseThrow();
             var run = open(plan)) {
            var scanner = order(run, Command.START);
            var sampler = order(run, Command.START);
            require(scanner.action().equals(SCAN) && sampler.action().equals(SAMPLE) &&
                        run.next(WORK).reason() == Wait.RESOURCE &&
                        run.next(1).reason() == Wait.RESOURCE, "Disjoint branch bypasses the conflict");
            finish(run, sampler, MissionValue.unit());
            require(run.next(WORK).reason() == Wait.RESOURCE, "Combined action needs both resources");
            finish(run, scanner, MissionValue.unit());
            var combined = order(run, Command.START);
            require(combined.action().equals(COMBINE) && run.next(WORK).order().isEmpty(),
                    "Sequence waits for the parallel group to finish");
            finish(run, combined, MissionValue.unit());
            finish(run, order(run, Command.START), MissionValue.unit());
            require(run.phase() == Phase.SUCCEEDED && run.statistics().succeeded() == 4,
                    "All four native invocations completed");
        }
    }

    private static StateMachine actionMachine(MissionActionPlan plan, Kind input,
                                             Optional<MissionCondition> guard) {
        try (var builder = StateMachine.builder(2, DEFINITION, WORK, BYTES)) {
            var binding = new MissionAction.Binding(plan, RUN, SUCCESS, FAILURE, CANCELLED);
            var launch = new Transition(IDLE, LAUNCH, ACTIVE, 0, Optional.empty(), guard,
                                        Entry.INITIAL);
            var completion = new Transition(ACTIVE, SUCCESS, FINAL, 0,
                Optional.of(new Match(Optional.of(CHILD_RESULT), VALUE)), Optional.empty(),
                Entry.INITIAL);
            return builder.initial(IDLE).state(IDLE, false).state(ACTIVE, false).state(FINAL, true)
                .event(LAUNCH, input).event(SUCCESS, Kind.UNIT).event(FAILURE, Kind.UNIT)
                .event(CANCELLED, Kind.UNIT).fact(CHILD_RESULT, Kind.INTEGER, Optional.empty())
                .act(launch, binding, new MissionAction.Output[] {new MissionAction.Output(0, CHILD_RESULT)})
                .transition(completion).build().definition().orElseThrow();
        }
    }

    private static MissionInstance open(StateMachine machine) {
        return machine.open(INSTANCE, WORK, 0, OptionalLong.of(SCOPE.owner()))
            .instance().orElseThrow();
    }

    private static void bindings() throws Exception {
        try (var plan = single(); var machine = actionMachine(plan, Kind.UNIT, Optional.empty());
             var instance = open(machine)) {
            plan.close();
            require(machine.open(INSTANCE, WORK, 0, OptionalLong.empty()).status() ==
                        MissionStatus.INVALID_INPUT, "Attached actions require an owner lifetime");
            require(instance.post(new MissionEvent(SUCCESS, MissionValue.unit()), WORK) ==
                        PostStatus.INVALID_INPUT, "Host cannot forge action completion");
            require(instance.post(new MissionEvent(LAUNCH, MissionValue.unit()), WORK) ==
                        PostStatus.ACCEPTED && instance.advance(1, UNGUARDED, WORK).state().equals(ACTIVE),
                    "The transition installs a native run");
            var order = instance.nextAction(WORK).order().orElseThrow();
            closeRefused(instance);
            require(instance.receiveAction(receipt(order.ticket(), ReceiptKind.ACCEPTED), WORK) ==
                        MissionStatus.READY && instance.actionPhase() == Phase.RUNNING,
                    "Accept attached action");
            var result = succeeded(order.ticket(), VALUE);
            require(instance.receiveAction(result, 0) == MissionStatus.WORK_LIMIT &&
                        instance.fact(CHILD_RESULT, WORK).value().isEmpty(), "Denied result is atomic");
            require(instance.receiveAction(result, WORK) == MissionStatus.READY &&
                        instance.fact(CHILD_RESULT, WORK).value().orElseThrow().equals(VALUE) &&
                        instance.advance(2, UNGUARDED, WORK).state().equals(FINAL),
                    "Terminal receipt publishes the typed fact and conclusion");
        }
    }

    private static void mounts() {
        try (var guardBuilder = MissionCondition.builder(new MissionCondition.Limits(2, 2, BYTES),
                                                         WORK);
             var guard = guardBuilder.test(new Predicate(1)).build().condition().orElseThrow();
             var plan = single(); var child = actionMachine(plan, Kind.INTEGER, Optional.of(guard));
             var builder = StateMachine.builder(3, DEFINITION, WORK, BYTES);
             var parent = builder.initial(PARENT).state(PARENT, false).state(FINAL, true)
                 .event(REQUEST, Kind.INTEGER).event(COMPLETE, Kind.UNIT)
                 .fact(ROOT_RESULT, Kind.INTEGER, Optional.empty())
                 .mount(new MissionSubmachine(PARENT, child, COMPLETE,
                                              new MissionSubmachine.Limits(BYTES, BYTES, 0)),
                        new MissionSubmachine.EventPort[] {new MissionSubmachine.EventPort(REQUEST, LAUNCH)},
                        new MissionSubmachine.OutputPort[] {
                            new MissionSubmachine.OutputPort(CHILD_RESULT, ROOT_RESULT)})
                 .transition(new Transition(PARENT, COMPLETE, FINAL, 0,
                     Optional.of(new Match(Optional.of(ROOT_RESULT), VALUE)),
                     Optional.empty(), Entry.INITIAL))
                 .build().definition().orElseThrow();
             var instance = open(parent)) {
            child.close();
            plan.close();
            guard.close();
            require(instance.post(new MissionEvent(COMPLETE, MissionValue.unit()), WORK) ==
                        PostStatus.INVALID_INPUT &&
                    instance.post(new MissionEvent(REQUEST, VALUE), WORK) == PostStatus.ACCEPTED,
                    "Completion port is private and external input is typed");
            var routed = instance.advance(1, (predicate, view, context) -> {
                require(view.input().state().equals(IDLE) && view.input().event().id().equals(LAUNCH) &&
                            view.input().submachineDepth() == 1 &&
                            view.fact(CHILD_RESULT).status() == MissionStatus.READY,
                        "Observation borrows the actual child scope");
                return Reading.observed(Truth.TRUE);
            }, WORK);
            require(routed.submachineDepth() == 1 && routed.state().equals(PARENT),
                    "Port sends exactly one child input");
            var order = instance.nextAction(WORK).order().orElseThrow();
            require(instance.receiveAction(receipt(order.ticket(), ReceiptKind.ACCEPTED), WORK) ==
                        MissionStatus.READY &&
                    instance.receiveAction(succeeded(order.ticket(), VALUE), WORK) ==
                        MissionStatus.READY, "Mounted action is settled by the root");
            var returned = instance.advance(2, UNGUARDED, WORK);
            require(returned.event().orElseThrow().equals(SUCCESS) && returned.submachineDepth() == 1 &&
                        instance.fact(ROOT_RESULT, WORK).value().orElseThrow().equals(VALUE),
                    "Child output port publishes into the parent");
            require(instance.advance(3, UNGUARDED, WORK).state().equals(FINAL),
                    "Child completion drives the parent conclusion");
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
            case "schemas" -> schemas();
            case "receipts" -> receipts();
            case "composition" -> composition();
            case "bindings" -> bindings();
            case "mounts" -> mounts();
            default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI mission action " + category + " passed");
    }
}
