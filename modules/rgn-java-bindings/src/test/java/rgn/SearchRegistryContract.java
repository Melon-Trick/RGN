// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.geometry.Vec3;

/** Typed registry protocol. The extension intentionally supports only one arc to a goal. */
public final class SearchRegistryContract {
    private SearchRegistryContract() {}
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private enum Fault {
        NONE,
        CREATE,
        REPORT,
        ADVANCE,
        CANCEL,
        DESTROY,
        SHAPE,
        COPY,
        WORK,
        MEMORY,
        WIRE,
        REENTER
    }
    private static final class Source implements SearchSpace {
        long version = 1;
        int evaluations, expansions;
        boolean branching;
        public Revision revision() { return new Revision(71, version); }
        public Evaluation evaluate(long state, Context context) {
            ++evaluations;
            return new Evaluation(Availability.READY, state == 1, 0);
        }
        public Availability expand(long state, Sink sink, Context context) {
            ++expansions;
            if (state == 0 && sink.offer(new Transition(1, -17, 2, 0)) && branching)
                sink.offer(new Transition(2, 19, 1, 0));
            return Availability.READY;
        }
        public Availability exhaustion() { return Availability.READY; }
    }
    private static final class Factory implements SearchAlgorithm {
        int created, reports, advances, copies, cancelled, destroyed;
        Fault fault = Fault.NONE;
        Context escaped;
        Workspace consumer;
        PathSink output;
        MemorySegment persistent, consumerPersistent, scratch;
        Runnable onAdvance;
        final IllegalStateException error = new IllegalStateException("factory host failure");
        public State create(Input input, Context context) {
            ++created;
            escaped = context;
            persistent = context.workspace(16, 8);
            persistent.set(ValueLayout.JAVA_LONG, 0, created);
            if (fault == Fault.CREATE)
                throw error;
            return new Arc(input, persistent, fault);
        }
        private final class Arc implements State {
            private final Input input;
            private final MemorySegment buffer;
            private final Fault failure;
            private SearchQuery.Phase phase = SearchQuery.Phase.IN_PROGRESS;
            private SearchSpace.Transition edge;
            Arc(Input input, MemorySegment buffer, Fault failure) {
                this.input = input;
                this.buffer = buffer;
                this.failure = failure;
            }
            private Snapshot snapshot() {
                boolean found = phase == SearchQuery.Phase.FOUND;
                return new Snapshot(input.revision(), phase, found ? 2 : 0,
                                    failure == Fault.SHAPE ? Double.NaN
                                    : found                ? edge.cost()
                                                           : 0,
                                    found ? 2 : 1, found ? 0 : 1, 0);
            }
            public Snapshot report() {
                ++reports;
                if (failure == Fault.REPORT)
                    throw error;
                return snapshot();
            }
            public Snapshot advance(Context context, long maximum) {
                ++advances;
                escaped = context;
                require(maximum == 1 && buffer.get(ValueLayout.JAVA_LONG, 0) > 0,
                        "slice and persistent state");
                if (onAdvance != null)
                    onAdvance.run();
                if (failure == Fault.ADVANCE)
                    throw error;
                var initial = context.evaluate(input.initial());
                if (initial.status() != SearchSpace.Availability.READY || initial.goal())
                    throw new SearchException(Status.UNSUPPORTED);
                int[] count = {0};
                var expanded = context.expand(input.initial(), (value, borrowed) -> {
                    ++count[0];
                    edge = value;
                    consumer = borrowed;
                    require(borrowed.remainingWork() > 0 && borrowed.consume(1),
                            "consumer original grant");
                    consumerPersistent = borrowed.workspace(8, 8);
                    consumerPersistent.set(ValueLayout.JAVA_LONG, 0, 73);
                    scratch = borrowed.allocate(8, 8);
                    scratch.set(ValueLayout.JAVA_LONG, 0, 19);
                    if (failure == Fault.REENTER) {
                        try {
                            context.evaluate(0);
                            throw new AssertionError("outer context remained active");
                        } catch (SearchException refused) {
                            require(refused.status() == Status.INVALID, "paused source context");
                        }
                    }
                    return true;
                });
                if (expanded != SearchSpace.Availability.READY)
                    throw new SearchException(Status.UNSUPPORTED);
                if (count[0] != 1)
                    throw new SearchException(Status.UNSUPPORTED);
                var target = context.evaluate(edge.target());
                if (!target.goal() || target.status() != SearchSpace.Availability.READY)
                    throw new SearchException(Status.UNSUPPORTED);
                require(context.exhaustion() == SearchSpace.Availability.READY,
                        "source metadata view");
                require(consumerPersistent.get(ValueLayout.JAVA_LONG, 0) == 73,
                        "workspace survives consumer return");
                if (failure == Fault.WORK)
                    context.consume(Long.MAX_VALUE);
                if (failure == Fault.MEMORY) {
                    try {
                        context.workspace(1 << 24, 8);
                    } catch (SearchException refused) {
                        require(refused.status() == Status.MEMORY_LIMIT,
                                "ignored workspace refusal");
                    }
                }
                if (failure == Fault.WIRE) {
                    try {
                        for (int i = 0; i < 32; ++i)
                            context.evaluate(edge.target());
                    } catch (SearchException refused) {
                        require(refused.status() == Status.MEMORY_LIMIT,
                                "ignored visited-wire refusal");
                    }
                }
                phase = SearchQuery.Phase.FOUND;
                return snapshot();
            }
            public Status copy(Context context, PathSink sink) {
                ++copies;
                output = sink;
                require(sink.expectedSize() == 2, "bounded path sink");
                sink.offer(new SearchQuery.Step(input.initial(), OptionalLong.empty(), 0));
                if (failure != Fault.COPY)
                    sink.offer(new SearchQuery.Step(edge.target(), OptionalLong.of(edge.action()),
                                                    edge.cost()));
                return Status.READY;
            }
            public Status cancel() {
                ++cancelled;
                if (failure == Fault.CANCEL)
                    throw error;
                phase = SearchQuery.Phase.CANCELLED;
                return Status.READY;
            }
            public void close() {
                ++destroyed;
                require(buffer.get(ValueLayout.JAVA_LONG, 0) > 0,
                        "workspace alive during host retirement");
                if (failure == Fault.DESTROY)
                    throw error;
            }
        }
    }
    private static boolean jni;
    private static SearchRegistry.Build create(SearchRegistry.Limits limits) {
        var result = jni ? BoundSearchRegistry.create(limits) : SearchRegistry.create(limits);
        if (jni && result.registry().isPresent())
            require(result.registry().orElseThrow() instanceof BoundSearchRegistry,
                    "actual JNI registry");
        return result;
    }
    private static SearchRegistry.Limits limits(int live, long callback) {
        return new SearchRegistry.Limits(2, 128, 4096, 16384, callback, live);
    }
    private static SearchRegistry registry(SearchRegistry.Limits limits, Factory factory) {
        var build = create(limits);
        require(build.report().status() == Status.READY && build.registry().isPresent(),
                "registry creation");
        var registry = build.registry().orElseThrow();
        require(registry.add("host.arc", factory).status() == Status.READY, "factory registration");
        return registry;
    }
    private static SearchQuery.Request request(long output) {
        return new SearchQuery.Request("host.arc", 0, 100000,
                                       new SearchQuery.Limits(128, 256, 1 << 20), 128, output,
                                       new SearchQuery.TransportLimits(16384, 4096, 128));
    }
    private static SearchQuery open(SearchRegistry registry, Source source, long output) {
        var built = registry.open(source, request(output));
        require(built.report().status() == Status.READY && built.query().isPresent(),
                "query owner: " + built.report());
        if (built.report().callbackFailure().isPresent())
            require(built.query().orElseThrow().callbackFailure().equals(
                        built.report().callbackFailure()),
                    "creation cause is immediately available without native reentry");
        return built.query().orElseThrow();
    }
    private static SearchQuery.Report run(SearchQuery query) {
        var report = query.read();
        for (int i = 0; i < 16 && report.phase() == SearchQuery.Phase.IN_PROGRESS; ++i)
            report = query.advance(1);
        require(report.phase() != SearchQuery.Phase.IN_PROGRESS, "bounded witness finishes");
        return report;
    }
    private static void composition() {
        var factory = new Factory();
        var source = new Source();
        try (var registry = registry(limits(4, 4096), factory)) {
            SearchQuery.Copy path;
            try (var query = open(registry, source, 65536)) {
                require(run(query).phase() == SearchQuery.Phase.FOUND && query.read().cost() == 2,
                        "actual source/factory result");
                int reports = factory.reports, advances = factory.advances;
                query.read();
                query.advance(0);
                require(factory.reports == reports && factory.advances == advances,
                        "cached native report/terminal advance");
                path = query.copyPath();
                require(path.report().status() == Status.READY && path.path().size() == 2 &&
                            path.path().get(1).action().orElseThrow() == -17,
                        "typed copied result");
                require(registry.inspect().liveJavaQueries() == 1, "state slot visible");
            }
            require(path.path().get(1).cost() == 2 && factory.created == 1 &&
                        factory.reports == 1 && factory.advances == 1 && factory.copies == 1 &&
                        factory.destroyed == 1 && source.evaluations > 0 && source.expansions > 0 &&
                        registry.inspect().liveJavaQueries() == 0,
                    "complete cycle and owned path");
            var defaults = request(65536);
            var builtin = new SearchQuery.Request(
                "rgn.astar", 0, defaults.work(), defaults.limits(), defaults.maximumKeyBytes(),
                defaults.maximumOutputBytes(), defaults.transport());
            try (var query = registry.open(new Source(), builtin).query().orElseThrow()) {
                require(registry.inspect().liveJavaQueries() == 0 &&
                            run(query).phase() == SearchQuery.Phase.FOUND && factory.created == 1,
                        "integrated algorithm uses no Java state slot");
                try {
                    registry.close();
                    throw new AssertionError("integrated query lost registry retention");
                } catch (SearchException expected) {
                    require(expected.status() == Status.AUTHORITY_UNRESOLVED,
                            "native shared alias retention");
                }
            }
        }
    }
    private static void contracts() {
        for (Fault fault :
             new Fault[] {Fault.CREATE, Fault.REPORT, Fault.ADVANCE, Fault.SHAPE, Fault.REENTER}) {
            var factory = new Factory();
            factory.fault = fault;
            try (var registry = registry(limits(2, 4096), factory);
                 var query = open(registry, new Source(), 65536)) {
                var report = run(query);
                require(report.phase() == (fault == Fault.SHAPE || fault == Fault.REENTER
                                               ? SearchQuery.Phase.INVALID_SOURCE
                                               : SearchQuery.Phase.CALLBACK_FAILURE),
                        "factory refusal: " + fault + " " + report);
                require(
                    report.callbackFailure().isPresent() ==
                        (fault == Fault.CREATE || fault == Fault.REPORT || fault == Fault.ADVANCE),
                    "control refusal and VM causes are distinct");
            }
            require(factory.destroyed == (fault == Fault.CREATE ? 0 : 1),
                    "returned states destroyed exactly once");
        }
        var factory = new Factory();
        try (var registry = registry(limits(2, 4096), factory)) {
            var source = new Source();
            source.branching = true;
            try (var query = open(registry, source, 65536)) {
                require(run(query).phase() == SearchQuery.Phase.UNSUPPORTED,
                        "protocol witness explicitly refuses a general graph");
            }
            var missing = new SearchQuery.Request("missing", 0, 10000, request(65536).limits(), 128,
                                                  65536, request(65536).transport());
            int created = factory.created;
            var absent = registry.open(new Source(), missing);
            require(absent.query().isEmpty() && absent.report().status() == Status.UNSUPPORTED &&
                        factory.created == created,
                    "no fallback");
        }
    }
    private static void resources() {
        if (jni) {
            var controls = NativeRegistries.controls();
            var exact =
                create(new SearchRegistry.Limits(0, 0, 1, controls.createWireBytes(), 0, 0));
            try (var registry = exact.registry().orElseThrow()) {
                require(exact.report().wireBytes() == controls.createWireBytes() &&
                            exact.report().work() == 1 &&
                            registry.inspect().wireBytes() == controls.reportWireBytes(),
                        "registry reports actual structural records and setup work");
            }
            var refused =
                create(new SearchRegistry.Limits(0, 0, 1, controls.createWireBytes() - 1, 0, 0));
            require(refused.registry().isEmpty() &&
                        refused.report().status() == Status.MEMORY_LIMIT &&
                        refused.report().work() == 0,
                    "one byte short refuses before native setup");
        }
        var factory = new Factory();
        try (var registry = registry(limits(1, 4096), factory);
             var first = open(registry, new Source(), 65536)) {
            try (var refused = open(registry, new Source(), 65536)) {
                require(refused.read().phase() == SearchQuery.Phase.MEMORY_LIMIT &&
                            factory.created == 1,
                        "slot cap refuses before host create");
            }
            require(run(first).phase() == SearchQuery.Phase.FOUND, "existing state not evicted");
        }
        for (Fault fault : new Fault[] {Fault.WORK, Fault.MEMORY, Fault.WIRE}) {
            var f = new Factory();
            f.fault = fault;
            try (var registry = registry(limits(2, fault == Fault.WIRE ? 256 : 4096), f);
                 var query = open(registry, new Source(), 65536)) {
                require(run(query).phase() == (fault == Fault.WORK
                                                   ? SearchQuery.Phase.WORK_LIMIT
                                                   : SearchQuery.Phase.MEMORY_LIMIT),
                        "ignored factory resource refusal: " + fault);
            }
        }
        var untouched = new Factory();
        try (var registry = registry(limits(2, 0), untouched);
             var query = open(registry, new Source(), 65536)) {
            require(query.read().phase() == SearchQuery.Phase.MEMORY_LIMIT &&
                        untouched.created == 0 && registry.inspect().liveJavaQueries() == 0,
                    "pre-publication refusal releases slot");
        }
        var noWire = create(new SearchRegistry.Limits(1, 128, 1000, 0, 4096, 1));
        require(noWire.registry().isEmpty() && noWire.report().status() == Status.MEMORY_LIMIT,
                "setup wire cap");
        try (var registry = registry(limits(2, 4096), new Factory())) {
            require(registry.add("host.arc", new Factory()).status() == Status.INVALID &&
                        registry.inspect().strategies() == 1,
                    "no replacement");
            require(registry.add("host.two", new Factory()).status() == Status.READY &&
                        registry.add("host.third", new Factory()).status() == Status.MEMORY_LIMIT &&
                        registry.inspect().strategies() == 2,
                    "entry cap");
        }
    }
    private static void ownership() throws Exception {
        var factory = new Factory();
        try (var registry = registry(limits(2, 4096), factory)) {
            var query = open(registry, new Source(), 65536);
            try {
                registry.close();
                throw new AssertionError("retained registry closed");
            } catch (SearchException expected) {
                require(expected.status() == Status.AUTHORITY_UNRESOLVED, "retained close refusal");
            }
            factory.onAdvance = () -> {
                try {
                    registry.close();
                    throw new AssertionError("callback retired registry");
                } catch (SearchException expected) {
                    require(expected.status() == Status.REENTRANT, "native callback guard");
                }
                require(new Vec3(3, 4, 0).length() == 5,
                        "pure JNI values remain callable in legacy callbacks");
                var nested = SearchQuery.open(
                    new Source(),
                    new SearchQuery.Request("rgn.astar", 0, 100000,
                                            new SearchQuery.Limits(128, 256, 1 << 20), 128, 65536,
                                            new SearchQuery.TransportLimits(16384, 4096, 128)));
                try {
                    require(nested.query().isEmpty() &&
                                nested.report().status() == Status.REENTRANT,
                            "nested public JNI query must observe the enclosing legacy owner call");
                } finally {
                    nested.query().ifPresent(SearchQuery::close);
                }
            };
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    registry.inspect();
                    throw new AssertionError("foreign registry access");
                } catch (WrongThreadException expected) {
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join(5000);
            require(!thread.isAlive() && failure.get() == null, "registry confinement");
            var after = run(query);
            require(after.phase() == SearchQuery.Phase.FOUND,
                    "still usable after refusal: " + after);
            try {
                factory.escaped.evaluate(0);
                throw new AssertionError("expired algorithm context");
            } catch (IllegalStateException expected) {
            }
            try {
                factory.consumer.consume(0);
                throw new AssertionError("expired consumer context");
            } catch (IllegalStateException expected) {
            }
            try {
                factory.scratch.get(ValueLayout.JAVA_LONG, 0);
                throw new AssertionError("expired consumer scratch");
            } catch (IllegalStateException expected) {
            }
            var persistent = factory.persistent;
            var child = factory.consumerPersistent;
            require(persistent.get(ValueLayout.JAVA_LONG, 0) == 1 &&
                        child.get(ValueLayout.JAVA_LONG, 0) == 73,
                    "query workspace still alive");
            query.copyPath();
            try {
                factory.output.expectedSize();
                throw new AssertionError("expired copy sink");
            } catch (IllegalStateException expected) {
            }
            query.close();
            for (var segment : new MemorySegment[] {persistent, child}) {
                try {
                    segment.get(ValueLayout.JAVA_LONG, 0);
                    throw new AssertionError("retired workspace");
                } catch (IllegalStateException expected) {
                }
            }
            require(registry.inspect().liveJavaQueries() == 0 && factory.destroyed == 1,
                    "single retirement");
        }
        var broken = new Factory();
        broken.fault = Fault.DESTROY;
        var registry = registry(limits(2, 4096), broken);
        var query = open(registry, new Source(), 65536);
        query.close();
        require(query.callbackFailure().orElseThrow() == broken.error &&
                    registry.inspect().javaRetirementFailures() == 1 &&
                    registry.inspect().nativeRetirementFailures() == (jni ? 1 : 0) &&
                    broken.destroyed == 1,
                "retirement contained once; JNI also reports the typed failure to native code");
        var secondary = new Factory();
        secondary.fault = Fault.DESTROY;
        require(registry.add("host.retire.two", secondary).status() == Status.READY,
                "second retirement source");
        var defaults = request(65536);
        var input = new SearchQuery.Request("host.retire.two", defaults.initial(), defaults.work(),
                                            defaults.limits(), defaults.maximumKeyBytes(),
                                            defaults.maximumOutputBytes(), defaults.transport());
        var other = registry.open(new Source(), input).query().orElseThrow();
        other.close();
        require(other.callbackFailure().orElseThrow() == secondary.error &&
                    query.callbackFailure().orElseThrow() == broken.error &&
                    registry.retirementFailure().orElseThrow() == broken.error &&
                    registry.inspect().javaRetirementFailures() == 2,
                "each query keeps its own first cleanup cause; registry retains historical first");
        registry.close();
        require(registry.retirementFailure().orElseThrow() == broken.error,
                "retirement cause survives registry close");
        registry.close();
    }
    private static void publication() {
        var factory = new Factory();
        try (var registry = registry(limits(4, 4096), factory)) {
            factory.fault = Fault.ADVANCE;
            try (var failed = open(registry, new Source(), 65536)) {
                factory.fault = Fault.NONE;
                try (var healthy = open(registry, new Source(), 65536)) {
                    require(run(failed).phase() == SearchQuery.Phase.CALLBACK_FAILURE,
                            "failed first query");
                    require(run(healthy).phase() == SearchQuery.Phase.FOUND &&
                                healthy.callbackFailure().isEmpty(),
                            "separate diagnostics");
                    require(failed.callbackFailure().orElseThrow() == factory.error,
                            "first query keeps its own cause");
                }
            }
        }
        for (boolean truncated : new boolean[] {false, true}) {
            var f = new Factory();
            f.fault = truncated ? Fault.COPY : Fault.NONE;
            try (var registry = registry(limits(1, 4096), f);
                 var query = open(registry, new Source(), truncated ? 65536 : 0)) {
                require(run(query).phase() == SearchQuery.Phase.FOUND,
                        "found before output refusal");
                var copy = query.copyPath();
                require(copy.report().status() != Status.READY && copy.path().isEmpty(),
                        "no partial Java publication");
            }
        }
        for (Fault fault : new Fault[] {Fault.NONE, Fault.CANCEL}) {
            var f = new Factory();
            f.fault = fault;
            try (var registry = registry(limits(1, 4096), f);
                 var query = open(registry, new Source(), 65536)) {
                require(query.cancel().phase() == (fault == Fault.CANCEL
                                                       ? SearchQuery.Phase.CALLBACK_FAILURE
                                                       : SearchQuery.Phase.CANCELLED) &&
                            f.cancelled == 1,
                        "cancel result cached");
            }
            require(f.destroyed == 1, "cancelled state retired once");
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        jni = args.length == 3 && args[2].equals("jni");
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default -> throw new IllegalArgumentException("Unknown registry category: " + args[1]);
        }
        System.out.println("PASS public search registry " + args[1]);
    }
}
