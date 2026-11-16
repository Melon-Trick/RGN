// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationCompositionReport;
import rgn.internal.ffm.RgnNavigationContextReport;
import rgn.internal.ffm.RgnNavigationRegistries;
import rgn.internal.ffm.RgnNavigationSectionReport;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSearchAdvanceAlgorithm;
import rgn.internal.ffm.RgnSearchAlgorithmDefinition;
import rgn.internal.ffm.RgnSearchCancelAlgorithm;
import rgn.internal.ffm.RgnSearchCopyAlgorithm;
import rgn.internal.ffm.RgnSearchCreateAlgorithm;
import rgn.internal.ffm.RgnSearchDestroyAlgorithm;
import rgn.internal.ffm.RgnSearchEvaluate;
import rgn.internal.ffm.RgnSearchEvaluation;
import rgn.internal.ffm.RgnSearchExhaustion;
import rgn.internal.ffm.RgnSearchExpand;
import rgn.internal.ffm.RgnSearchFactoryInput;
import rgn.internal.ffm.RgnSearchKey;
import rgn.internal.ffm.RgnSearchLimits;
import rgn.internal.ffm.RgnSearchOpenInput;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.ffm.RgnSearchRegistryInput;
import rgn.internal.ffm.RgnSearchRegistryReport;
import rgn.internal.ffm.RgnSearchReport;
import rgn.internal.ffm.RgnSearchRevision;
import rgn.internal.ffm.RgnSearchSpace;
import rgn.internal.ffm.RgnSearchStatistics;
import rgn.internal.ffm.RgnSearchTransition;
import rgn.internal.ffm.RgnSearchTransitionConsumer;
import rgn.internal.transport.FfmLibrary;

