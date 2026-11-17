// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Actual custom native registry -> physical context -> query -> checked sequence. */
public final class JniSearchFactoriesContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, MARK = Long.MIN_VALUE + 73;
    private static final String KEY = "host.checked";
    private static final NativePlan.Limits PLAN = new NativePlan.Limits(WORK, BYTES, BYTES);
    private static final SearchRegistry.DelegationLimits CHILDREN =
        new SearchRegistry.DelegationLimits(8, 4, 128);
    private static SearchRegistry.Limits limits(long callback, int slots) {
        return new SearchRegistry.Limits(8, 4096, WORK, BYTES, callback, slots);
    }
    private static NativeRegistries registry(long callback, int slots,
                                             SearchRegistry.DelegationLimits children) {
        var built = NativeRegistries.custom(limits(callback, slots), children, BYTES);
        require(built.status() == Status.READY, "custom registry " + built);
        return built.registries().orElseThrow();
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    static final class Proxy implements SearchAlgorithm {
        final String childKey;
        int creates, reports, advances, copies, cancels, closes;
        boolean probe, overdraw, oversized, oversizedScratch, consumerOverdraw, copyCreates,
            foreign, cancelChild;
        RuntimeException createError, reportError, advanceError, copyError, cancelError, closeError;
        Context creator, last;
        Workspace consumer;
        PathSink output;
        MemorySegment workspace, scratch, consumerScratch, consumerWorkspace;
        Delegate saved;
        boolean workspaceDuringClose;
        boolean nullState, nullReport, overdrawAdvance;
        Runnable nested;
        Proxy(String childKey) { this.childKey = childKey; }
        @Override
        public State create(Input input, Context context) {
            ++creates;
            creator = context;
            if (createError != null)
                throw createError;
            if (nullState)
                return null;
            if (nested != null)
                nested.run();
            if (foreign && saved != null) {
                try {
                    saved.read(context);
                    throw new AssertionError("foreign-parent delegate accepted");
                } catch (SearchQuery.SearchException refused) {
                    require(refused.status() == Status.INVALID, "foreign-parent protocol refusal");
                }
            }
            if (probe) {
                workspace = context.workspace(32, 8);
                workspace.set(ValueLayout.JAVA_LONG, 0, MARK);
                scratch = context.allocate(24, 8);
                scratch.set(ValueLayout.JAVA_LONG, 0, MARK);
                var evaluation = context.evaluate(input.initial());
                require(evaluation.status() == SearchSpace.Availability.READY && !evaluation.goal(),
                        "actual source evaluation " + evaluation);
                long before = context.remainingWork();
                require(context.expand(input.initial(), (transition, view) -> {
                    consumer = view;
                    require(!(view instanceof Context), "consumer has workspace only");
                    require(transition.target() != input.initial() &&
                                Double.isFinite(transition.cost()),
                            "real native transition");
                    require(view.consume(3), "shared consumer credits");
                    consumerScratch = view.allocate(24, 8);
                    consumerScratch.set(ValueLayout.JAVA_LONG, 0, MARK);
                    consumerWorkspace = view.workspace(24, 8);
                    consumerWorkspace.set(ValueLayout.JAVA_LONG, 0, MARK);
                    return true;
                }) == SearchSpace.Availability.READY, "source expansion");
                require(context.remainingWork() <= before - 3, "no consumer grant reset");
                expect(IllegalStateException.class, () -> consumer.remainingWork());
                expect(IllegalStateException.class,
                       () -> consumerScratch.get(ValueLayout.JAVA_LONG, 0));
            }
            if (overdraw)
                context.consume(context.remainingWork() + 1);
            if (oversized)
                try {
                    context.workspace(BYTES * 2, 8);
                } catch (SearchQuery.SearchException ignored) {
                }
            if (oversizedScratch)
                context.allocate(BYTES * 2, 8);
            if (consumerOverdraw)
                context.expand(input.initial(), (transition, view) -> {
                    view.allocate(BYTES * 2, 8);
                    return true;
                });
            Delegate selected =
                (overdraw || oversized) ? null : context.delegate(childKey, input.limits());
            if (saved == null)
                saved = selected;
            return new State() {
                @Override
                public Snapshot report() {
                    ++reports;
                    if (reportError != null)
                        throw reportError;
                    if (nullReport)
                        return null;
                    return selected == null
                        ? new Snapshot(input.revision(), SearchQuery.Phase.FOUND, 1, 0, 1, 0, 0)
                        : selected.snapshot();
                }
                @Override
                public Snapshot advance(Context view, long maximum) {
                    ++advances;
                    last = view;
                    if (advanceError != null)
                        throw advanceError;
                    if (overdrawAdvance) {
                        require(!view.consume(view.remainingWork() + 1), "advance grant exhausted");
                        return null;
                    }
                    if (probe)
                        require(workspace.get(ValueLayout.JAVA_LONG, 0) == MARK,
                                "workspace survives callback return");
                    return cancelChild ? selected.cancel(view) : selected.advance(view, maximum);
                }
                @Override
                public Status copy(Context view, PathSink sink) {
                    ++copies;
                    last = view;
                    output = sink;
                    if (copyError != null)
                        throw copyError;
                    if (copyCreates)
                        try {
                            view.delegate("rgn.astar", input.limits());
                        } catch (SearchQuery.SearchException ignored) {
                        }
                    return selected.copy(view, sink);
                }
                @Override
                public Status cancel() {
                    ++cancels;
                    if (cancelError != null)
                        throw cancelError;
                    return Status.READY;
                }
                @Override
                public void close() {
                    ++closes;
                    if (probe)
                        workspaceDuringClose = workspace.get(ValueLayout.JAVA_LONG, 0) == MARK;
                    if (closeError != null)
                        throw closeError;
                }
            };
        }
    }
    private static NativePlan.Report finish(NativePlan plan) {
        var report = plan.report();
        for (int slice = 0;
             slice < 16 && report.snapshot().orElseThrow().phase() == NativePlan.Phase.PLANNING;
             ++slice)
            report = plan.advance(1000);
        return report;
    }
    private static NativePlan.Report run(NativeRegistries registry, Proxy algorithm) {
        try (var context =
                 JniMovementSourceContract.context(new JniMovementSourceContract.Host(), registry);
             var profile = JniMovementSourceContract.profile(KEY)) {
            var build = JniMovementSourceContract.open(context, profile,
                                                       new JniMovementSourceContract.World(), PLAN);
            if (build.plan().isEmpty())
                return build.report();
            try (var plan = build.plan().orElseThrow()) {
                return finish(plan);
            }
        }
    }
    private static void composition() {
        for (String key : List.of("rgn.astar", "rgn.dijkstra")) {
            var algorithm = new Proxy(key);
            algorithm.probe = true;
            try (var registry = registry(BYTES, 8, CHILDREN)) {
                require(registry.add(KEY, algorithm).status() == Status.READY, "factory added");
                require(registry.inspect().strategies() == 1, "actual native registration");
                try (var context = JniMovementSourceContract.context(
                         new JniMovementSourceContract.Host(), registry);
                     var profile = JniMovementSourceContract.profile(KEY)) {
                    var world = new JniMovementSourceContract.World();
                    var built = JniMovementSourceContract.open(context, profile, world, PLAN);
                    require(built.report().status() == Status.READY,
                            "physical custom open " + built.report());
                    try (var plan = built.plan().orElseThrow()) {
                        var result = finish(plan);
                        require(result.status() == Status.READY, "custom physical route " + result);
                        var sequence = plan.sequence().orElseThrow();
                        require(sequence.phases() == 2 && sequence.cost() == 6 &&
                                    world.validates > 0,
                                "checked real sequence");
                        int reads = algorithm.reports;
                        plan.report();
                        plan.report();
                        require(algorithm.reports == reads && reads == 1,
                                "report is native cached metadata");
                        expect(IllegalStateException.class,
                               () -> algorithm.creator.remainingWork());
                        expect(IllegalStateException.class,
                               () -> algorithm.scratch.get(ValueLayout.JAVA_LONG, 0));
                    }
                }
                require(algorithm.creates == 1 && algorithm.closes == 1 &&
                            algorithm.workspaceDuringClose,
                        "one state and workspace retirement");
                require(registry.liveJavaQueries() == 0 && registry.inspect().liveQueries() == 0,
                        "no retained query");
                expect(IllegalStateException.class,
                       () -> algorithm.workspace.get(ValueLayout.JAVA_LONG, 0));
                expect(IllegalStateException.class,
                       () -> algorithm.consumerWorkspace.get(ValueLayout.JAVA_LONG, 0));
                expect(
                    IllegalStateException.class,
                    () -> algorithm.output.offer(new SearchQuery.Step(0, OptionalLong.empty(), 0)));
            }
        }
    }
    private static void ownership() throws Exception {
        var algorithm = new Proxy("rgn.astar");
        algorithm.probe = true;
        var registry = registry(BYTES, 8, CHILDREN);
        registry.add(KEY, algorithm);
        var context =
            JniMovementSourceContract.context(new JniMovementSourceContract.Host(), registry);
        var profile = JniMovementSourceContract.profile(KEY);
        var plan = JniMovementSourceContract
                       .open(context, profile, new JniMovementSourceContract.World(), PLAN)
                       .plan()
                       .orElseThrow();
        registry.close();
        context.close();
        profile.close();
        try (plan) {
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    plan.report();
                } catch (Throwable error) {
                    failure.set(error);
                }
                try {
                    algorithm.saved.snapshot();
                    failure.set(new AssertionError("foreign cached delegate snapshot accepted"));
                } catch (WrongThreadException expected) {
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof WrongThreadException, "foreign owner rejected");
            require(finish(plan).status() == Status.READY,
                    "captured root/profile/context after facade closure");
        }
        require(algorithm.closes == 1 && registry.liveJavaQueries() == 0,
                "closed parent keeps only needed captures");
        var error = new AtomicReference<Throwable>();
        var virtual = Thread.ofVirtual().start(() -> {
            try (var root = registry(BYTES, 8, CHILDREN)) {
                var proxy = new Proxy("rgn.dijkstra");
                root.add(KEY, proxy);
                Thread.sleep(1);
                require(run(root, proxy).status() == Status.READY && proxy.closes == 1,
                        "virtual owner");
            } catch (Throwable problem) {
                error.set(problem);
            }
        });
        virtual.join();
        require(error.get() == null, "virtual callback " + error.get());
    }
    private static void resources() {
        // Distinct overlapping queries consume distinct VM slots. Closing one
        // releases its slot, but never makes its delegate valid for another.
        var concurrent = new Proxy("rgn.astar");
        concurrent.foreign = true;
        try (var root = registry(BYTES, 1, CHILDREN);
             var context =
                 JniMovementSourceContract.context(new JniMovementSourceContract.Host(), root);
             var profile = JniMovementSourceContract.profile(KEY)) {
            concurrent.nested = () -> expect(IllegalStateException.class, () -> root.inspect());
            root.add(KEY, concurrent);
            var first = JniMovementSourceContract
                            .open(context, profile, new JniMovementSourceContract.World(), PLAN)
                            .plan()
                            .orElseThrow();
            try (first) {
                require(root.liveJavaQueries() == 1, "one live VM state");
                var refused = JniMovementSourceContract.open(
                    context, profile, new JniMovementSourceContract.World(), PLAN);
                try (var second = refused.plan().orElseThrow()) {
                    require(finish(second).status() == Status.MEMORY_LIMIT,
                            "second live state refused before factory");
                }
                require(concurrent.creates == 1 && root.liveJavaQueries() == 1,
                        "refusal preserves original state");
                require(finish(first).status() == Status.READY, "original grant remains usable");
            }
            require(run(root, concurrent).status() == Status.INVALID && concurrent.closes == 1 &&
                        root.liveJavaQueries() == 0,
                    "ignored foreign-parent attempt stays latched and retires its partial slot");
            concurrent.foreign = false;
            require(run(root, concurrent).status() == Status.READY && concurrent.closes == 2,
                    "a fresh valid state remains usable after the refusal");
        }
        require(NativeRegistries.custom(limits(BYTES, 1), CHILDREN, 0).status() ==
                    Status.MEMORY_LIMIT,
                "handle preflight");
        var base = NativeRegistries.custom(limits(BYTES, 1), CHILDREN, BYTES);
        base.registries().orElseThrow().close();
        long exact = base.handleBytes() + base.registryControlBytes();
        try (var root = NativeRegistries.custom(limits(BYTES, 1), CHILDREN, exact)
                            .registries()
                            .orElseThrow()) {
            require(root.inspect().status() == Status.READY, "exact root controls");
        }
        require(NativeRegistries.custom(limits(BYTES, 1), CHILDREN, exact - 1).status() ==
                    Status.MEMORY_LIMIT,
                "reduced root controls");
        require(
            NativeRegistries
                    .custom(new SearchRegistry.Limits(1, 4096, 0, BYTES, BYTES, 1), CHILDREN, BYTES)
                    .status() == Status.WORK_LIMIT,
            "setup work");
        require(
            NativeRegistries
                    .custom(new SearchRegistry.Limits(1, 4096, WORK, 0, BYTES, 1), CHILDREN, BYTES)
                    .status() == Status.MEMORY_LIMIT,
            "setup conversion cap");
        for (int kind = 0; kind < 6; ++kind) {
            var algorithm = new Proxy("rgn.astar");
            algorithm.overdraw = kind == 2;
            algorithm.nullReport = algorithm.overdraw;
            algorithm.oversized = kind == 3;
            algorithm.oversizedScratch = kind == 4;
            algorithm.consumerOverdraw = kind == 5;
            try (var root = registry(kind == 0 ? 0 : BYTES, kind == 1 ? 0 : 8, CHILDREN)) {
                root.add(KEY, algorithm);
                var result = run(root, algorithm);
                require(result.status() != Status.READY, "resource refusal " + kind + " " + result);
                require(result.status() == (kind == 2 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT),
                        "resource status preserved " + kind + " " + result);
                if (algorithm.overdraw)
                    require(result.failure().isEmpty() && algorithm.closes == 1,
                            "scope refusal retires the state without a synthetic cause: " + result);
                require(result.snapshot().isEmpty() ||
                            result.snapshot().orElseThrow().phase() != NativePlan.Phase.READY,
                        "no fabricated route");
                if (kind < 2)
                    require(algorithm.creates == 0, "preflight before host factory");
                require(root.liveJavaQueries() == 0 && root.inspect().liveQueries() == 0,
                        "resource state retired");
            }
        }
        var advancing = new Proxy("rgn.astar");
        advancing.overdrawAdvance = true;
        try (var root = registry(BYTES, 8, CHILDREN)) {
            root.add(KEY, advancing);
            var result = run(root, advancing);
            require(result.status() == Status.WORK_LIMIT && result.failure().isEmpty() &&
                        advancing.advances == 1 && advancing.closes == 1 &&
                        root.liveJavaQueries() == 0,
                    "absent advance result keeps the refusal and retires the state: " + result);
        }
    }
    private static void failures() {
        for (boolean afterReturn : List.of(false, true)) {
            var invalid = new Proxy("rgn.astar");
            invalid.nullState = !afterReturn;
            invalid.nullReport = afterReturn;
            try (var root = registry(BYTES, 8, CHILDREN)) {
                root.add(KEY, invalid);
                var failed = run(root, invalid);
                require(failed.status() == Status.CALLBACK_FAILURE &&
                            failed.failure().orElseThrow() instanceof NullPointerException,
                        "null callback result is the first cause");
                require(invalid.closes == (afterReturn ? 1 : 0) && root.liveJavaQueries() == 0 &&
                            root.inspect().liveQueries() == 0,
                        "null result returns the VM slot and retires only a returned state");
            }
        }
        for (int kind = 0; kind < 4; ++kind) {
            var primary = new IllegalStateException("factory primary " + kind);
            var secondary = new IllegalStateException("factory close " + kind);
            var algorithm = new Proxy("rgn.astar");
            algorithm.closeError = secondary;
            if (kind == 0)
                algorithm.createError = primary;
            if (kind == 1)
                algorithm.reportError = primary;
            if (kind == 2)
                algorithm.advanceError = primary;
            if (kind == 3)
                algorithm.copyError = primary;
            try (var root = registry(BYTES, 8, CHILDREN)) {
                root.add(KEY, algorithm);
                var result = run(root, algorithm);
                require(result.status() == Status.CALLBACK_FAILURE &&
                            result.failure().orElseThrow() == primary,
                        "first cause identity " + kind + " " + result);
                require(algorithm.closes == (kind == 0 ? 0 : 1),
                        "returned state closed once " + kind);
                require(root.liveJavaQueries() == 0 && root.inspect().liveQueries() == 0,
                        "failed publication/operation retired " + kind);
                if (kind != 0)
                    require(root.retirementFailure().orElseThrow() == secondary &&
                                root.javaRetirementFailures() == 1,
                            "secondary cleanup diagnostic");
            }
        }
        var cancelled = new Proxy("rgn.astar");
        var canceller = new Proxy("host.cancelled");
        canceller.cancelChild = true;
        var cancellation = new IllegalStateException("cancel primary");
        cancelled.cancelError = cancellation;
        try (var root = registry(BYTES, 8, CHILDREN)) {
            root.add("host.cancelled", cancelled);
            root.add(KEY, canceller);
            var report = run(root, canceller);
            require(report.status() == Status.CALLBACK_FAILURE &&
                        report.failure().orElseThrow() == cancellation,
                    "cancel first cause");
            require(cancelled.cancels == 1 && cancelled.closes == 1 && canceller.closes == 1 &&
                        root.liveJavaQueries() == 0,
                    "cancel cleanup exactly once");
        }
        var algorithm = new Proxy("rgn.astar");
        algorithm.closeError = new IllegalStateException("close only");
        try (var root = registry(BYTES, 8, CHILDREN)) {
            root.add(KEY, algorithm);
            require(run(root, algorithm).status() == Status.READY,
                    "successful route before cleanup diagnostic");
            require(root.javaRetirementFailures() == 1 && algorithm.closes == 1 &&
                        root.liveJavaQueries() == 0,
                    "contained retirement, no retry");
        }
    }
    private static void delegation() {
        var inner = new Proxy("rgn.astar");
        var outer = new Proxy("host.inner");
        try (var root = registry(BYTES, 8, CHILDREN)) {
            root.add("host.inner", inner);
            root.add(KEY, outer);
            require(run(root, outer).status() == Status.READY, "nested real native delegation");
            require(inner.closes == 1 && outer.closes == 1 && root.liveJavaQueries() == 0,
                    "nested states retired");
        }
        for (var caps : List.of(new SearchRegistry.DelegationLimits(0, 4, 128),
                                new SearchRegistry.DelegationLimits(8, 0, 128),
                                new SearchRegistry.DelegationLimits(8, 4, 0))) {
            var algorithm = new Proxy("rgn.astar");
            try (var root = registry(BYTES, 8, caps)) {
                root.add(KEY, algorithm);
                require(run(root, algorithm).status() != Status.READY, "delegation quota refusal");
                require(root.liveJavaQueries() == 0 && root.inspect().liveQueries() == 0,
                        "refused delegation retired");
            }
        }
        var copy = new Proxy("rgn.astar");
        copy.copyCreates = true;
        try (var root = registry(BYTES, 8, CHILDREN)) {
            root.add(KEY, copy);
            require(run(root, copy).status() != Status.READY,
                    "ignored creation during copy rejected");
            require(copy.closes == 1 && root.liveJavaQueries() == 0, "copy refusal retirement");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "failures" -> failures();
        case "delegation" -> delegation();
        default -> throw new IllegalArgumentException("Unknown category");
        }
        System.out.println("JNI static factories " + category + ": passed");
    }
}
