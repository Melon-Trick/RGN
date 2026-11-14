// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;
import java.util.List;
import java.util.Optional;
import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.search.SearchSpace;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.support.Status;
/** Real native raw queries. Not an admission/execution authority; public facade cutover remains open. */
public final class NativeRawQuery extends NativeOwner {
    public record StaticBuild(RawValues.StaticReport report, Optional<NativeRawQuery> query) {}
    public record
        IncrementalBuild(RawValues.IncrementalReport report, Optional<NativeRawQuery> query) {}
    public record
        StaticCopy(RawValues.StaticReport report, long requiredSteps, List<SearchQuery.Step> path) {
        public StaticCopy { path = List.copyOf(path); }
    }
    public record IncrementalCopy(RawValues.IncrementalReport report, long requiredSteps,
                                  List<SearchQuery.Step> path) {
        public IncrementalCopy { path = List.copyOf(path); }
    }
    public record
        Mutation(Status status, IncrementalQuery.Disposition disposition, SearchQuery.Phase problem,
                 long work, RawValues.IncrementalReport current) {}
    private boolean disposed;
    private Throwable closedFailure;
    private final FactoryLifecycle lifecycle;
    private NativeRawQuery(long handle, FactoryLifecycle lifecycle) {
        super(handle);
        this.lifecycle = lifecycle;
    }
    public static RawValues.Controls controls() { return RawNative.controls(); }
    public static boolean ownerCallActive() { return RawNative.ownerCallActive(); }
    public static StaticBuild openStatic(SearchSpace source, String key, long initial,
                                         SearchQuery.Limits limits, RawValues.Limits transport) {
        return RawNative.openStatic(
            null, Objects.requireNonNull(source), Objects.requireNonNull(key), initial,
            Objects.requireNonNull(limits), Objects.requireNonNull(transport));
    }

    public static StaticBuild openStatic(NativeRegistries registries, SearchSpace source,
                                         String key, long initial, SearchQuery.Limits limits,
                                         RawValues.Limits transport) {
        return RawNative.openStatic(Objects.requireNonNull(registries),
                                    Objects.requireNonNull(source), Objects.requireNonNull(key),
                                    initial, Objects.requireNonNull(limits),
                                    Objects.requireNonNull(transport));
    }
    public static IncrementalBuild openIncremental(RevisableSearchGraph graph, String key,
                                                   IncrementalQuery.Request request,
                                                   IncrementalQuery.Limits limits,
                                                   RawValues.Limits transport) {
        return RawNative.openIncremental(
            null, Objects.requireNonNull(graph), Objects.requireNonNull(key),
            Objects.requireNonNull(request), Objects.requireNonNull(limits),
            Objects.requireNonNull(transport));
    }
    public static IncrementalBuild openIncremental(NativeRegistries registries,
                                                   RevisableSearchGraph graph, String key,
                                                   IncrementalQuery.Request request,
                                                   IncrementalQuery.Limits limits,
                                                   RawValues.Limits transport) {
        return RawNative.openIncremental(
            Objects.requireNonNull(registries), Objects.requireNonNull(graph),
            Objects.requireNonNull(key), Objects.requireNonNull(request),
            Objects.requireNonNull(limits), Objects.requireNonNull(transport));
    }
    private RawValues.StaticReport stat(RawValues.Operation op, long maximum) {
        long h = enter();
        try {
            return RawNative.staticQuery(h, op, maximum);
        } finally {
            leave();
        }
    }
    private RawValues.IncrementalReport inc(RawValues.Operation op, long maximum) {
        long h = enter();
        try {
            return RawNative.incrementalQuery(h, op, maximum);
        } finally {
            leave();
        }
    }
    public RawValues.StaticReport readStatic() { return stat(RawValues.Operation.READ, 0); }
    public RawValues.StaticReport advanceStatic(long maximum) {
        return stat(RawValues.Operation.ADVANCE, maximum);
    }
    public RawValues.StaticReport cancelStatic() { return stat(RawValues.Operation.CANCEL, 0); }
    public RawValues.IncrementalReport readIncremental() {
        return inc(RawValues.Operation.READ, 0);
    }
    public RawValues.IncrementalReport advanceIncremental(long maximum) {
        return inc(RawValues.Operation.ADVANCE, maximum);
    }
    public RawValues.IncrementalReport cancelIncremental() {
        return inc(RawValues.Operation.CANCEL, 0);
    }
    public StaticCopy copyStatic() {
        long h = enter();
        try {
            return RawNative.copyStatic(h);
        } finally {
            leave();
        }
    }
    public IncrementalCopy copyIncremental() {
        long h = enter();
        try {
            return RawNative.copyIncremental(h);
        } finally {
            leave();
        }
    }
    private Mutation mutate(IncrementalAlgorithm.Operation op, RevisableSearchGraph graph,
                            NativeChanges changes, IncrementalQuery.Request request, long work) {
        Objects.requireNonNull(request);
        long h = enter();
        try {
            return RawNative.mutate(h, op, graph, changes, request, work);
        } finally {
            leave();
        }
    }
    public Mutation update(RevisableSearchGraph graph, NativeChanges changes,
                           IncrementalQuery.Request request, long work) {
        return mutate(IncrementalAlgorithm.Operation.UPDATE, Objects.requireNonNull(graph),
                      Objects.requireNonNull(changes), request, work);
    }
    public Mutation reanchor(IncrementalQuery.Request request, long work) {
        return mutate(IncrementalAlgorithm.Operation.REANCHOR, null, null, request, work);
    }
    public Mutation refresh(IncrementalQuery.Request request, long work) {
        return mutate(IncrementalAlgorithm.Operation.REFRESH, null, null, request, work);
    }
    public Optional<Throwable> callbackFailure() {
        if (disposed)
            return Optional.ofNullable(closedFailure);
        long h = enter();
        try {
            return RawNative.failure(h);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        if (closedFailure == null)
            closedFailure = RawNative.failure(handle).orElse(null);
        if (lifecycle != null)
            lifecycle.beginRetirementCapture();
        try {
            RawNative.destroy(handle);
            disposed = true;
        } finally {
            // O(1) reference capture only after retirement. No Optional or other
            // fallible allocation after C++ has freed the peer: NativeOwner must
            // consume the handle exactly once even when host close failed.
            if (lifecycle != null) {
                var error = lifecycle.endRetirementCapture();
                if (closedFailure == null)
                    closedFailure = error;
            }
        }
    }
    Throwable closedFailureValue() { return closedFailure; }
}