/** Generated ABI protocol only. The public facade/physical chains are separate lots. */
public final class SearchFfmContract {
    private SearchFfmContract() {}
    private static void require(boolean value, String reason) {
        if (!value) throw new AssertionError(reason);
    }
    @FunctionalInterface
    private interface Callback { int call() throws Throwable; }
    private static class Callbacks {
        Throwable failure;
        int contain(Callback callback) {
            try { return callback.call(); }
            catch (Throwable error) { failure = error; return RgnNative.rgnCallbackFailure(); }
        }
    }
    private enum Fault { NONE, MALFORMED, THROW, WORK, MEMORY, REENTER }
    private static void revision(MemorySegment out, long version) {
        RgnRevision.identity(out, 71);
        RgnRevision.revision(out, version);
    }
    private static MemorySegment key(Arena arena, String value) {
        var out = RgnSearchKey.allocate(arena);
        var bytes = arena.allocateFrom(value);
        RgnSearchKey.data(out, bytes);
        RgnSearchKey.bytes(out, bytes.byteSize() - 1);
        return out;
    }
    private static final class Source extends Callbacks implements AutoCloseable {
        final Arena arena = Arena.ofConfined();
        final MemorySegment wire = RgnSearchSpace.allocate(arena);
        final MemorySegment epoch = RgnRevision.allocate(arena);
        long token;
        int evaluations, expansions;
        int exhaustion = RgnNative.rgnSearchSourceReady();
        boolean oneArc, empty, missing;
        Fault fault = Fault.NONE;
        Source() {
            revision(epoch, 1);
            // Struct-by-value return must follow the generated platform ABI.
            RgnSearchSpace.revision(wire, RgnSearchRevision.allocate(user -> epoch, arena));
            RgnSearchSpace.exhaustion(wire, RgnSearchExhaustion.allocate(user -> exhaustion, arena));
            RgnSearchSpace.evaluate(wire, RgnSearchEvaluate.allocate((user, context, state, output) ->
                contain(() -> {
                    ++evaluations;
                    token = context;
                    var out = output.reinterpret(RgnSearchEvaluation.sizeof());
                    require(RgnNative.rgnSearchQueryDestroy(MemorySegment.NULL) == RgnNative.rgnReentrant(),
                        "source callback remains guarded");
                    if (fault == Fault.THROW) throw new IllegalStateException("source evaluation");
                    if (fault == Fault.WORK) RgnNative.rgnSearchConsume(context, Long.MAX_VALUE);
                    if (fault == Fault.MEMORY) {
                        try (var local = Arena.ofConfined()) {
                            RgnNative.rgnSearchScratchAllocate(context, Long.MAX_VALUE, 8,
                                local.allocate(ValueLayout.ADDRESS));
                        }
                    }
                    RgnSearchEvaluation.status(out, missing ? RgnNative.rgnSearchSourceMissingData()
                                                           : RgnNative.rgnSearchSourceReady());
                    RgnSearchEvaluation.goal(out, fault == Fault.MALFORMED ? 2 : state == 1 ? 1 : 0);
                    RgnSearchEvaluation.heuristic(out, missing ? Double.NaN : 0);
                    return RgnNative.rgnReady();
                }), arena));
            RgnSearchSpace.expand(wire, RgnSearchExpand.allocate((user, context, state, output) ->
                contain(() -> {
                    ++expansions;
                    token = context;
                    try (var local = Arena.ofConfined()) {
                        var edge = RgnSearchTransition.allocate(local);
                        if (!empty && state == 0) {
                            if (emit(edge, context, 1, -17, oneArc ? 2 : 5) && !oneArc)
                                emit(edge, context, 2, 102, 1);
                        } else if (!empty && !oneArc && state == 2) {
                            emit(edge, context, 1, 201, 1);
                        }
                        output.reinterpret(4).set(ValueLayout.JAVA_INT, 0, RgnNative.rgnSearchSourceReady());
                        return RgnNative.rgnReady();
                    }
                }), arena));
        }
        private static boolean emit(MemorySegment edge, long context, long target, long action, double cost) {
            RgnSearchTransition.target(edge, target);
            RgnSearchTransition.action(edge, action);
            RgnSearchTransition.cost(edge, cost);
            RgnSearchTransition.priority(edge, 4);
            return RgnNative.rgnSearchEmit(context, edge) == RgnNative.rgnReady();
        }
        public void close() { arena.close(); }
    }
    private static final class Query implements AutoCloseable {
        final Arena arena = Arena.ofConfined();
        final MemorySegment report = RgnSearchReport.allocate(arena);
        final MemorySegment handle;
        final int opened;
        Query(Source source, String strategy, Factory factory, long work, long states, long queued,
              long memory, long outputBytes) {
            var input = RgnSearchOpenInput.allocate(arena);
            RgnSearchOpenInput.strategy(input, key(arena, strategy));
            RgnSearchOpenInput.source(input, source.wire);
            RgnSearchOpenInput.work(input, work);
            var limits = RgnSearchOpenInput.limits(input);
            RgnSearchLimits.maximumStates(limits, states);
            RgnSearchLimits.maximumQueuedEntries(limits, queued);
            RgnSearchLimits.maximumBytes(limits, memory);
            RgnSearchOpenInput.maximumKeyBytes(input, 128);
            RgnSearchOpenInput.maximumOutputBytes(input, outputBytes);
            var address = arena.allocate(ValueLayout.ADDRESS);
            opened = factory == null ? RgnNative.rgnSearchOpen(input, address, report)
                : RgnNative.rgnSearchOpenWithRegistry(factory.handle, input, address, report);
            handle = address.get(ValueLayout.ADDRESS, 0);
        }
        Query(Source source, String strategy, Factory factory) {
            this(source, strategy, factory, 100000, 64, 256, 1 << 20, 1 << 16);
        }
        int run() {
            require(opened == RgnNative.rgnReady() && handle.address() != 0, "query owner published");
            int status = RgnNative.rgnPlanning();
            for (int slice = 0; slice < 128 && status == RgnNative.rgnPlanning(); ++slice)
                status = RgnNative.rgnSearchQueryAdvance(handle, 1, report);
            require(status != RgnNative.rgnPlanning(), "bounded fixture finishes");
            return status;
        }
        long work() { return RgnSearchStatistics.work(RgnSearchReport.statistics(report)); }
        int copy(MemorySegment output, long capacity, MemorySegment count) {
            return RgnNative.rgnSearchQueryCopyPath(handle, output, capacity, count, report);
        }
        public void close() {
            if (handle.address() != 0)
                require(RgnNative.rgnSearchQueryDestroy(handle) == RgnNative.rgnReady(), "destroy before stubs");
            arena.close();
        }
    }
    /** Protocol witness for exactly one non-goal root, one goal successor, no search algorithm. */
    private static final class Factory extends Callbacks implements AutoCloseable {
        final Arena arena = Arena.ofConfined();
        final MemorySegment handle, report = RgnSearchRegistryReport.allocate(arena);
        int created, advanced, copied, cancelled, destroyed, edges;
        long token, consumerToken;
        boolean throwCreate, badCopy;
        Fault fault = Fault.NONE;
        Factory() {
            var input = RgnSearchRegistryInput.allocate(arena);
            RgnSearchRegistryInput.maximumStrategies(input, 2);
            RgnSearchRegistryInput.maximumKeyBytes(input, 128);
            RgnSearchRegistryInput.work(input, 4096);
            var address = arena.allocate(ValueLayout.ADDRESS);
            require(RgnNative.rgnSearchRegistryCreate(input, address, report) == RgnNative.rgnReady(), "registry owner");
            handle = address.get(ValueLayout.ADDRESS, 0);
            var definition = RgnSearchAlgorithmDefinition.allocate(arena);
            RgnSearchAlgorithmDefinition.create(definition, RgnSearchCreateAlgorithm.allocate(
                (user, context, inputPointer, statePointer, outputPointer) -> contain(() -> {
                    ++created;
                    token = context;
                    var inputView = inputPointer.reinterpret(RgnSearchFactoryInput.sizeof());
                    var out = outputPointer.reinterpret(RgnSearchReport.sizeof());
                    try (var local = Arena.ofConfined()) {
                        var storage = local.allocate(ValueLayout.ADDRESS);
                        int result = RgnNative.rgnSearchWorkspaceAllocate(context, 64, 8, storage);
                        if (result != RgnNative.rgnReady()) return result;
                        var state = storage.get(ValueLayout.ADDRESS, 0).reinterpret(64);
                        state.fill((byte)0);
                        state.set(ValueLayout.JAVA_LONG, 8, RgnSearchFactoryInput.initial(inputView));
                        var epoch = RgnSearchFactoryInput.revision(inputView);
                        state.set(ValueLayout.JAVA_LONG, 40, RgnRevision.identity(epoch));
                        state.set(ValueLayout.JAVA_LONG, 48, RgnRevision.revision(epoch));
                        statePointer.reinterpret(ValueLayout.ADDRESS.byteSize()).set(ValueLayout.ADDRESS, 0, state);
                        if (throwCreate) throw new IllegalStateException("create after partial publication");
                        snapshot(out, state);
                        return RgnNative.rgnReady();
                    }
                }), arena));
            RgnSearchAlgorithmDefinition.advance(definition, RgnSearchAdvanceAlgorithm.allocate(
                (pointer, context, maximum, outputPointer) -> contain(() -> {
                    ++advanced;
                    token = context;
                    var state = pointer.reinterpret(64);
                    require(maximum == 1 && RgnNative.rgnSearchRegistryDestroy(handle) == RgnNative.rgnReentrant(),
                        "slice and enclosing registry guard");
                    if (fault == Fault.THROW) throw new IllegalStateException("advance callback");
                    try (var local = Arena.ofConfined()) {
                        var evaluation = RgnSearchEvaluation.allocate(local);
                        int result = RgnNative.rgnSearchSourceEvaluate(context, state.get(ValueLayout.JAVA_LONG, 8), evaluation);
                        if (result != RgnNative.rgnReady()) return result;
                        if (RgnSearchEvaluation.goal(evaluation) != 0) return RgnNative.rgnUnsupported();
                        var sourceStatus = local.allocate(ValueLayout.JAVA_INT);
                        edges = 0;
                        var consumer = RgnSearchTransitionConsumer.allocate((user, borrowed, edgePointer) -> contain(() -> {
                            consumerToken = borrowed;
                            ++edges;
                            if (fault == Fault.REENTER)
                                require(RgnNative.rgnSearchSourceEvaluate(borrowed, 0, evaluation) == RgnNative.rgnInvalid(),
                                    "consumer cannot recursively enter source");
                            if (edges > 1) return RgnNative.rgnUnsupported();
                            var edge = edgePointer.reinterpret(RgnSearchTransition.sizeof());
                            state.set(ValueLayout.JAVA_LONG, 16, RgnSearchTransition.target(edge));
                            state.set(ValueLayout.JAVA_LONG, 24, RgnSearchTransition.action(edge));
                            state.set(ValueLayout.JAVA_DOUBLE, 32, RgnSearchTransition.cost(edge));
                            return RgnNative.rgnSearchConsume(borrowed, 1);
                        }), local);
                        result = RgnNative.rgnSearchSourceExpand(context, state.get(ValueLayout.JAVA_LONG, 8),
                            consumer, MemorySegment.NULL, sourceStatus);
                        if (result != RgnNative.rgnReady()) return result;
                        if (edges != 1) return RgnNative.rgnUnsupported();
                        result = RgnNative.rgnSearchSourceEvaluate(context, state.get(ValueLayout.JAVA_LONG, 16), evaluation);
                        if (result != RgnNative.rgnReady()) return result;
                        if (RgnSearchEvaluation.goal(evaluation) != 1) return RgnNative.rgnUnsupported();
                        require(RgnNative.rgnSearchSourceExhaustion(context, sourceStatus) == RgnNative.rgnReady(),
                            "native exhaustion view");
                        var remaining = local.allocate(ValueLayout.JAVA_LONG);
                        require(RgnNative.rgnSearchRemaining(context, remaining) == RgnNative.rgnReady(), "live credits");
                        if (fault == Fault.WORK) RgnNative.rgnSearchConsume(context, Long.MAX_VALUE);
                        var allocation = local.allocate(ValueLayout.ADDRESS);
                        result = RgnNative.rgnSearchScratchAllocate(context, fault == Fault.MEMORY ? Long.MAX_VALUE : 16, 8, allocation);
                        if (fault != Fault.MEMORY) {
                            require(result == RgnNative.rgnReady(), "bounded native scratch");
                            allocation.get(ValueLayout.ADDRESS, 0).reinterpret(16).set(ValueLayout.JAVA_LONG, 0, 73);
                        }
                        state.set(ValueLayout.JAVA_LONG, 0, RgnNative.rgnSearchFound());
                        var output = outputPointer.reinterpret(RgnSearchReport.sizeof());
                        snapshot(output, state);
                        if (fault == Fault.MALFORMED) RgnSearchReport.reserved(output, 1);
                        return RgnNative.rgnReady();
                    }
                }), arena));
            RgnSearchAlgorithmDefinition.copy(definition, RgnSearchCopyAlgorithm.allocate((pointer, context, output, count) ->
                contain(() -> {
                    ++copied;
                    token = context;
                    require(count == 2, "one-arc path size");
                    var state = pointer.reinterpret(64);
                    var path = output.reinterpret(2 * RgnSearchPathStep.sizeof());
                    var root = RgnSearchPathStep.asSlice(path, 0);
                    var goal = RgnSearchPathStep.asSlice(path, 1);
                    RgnSearchPathStep.state(root, state.get(ValueLayout.JAVA_LONG, 8));
                    RgnSearchPathStep.state(goal, state.get(ValueLayout.JAVA_LONG, 16));
                    RgnSearchPathStep.action(goal, state.get(ValueLayout.JAVA_LONG, 24));
                    RgnSearchPathStep.hasAction(goal, 1);
                    RgnSearchPathStep.cost(goal, badCopy ? Double.NaN : state.get(ValueLayout.JAVA_DOUBLE, 32));
                    return RgnNative.rgnReady();
                }), arena));
            RgnSearchAlgorithmDefinition.cancel(definition, RgnSearchCancelAlgorithm.allocate(pointer -> contain(() -> {
                ++cancelled;
                pointer.reinterpret(64).set(ValueLayout.JAVA_LONG, 0, RgnNative.rgnSearchCancelled());
                return RgnNative.rgnReady();
            }), arena));
            RgnSearchAlgorithmDefinition.destroy(definition, RgnSearchDestroyAlgorithm.allocate(pointer -> {
                contain(() -> {
                    ++destroyed;
                    require(pointer.address() != 0 && RgnNative.rgnSearchRegistryDestroy(handle) == RgnNative.rgnReentrant(),
                        "destroy before workspace release, still guarded");
                    return RgnNative.rgnReady();
                });
            }, arena));
            require(RgnNative.rgnSearchRegistryAdd(handle, key(arena, "host.arc"), definition, report) == RgnNative.rgnReady(),
                "stateful callbacks registered through generated layouts");
        }
        private static void snapshot(MemorySegment output, MemorySegment state) {
            var epoch = RgnSearchReport.revision(output);
            RgnRevision.identity(epoch, state.get(ValueLayout.JAVA_LONG, 40));
            RgnRevision.revision(epoch, state.get(ValueLayout.JAVA_LONG, 48));
            int status = (int)state.get(ValueLayout.JAVA_LONG, 0);
            RgnSearchReport.status(output, status);
            RgnSearchReport.pathSize(output, status == RgnNative.rgnSearchFound() ? 2 : 0);
            RgnSearchReport.cost(output, status == RgnNative.rgnSearchFound() ? state.get(ValueLayout.JAVA_DOUBLE, 32) : 0);
            var stats = RgnSearchReport.statistics(output);
            RgnSearchStatistics.states(stats, status == RgnNative.rgnSearchFound() ? 2 : 1);
            RgnSearchStatistics.queued(stats, status == RgnNative.rgnSearchInProgress() ? 1 : 0);
        }
        public void close() {
            require(RgnNative.rgnSearchRegistryDestroy(handle) == RgnNative.rgnReady(), "registry retired before arenas");
            arena.close();
        }
    }

