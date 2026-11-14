// Generated from the checked native source roles; do not edit.
package rgn.internal.jni.navigation.search;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.navigation.search.SearchSpace;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.support.Revision;
final class RawCallbacks extends NativeCallback {
    private RawCallbacks() {}
    private record Context(NativeQueryContext value) implements SearchSpace.Context {
        public long remainingWork() { return value.remainingWork(); }
        public boolean consume(long credits) { return value.consume(credits); }
        public MemorySegment allocate(long bytes, long alignment) {
            return value.allocate(bytes, alignment);
        }
    }
    static Revision spaceRevision(SearchSpace source) {
        return Objects.requireNonNull(source.revision());
    }
    static SearchSpace.Availability spaceExhaustion(SearchSpace source) {
        return Objects.requireNonNull(source.exhaustion());
    }
    static Revision graphRevision(RevisableSearchGraph source) {
        return Objects.requireNonNull(source.revision());
    }
    static SearchSpace.Availability graphExhaustion(RevisableSearchGraph source) {
        return Objects.requireNonNull(source.exhaustion());
    }
    static SearchSpace.Evaluation evaluate(SearchSpace source, long state, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.evaluate(state, new Context(context)));
        }
    }
    static SearchSpace.Availability expand(SearchSpace source, long state, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.expand(
                state,
                value
                -> RawNative.offerTransition(context.token(), Objects.requireNonNull(value)),
                new Context(context)));
        }
    }
    static RevisableSearchGraph.Presence presence(RevisableSearchGraph source, long state,
                                                  long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.presence(state, new Context(context)));
        }
    }
    static RevisableSearchGraph.Bound estimate(RevisableSearchGraph source, long from, long to,
                                               long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.estimate(from, to, new Context(context)));
        }
    }
    static SearchSpace.Availability arcs(RevisableSearchGraph source, long state,
                                         RevisableSearchGraph.Adjacency direction, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(
                source.arcs(state, direction,
                            value
                            -> RawNative.offerArc(context.token(), Objects.requireNonNull(value)),
                            new Context(context)));
        }
    }
}
