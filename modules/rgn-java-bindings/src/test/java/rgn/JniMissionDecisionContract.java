// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Consumer;
import rgn.internal.runtime.NativeLibrary;
import rgn.mission.MissionCondition;
import rgn.mission.MissionCondition.Builder;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionCondition.Truth;
import rgn.mission.MissionDecision;
import rgn.mission.MissionDecision.Branch;
import rgn.mission.MissionStatus;
import rgn.support.QueryContext;

public final class JniMissionDecisionContract {
    private static final long WORK = 1024, BYTES = 16384;
    private static final MissionCondition.Limits CONDITION_LIMITS =
        new MissionCondition.Limits(64, 16, BYTES);
    private static final MissionDecision.Limits DECISION_LIMITS =
        new MissionDecision.Limits(8, BYTES);
    private static final Predicate FIRST = new Predicate(Long.MIN_VALUE);
    private static final Predicate SECOND = new Predicate(2);
    private static final Predicate THIRD = new Predicate(3);
    private static final Branch THEN = new Branch(-1), ELSE_IF = new Branch(2),
                                ELSE = new Branch(3), UNKNOWN = new Branch(4);

    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }

    private static void rejects(Class<? extends Throwable> expected, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable failure) {
            if (expected.isInstance(failure))
                return;
            throw new AssertionError("Unexpected failure", failure);
        }
        throw new AssertionError("Expected " + expected.getSimpleName());
    }

    private static MissionCondition condition(Consumer<Builder> declare) {
        try (var builder = MissionCondition.builder(CONDITION_LIMITS, WORK)) {
            declare.accept(builder);
            var built = builder.build();
            require(built.status() == MissionStatus.READY, "Condition setup " + built.status());
            return built.condition().orElseThrow();
        }
    }

    private static MissionDecision decision(MissionCondition first, MissionCondition second,
                                            boolean handlesUnknown) {
        try (var builder = MissionDecision.builder(DECISION_LIMITS, WORK)) {
            builder.ifThen(first, THEN).elseIf(second, ELSE_IF).otherwise(ELSE);
            if (handlesUnknown)
                builder.onUnknown(UNKNOWN);
            var built = builder.build();
            require(built.status() == MissionStatus.READY, "Decision setup " + built.status());
            return built.decision().orElseThrow();
        }
    }

    private static void truth(MissionCondition condition, Truth first, Truth second, Truth third,
                              Truth expected) {
        var result = condition.evaluate((predicate, context) -> {
            if (predicate.equals(FIRST))
                return Reading.observed(first);
            if (predicate.equals(SECOND))
                return Reading.observed(second);
            require(predicate.equals(THIRD), "Unexpected predicate identity");
            return Reading.observed(third);
        }, WORK, BYTES);
        require(result.reading().status() == MissionStatus.READY &&
                    result.reading().truth().orElseThrow() == expected &&
                    result.cause().isEmpty() && result.statistics().work() > 0,
                "Truth contract " + result);
    }

    private static void logic() {
        try (var all = condition(b -> b.all().test(FIRST).test(SECOND).end());
             var any = condition(b -> b.any().test(FIRST).test(SECOND).end());
             var xor = condition(b -> b.exclusiveOr().test(FIRST).test(SECOND).end());
             var not = condition(b -> b.negate().test(FIRST).end());
             var exactlyOne = condition(b -> b.exactlyOne().test(FIRST).test(SECOND)
                                                         .test(THIRD).end())) {
            for (Truth a : Truth.values()) {
                truth(not, a, null, null, switch (a) {
                    case FALSE -> Truth.TRUE;
                    case TRUE -> Truth.FALSE;
                    case UNKNOWN -> Truth.UNKNOWN;
                });
                for (Truth b : Truth.values()) {
                    truth(all, a, b, null, a == Truth.FALSE || b == Truth.FALSE ? Truth.FALSE :
                                          a == Truth.UNKNOWN || b == Truth.UNKNOWN ? Truth.UNKNOWN :
                                          Truth.TRUE);
                    truth(any, a, b, null, a == Truth.TRUE || b == Truth.TRUE ? Truth.TRUE :
                                          a == Truth.UNKNOWN || b == Truth.UNKNOWN ? Truth.UNKNOWN :
                                          Truth.FALSE);
                    truth(xor, a, b, null, a == Truth.UNKNOWN || b == Truth.UNKNOWN ? Truth.UNKNOWN :
                                          a == b ? Truth.FALSE : Truth.TRUE);
                }
            }
            truth(exactlyOne, Truth.FALSE, Truth.TRUE, Truth.FALSE, Truth.TRUE);
            truth(exactlyOne, Truth.TRUE, Truth.TRUE, Truth.UNKNOWN, Truth.FALSE);
            truth(exactlyOne, Truth.UNKNOWN, Truth.TRUE, Truth.FALSE, Truth.UNKNOWN);
        }
    }

    private static void order() {
        try (var nested = condition(b -> b.any().all().test(FIRST).test(SECOND).end()
                                                .negate().test(THIRD).end().end())) {
            var seen = new ArrayList<Predicate>();
            var result = nested.evaluate((predicate, context) -> {
                seen.add(predicate);
                return Reading.observed(Truth.TRUE);
            }, WORK, BYTES);
            require(seen.equals(List.of(FIRST, SECOND)), "Short-circuit in declaration order " + seen);
            require(result.reading().truth().orElseThrow() == Truth.TRUE &&
                        result.statistics().work() == 4,
                    "Skipped subtree is not charged");
        }
    }

    private static void branches() {
        try (var first = condition(b -> b.test(FIRST)); var second = condition(b -> b.test(SECOND));
             var handling = decision(first, second, true); var waiting = decision(first, second, false)) {
            first.close();
            second.close();
            var selected = handling.select((predicate, context) -> Reading.observed(Truth.TRUE),
                                           WORK, BYTES);
            require(selected.branch().orElseThrow().equals(THEN) && selected.guard().orElseThrow() == 0,
                    "First true guard wins after closing condition views");
            selected = handling.select((predicate, context) -> Reading.observed(
                predicate.equals(FIRST) ? Truth.FALSE : Truth.TRUE), WORK, BYTES);
            require(selected.branch().orElseThrow().equals(ELSE_IF) &&
                        selected.guard().orElseThrow() == 1,
                    "Else-if retains native guard index");
            selected = handling.select((predicate, context) -> Reading.observed(Truth.FALSE),
                                       WORK, BYTES);
            require(selected.branch().orElseThrow().equals(ELSE) && selected.guard().isEmpty(),
                    "Else has no guard index");
            MissionCondition.Source unknown = (predicate, context) -> {
                require(predicate.equals(FIRST), "Unknown guard prevents lower priority observation");
                return Reading.observed(Truth.UNKNOWN);
            };
            selected = handling.select(unknown, WORK, BYTES);
            require(selected.branch().orElseThrow().equals(UNKNOWN) && selected.guard().orElseThrow() == 0,
                    "Explicit unknown branch");
            selected = waiting.select(unknown, WORK, BYTES);
            require(selected.status() == MissionStatus.WAITING_FOR_OBSERVATION &&
                        selected.branch().isEmpty() && selected.guard().orElseThrow() == 0,
                    "Unknown waits without issuing a branch");
        }
    }

    private static void resources() {
        try (var malformed = MissionCondition.builder(CONDITION_LIMITS, WORK);
             var nodeBound = MissionCondition.builder(new MissionCondition.Limits(1, 4, BYTES), WORK);
             var depthBound = MissionCondition.builder(new MissionCondition.Limits(4, 1, BYTES), WORK);
             var workBound = MissionCondition.builder(CONDITION_LIMITS, 0);
             var memoryBound = MissionCondition.builder(new MissionCondition.Limits(4, 4, 0), WORK);
             var branchBound = MissionDecision.builder(new MissionDecision.Limits(1, BYTES), WORK);
             var leaf = condition(b -> b.test(FIRST))) {
            require(malformed.exclusiveOr().test(FIRST).end().build().status() ==
                        MissionStatus.INVALID_INPUT, "Invalid arity");
            require(nodeBound.negate().test(FIRST).end().build().status() == MissionStatus.NODE_LIMIT,
                    "Native condition node quota");
            require(depthBound.negate().test(FIRST).end().build().status() == MissionStatus.DEPTH_LIMIT,
                    "Native condition depth quota");
            require(workBound.test(FIRST).build().status() == MissionStatus.WORK_LIMIT,
                    "Native setup work quota");
            require(memoryBound.test(FIRST).build().status() == MissionStatus.MEMORY_LIMIT,
                    "Native setup byte quota");
            require(branchBound.ifThen(leaf, THEN).otherwise(ELSE).build().status() ==
                        MissionStatus.BRANCH_LIMIT, "Native decision branch quota");
            var work = leaf.evaluate((predicate, context) -> {
                require(!context.consume(2), "Callback exhausts remaining work");
                return Reading.observed(Truth.TRUE);
            }, 2, BYTES);
            require(work.reading().status() == MissionStatus.WORK_LIMIT && work.cause().isEmpty(),
                    "Ignored callback overdraw cannot publish");
            var memory = leaf.evaluate((predicate, context) -> {
                context.allocate(32, 8);
                return Reading.observed(Truth.TRUE);
            }, WORK, 0);
            require(memory.reading().status() == MissionStatus.MEMORY_LIMIT &&
                        memory.cause().isEmpty(), "Scratch quota carries a status");
            var refused = leaf.evaluate((predicate, context) -> Reading.unavailable(MissionStatus.REFUSED),
                                        WORK, BYTES);
            require(refused.reading().status() == MissionStatus.REFUSED && refused.cause().isEmpty(),
                    "Typed refusal survives JNI");
        }
    }

    private static void ownership() throws InterruptedException {
        try (var leaf = condition(b -> b.test(FIRST)); var unrelated = condition(b -> b.test(THIRD))) {
            var context = new AtomicReference<QueryContext>();
            var allocation = new AtomicReference<MemorySegment>();
            var result = leaf.evaluate((predicate, query) -> {
                context.set(query);
                allocation.set(query.allocate(32, 8));
                return Reading.observed(Truth.TRUE);
            }, WORK, BYTES);
            require(result.reading().status() == MissionStatus.READY &&
                        result.statistics().peakScratchBytes() >= 32,
                    "Callback scratch charged to native evaluation");
            rejects(IllegalStateException.class, () -> context.get().remainingWork());
            require(!allocation.get().scope().isAlive(), "Callback allocation expires on return");

            var cause = new IllegalStateException("Host source failed");
            result = leaf.evaluate((predicate, query) -> { throw cause; }, WORK, BYTES);
            require(result.reading().status() == MissionStatus.CALLBACK_FAILURE &&
                        result.cause().orElseThrow() == cause,
                    "Host exception preserved in the result");
            result = leaf.evaluate((predicate, query) -> {
                unrelated.close();
                return Reading.observed(Truth.TRUE);
            }, WORK, BYTES);
            require(result.reading().status() == MissionStatus.CALLBACK_FAILURE &&
                        result.cause().orElseThrow() instanceof IllegalStateException,
                    "Reentrant close rejected without consuming the other owner");
            var wrongThread = new AtomicReference<Throwable>();
            Thread.ofVirtual().start(() -> {
                try {
                    unrelated.close();
                } catch (Throwable failure) {
                    wrongThread.set(failure);
                }
            }).join();
            require(wrongThread.get() instanceof WrongThreadException, "Wrong Java owner thread");
            truth(unrelated, null, null, Truth.TRUE, Truth.TRUE);
            unrelated.close();
            rejects(IllegalStateException.class, () -> unrelated.evaluate(
                (predicate, query) -> Reading.observed(Truth.TRUE), WORK, BYTES));
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        switch (args[args.length - 1]) {
            case "logic" -> logic();
            case "order" -> order();
            case "branches" -> branches();
            case "resources" -> resources();
            case "ownership" -> ownership();
            default -> throw new IllegalArgumentException(args[args.length - 1]);
        }
        System.out.println("JNI mission decision " + args[args.length - 1] + " passed");
    }
}