    private static void search() {
        for (String key : new String[]{"rgn.astar", "rgn.dijkstra"}) {
            try (var source = new Source(); var query = new Query(source, key, null)) {
                require(query.run() == RgnNative.rgnReady() && RgnSearchReport.pathSize(query.report) == 3
                    && RgnSearchReport.cost(query.report) == 2, "native multi-edge optimum through Java source");
                var path = RgnSearchPathStep.allocateArray(3, query.arena);
                var count = query.arena.allocate(ValueLayout.JAVA_LONG);
                require(query.copy(path, 3, count) == RgnNative.rgnReady() && count.get(ValueLayout.JAVA_LONG, 0) == 3,
                    "native bounded path copy");
                require(RgnSearchPathStep.state(RgnSearchPathStep.asSlice(path, 1)) == 2
                    && RgnSearchPathStep.action(RgnSearchPathStep.asSlice(path, 2)) == 201, "scoped IDs/actions preserved");
                require(source.failure == null && source.evaluations > 0 && source.expansions > 0, "source really called");
            }
            for (boolean partial : new boolean[]{false, true}) {
                try (var source = new Source()) {
                    source.empty = true;
                    source.exhaustion = partial ? RgnNative.rgnSearchSourceMissingData() : RgnNative.rgnSearchSourceReady();
                    try (var query = new Query(source, key, null)) {
                        require(query.run() == (partial ? RgnNative.rgnMissingData() : RgnNative.rgnNoPath()),
                            "only complete exhaustion proves noPath");
                    }
                }
            }
        }
        try (var source = new Source(); var registry = new Factory()) {
            source.oneArc = true;
            try (var query = new Query(source, "host.arc", registry)) {
                int result = query.run();
                if (registry.failure != null) throw new AssertionError("factory callback", registry.failure);
                if (source.failure != null) throw new AssertionError("source callback", source.failure);
                require(result == RgnNative.rgnReady() && RgnSearchReport.cost(query.report) == 2,
                    "extension result: status=" + result + " search=" + RgnSearchReport.status(query.report));
                int callbacks = registry.advanced;
                require(RgnNative.rgnSearchQueryRead(query.handle, query.report) == RgnNative.rgnReady()
                    && registry.advanced == callbacks, "report reads native cache");
                var path = RgnSearchPathStep.allocateArray(2, query.arena);
                require(query.copy(path, 2, query.arena.allocate(ValueLayout.JAVA_LONG)) == RgnNative.rgnReady()
                    && RgnSearchPathStep.action(RgnSearchPathStep.asSlice(path, 1)) == -17, "uint64 action bits");
            }
            require(registry.created == 1 && registry.advanced == 1 && registry.copied == 1 && registry.destroyed == 1
                && registry.failure == null && source.failure == null, "full generated factory cycle");
        }
    }
    private static void contextSelectionRefused(Arena arena, MemorySegment registries, int expected) {
        var address = arena.allocate(ValueLayout.ADDRESS);
        var report = RgnNavigationContextReport.allocate(arena);
        for (int domain = 0; domain < 3; ++domain) {
            address.set(ValueLayout.ADDRESS, 0, MemorySegment.ofAddress(1));
            RgnNavigationContextReport.work(report, 99);
            RgnNavigationContextReport.status(report, RgnNative.rgnReady());
            int status = switch (domain) {
            case 0 -> RgnNative.rgnNavigationContextGroundWithRegistries(registries,
                MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL, 0, MemorySegment.NULL,
                MemorySegment.NULL, MemorySegment.NULL, address, report);
            case 1 -> RgnNative.rgnNavigationContextVolumeWithRegistries(registries,
                MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL, 0, MemorySegment.NULL,
                MemorySegment.NULL, MemorySegment.NULL, address, report);
            default -> RgnNative.rgnNavigationContextCompositionWithRegistries(registries,
                MemorySegment.NULL, MemorySegment.NULL, address, report);
            };
            require(status == expected && address.get(ValueLayout.ADDRESS, 0).address() == 0 &&
                RgnNavigationContextReport.status(report) == expected &&
                RgnNavigationContextReport.work(report) == 0,
                "context selection refused without publication or work for domain " + domain);
        }
    }
    private static void contracts() {
        try (var arena = Arena.ofConfined()) {
            contextSelectionRefused(arena, MemorySegment.NULL, RgnNative.rgnInvalid());
            var address = arena.allocate(ValueLayout.ADDRESS);
            require(RgnNative.rgnNavigationProfileAssembleWithSearchKeys(MemorySegment.NULL,
                MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL, address,
                RgnNavigationCompositionReport.allocate(arena)) == RgnNative.rgnInvalid(),
                "generated profile layer key entry is linked");
            require(RgnNative.rgnNavigationProfileResolveSectionsWithSearchKey(
                        MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL,
                        MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL, address,
                        RgnNavigationSectionReport.allocate(arena)) == RgnNative.rgnInvalid(),
                    "generated request key entry is linked");
        }
        for (Fault fault : new Fault[]{Fault.MALFORMED, Fault.THROW}) {
            try (var source = new Source()) {
                source.fault = fault;
                try (var query = new Query(source, "rgn.astar", null)) {
                    require(query.run() == (fault == Fault.THROW ? RgnNative.rgnCallbackFailure() : RgnNative.rgnInvalid()),
                        "malformed source and contained VM failure");
                }
                require((source.failure != null) == (fault == Fault.THROW), "VM cause remains inspectable");
            }
            try (var source = new Source(); var registry = new Factory()) {
                source.oneArc = true;
                registry.fault = fault;
                try (var query = new Query(source, "host.arc", registry)) {
                    require(query.run() == (fault == Fault.THROW ? RgnNative.rgnCallbackFailure() : RgnNative.rgnInvalid()),
                        "malformed factory and contained VM failure");
                }
                require((registry.failure != null) == (fault == Fault.THROW), "factory cause survives query destroy");
            }
        }
        try (var source = new Source()) {
            source.missing = true;
            try (var query = new Query(source, "rgn.astar", null)) {
                require(query.run() == RgnNative.rgnMissingData(), "non-ready evaluation retains inapplicable NaN payload");
            }
        }
        try (var source = new Source(); var registry = new Factory(); var query = new Query(source, "host.arc", registry)) {
            require(query.run() == RgnNative.rgnUnsupported(), "one-arc witness refuses a general graph");
        }
        try (var source = new Source(); var registry = new Factory()) {
            source.oneArc = true;
            registry.fault = Fault.REENTER;
            try (var query = new Query(source, "host.arc", registry)) {
                require(query.run() == RgnNative.rgnInvalid() && registry.failure == null,
                    "ignored recursive source refusal invalidates the factory result");
            }
        }
        try (var source = new Source(); var query = new Query(source, "absent", null)) {
            require(query.opened == RgnNative.rgnUnsupported() && query.handle.address() == 0, "unknown key has no fallback");
        }
    }
    private static void resources() {
        for (Fault fault : new Fault[]{Fault.WORK, Fault.MEMORY}) {
            try (var source = new Source()) {
                source.fault = fault;
                try (var query = new Query(source, "rgn.astar", null)) {
                    require(query.run() == (fault == Fault.WORK ? RgnNative.rgnWorkLimit() : RgnNative.rgnMemoryLimit()),
                        "ignored source resource refusal is latched");
                }
            }
            try (var source = new Source(); var registry = new Factory()) {
                source.oneArc = true;
                registry.fault = fault;
                try (var query = new Query(source, "host.arc", registry)) {
                    require(query.run() == (fault == Fault.WORK ? RgnNative.rgnWorkLimit() : RgnNative.rgnMemoryLimit()),
                        "ignored factory resource refusal is latched");
                }
            }
        }
        for (int limit = 0; limit < 3; ++limit) {
            try (var source = new Source(); var query = new Query(source, "rgn.astar", null, 100000,
                limit == 0 ? 1 : 64, limit == 1 ? 1 : 256, limit == 2 ? 1 : 1 << 20, 65536)) {
                query.run();
                require(RgnSearchReport.status(query.report) == (limit == 0 ? RgnNative.rgnSearchStateLimit()
                    : limit == 1 ? RgnNative.rgnSearchFrontierLimit() : RgnNative.rgnSearchMemoryLimit()),
                    "state, frontier and byte limits stay distinct");
            }
        }
    }
    private static void ownership() throws Exception {
        try (var source = new Source(); var registry = new Factory()) {
            source.oneArc = true;
            try (var first = new Query(source, "host.arc", registry); var second = new Query(source, "host.arc", registry)) {
                require(RgnNative.rgnSearchRegistryDestroy(registry.handle) == RgnNative.rgnAuthorityUnresolved(),
                    "retained registry refuses close");
                var failure = new AtomicReference<Throwable>();
                var thread = new Thread(() -> {
                    try (var local = Arena.ofConfined()) {
                        var report = RgnSearchReport.allocate(local);
                        RgnSearchReport.pathSize(report, 999);
                        int calls = source.evaluations;
                        require(RgnNative.rgnSearchQueryAdvance(first.handle, 1, report) == RgnNative.rgnWrongThread()
                            && RgnSearchReport.pathSize(report) == 999 && source.evaluations == calls,
                            "wrong thread refuses before output/callback");
                        var registries = RgnNavigationRegistries.allocate(local);
                        RgnNavigationRegistries.search(registries, registry.handle);
                        contextSelectionRefused(local, registries, RgnNative.rgnWrongThread());
                    } catch (Throwable error) { failure.set(error); }
                });
                thread.start();
                thread.join();
                if (failure.get() != null) throw new AssertionError("foreign thread", failure.get());
                require(first.run() == RgnNative.rgnReady() && second.run() == RgnNative.rgnReady(), "isolated states");
                var out = first.arena.allocate(ValueLayout.JAVA_LONG);
                out.set(ValueLayout.JAVA_LONG, 0, 999);
                require(RgnNative.rgnSearchRemaining(registry.token, out) == RgnNative.rgnStale()
                    && out.get(ValueLayout.JAVA_LONG, 0) == 999, "algorithm token expired with no output write");
                require(RgnNative.rgnSearchConsume(registry.consumerToken, 0) == RgnNative.rgnStale(), "consumer token expired");
                require(RgnNative.rgnSearchConsume(source.token, 0) == RgnNative.rgnStale(), "source token expired");
            }
            require(registry.destroyed == 2, "two persistent states retired exactly once");
            registry.throwCreate = true;
            try (var failed = new Query(source, "host.arc", registry)) {
                require(failed.opened == RgnNative.rgnReady() && RgnSearchReport.status(failed.report) == RgnNative.rgnSearchCallbackFailure(),
                    "owner published with terminal create refusal");
            }
            require(registry.destroyed == 3 && registry.failure instanceof IllegalStateException, "partial userdata cleanup");
            registry.throwCreate = false;
            registry.failure = null;
            try (var cancelled = new Query(source, "host.arc", registry)) {
                require(RgnNative.rgnSearchQueryCancel(cancelled.handle, cancelled.report) == RgnNative.rgnReady()
                    && RgnSearchReport.status(cancelled.report) == RgnNative.rgnSearchCancelled(), "cancel callback");
                require(cancelled.run() == RgnNative.rgnCancelled() && registry.cancelled == 1, "terminal cancellation");
            }
            require(registry.destroyed == 4 && registry.failure == null, "no leaked state after cancellation");
        }
        try (var source = new Source(); var query = new Query(source, "rgn.dijkstra", null)) {
            require(RgnNative.rgnSearchQueryAdvance(query.handle, 1, query.report) == RgnNative.rgnPlanning(), "first slice");
            revision(source.epoch, 2);
            require(query.run() == RgnNative.rgnStale(), "revision fence across advances");
        }
    }
    private static void publication() {
        long exact;
        try (var source = new Source(); var query = new Query(source, "rgn.astar", null)) {
            require(query.run() == RgnNative.rgnReady(), "publication result");
            exact = query.work();
            var path = RgnSearchPathStep.allocateArray(3, query.arena);
            path.fill((byte)0x5a);
            var original = path.toArray(ValueLayout.JAVA_BYTE);
            var count = query.arena.allocate(ValueLayout.JAVA_LONG);
            require(query.copy(path, 2, count) == RgnNative.rgnRefused() && count.get(ValueLayout.JAVA_LONG, 0) == 3
                && query.work() == exact && Arrays.equals(original, path.toArray(ValueLayout.JAVA_BYTE)),
                "small output preserves all bytes and copy credits");
        }
        for (boolean noWork : new boolean[]{false, true}) {
            try (var source = new Source(); var query = new Query(source, "rgn.astar", null,
                noWork ? exact : 100000, 64, 256, 1 << 20, noWork ? 65536 : 0)) {
                require(query.run() == RgnNative.rgnReady(), "result before copy refusal");
                var path = RgnSearchPathStep.allocateArray(3, query.arena);
                path.fill((byte)0x5a);
                var original = path.toArray(ValueLayout.JAVA_BYTE);
                require(query.copy(path, 3, query.arena.allocate(ValueLayout.JAVA_LONG))
                    == (noWork ? RgnNative.rgnWorkLimit() : RgnNative.rgnMemoryLimit())
                    && Arrays.equals(original, path.toArray(ValueLayout.JAVA_BYTE)), "atomic budget/staging refusal");
            }
        }
        try (var source = new Source(); var registry = new Factory()) {
            source.oneArc = true;
            registry.badCopy = true;
            try (var query = new Query(source, "host.arc", registry)) {
                require(query.run() == RgnNative.rgnReady(), "found before malformed copy");
                var path = RgnSearchPathStep.allocateArray(2, query.arena);
                path.fill((byte)0x5a);
                var original = path.toArray(ValueLayout.JAVA_BYTE);
                require(query.copy(path, 2, query.arena.allocate(ValueLayout.JAVA_LONG)) != RgnNative.rgnReady()
                    && Arrays.equals(original, path.toArray(ValueLayout.JAVA_BYTE)), "malformed factory copy remains atomic");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        FfmLibrary.load(Path.of(args[0]));
        switch (args[1]) {
            case "search" -> search();
            case "contracts" -> contracts();
            case "resources" -> resources();
            case "ownership" -> ownership();
            case "publication" -> publication();
            default -> throw new IllegalArgumentException("Unknown search FFM category: " + args[1]);
        }
        System.out.println("PASS search FFM " + args[1]);
    }
}
