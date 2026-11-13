// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.navigation.search.SearchSpace;
import rgn.navigation.source.MovementSource;
import rgn.support.Revision;

/** Typed dispatch only. Context delegates to the common borrowed JNI grant. */
public final class NativeSourceCallbacks extends NativeCallback {
    private NativeSourceCallbacks() {}
    private record Context(NativeQueryContext delegate) implements SearchSpace.Context {
        public long remainingWork() { return delegate.remainingWork(); }
        public boolean consume(long credits) { return delegate.consume(credits); }
        public MemorySegment allocate(long bytes, long alignment) {
            return delegate.allocate(bytes, alignment);
        }
    }
    private static Revision revision(MovementSource source) {
        return Objects.requireNonNull(source.revision());
    }
    private static SearchSpace.Availability exhaustion(MovementSource source) {
        return Objects.requireNonNull(source.exhaustion());
    }
    private static MovementSource.Node state(MovementSource source, long id, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.state(id, new Context(context)));
        }
    }
    private static MovementSource.Lookup describe(MovementSource source, long action, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.describe(action, new Context(context)));
        }
    }
    private static MovementSource.Presence presence(MovementSource source, long id, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.presence(id, new Context(context)));
        }
    }
    private static SearchSpace.Availability enumerate(MovementSource source, long id,
                                                      boolean incoming, long token) {
        try (var context = NativeQueryContext.open(token)) {
            MovementSource.Sink sink =
                value -> offer(context.token(), Objects.requireNonNull(value));
            return Objects.requireNonNull(incoming ? source.incoming(id, sink, new Context(context))
                                                   : source.expand(id, sink, new Context(context)));
        }
    }
    private static native boolean offer(long token, MovementSource.Transition value);
}
