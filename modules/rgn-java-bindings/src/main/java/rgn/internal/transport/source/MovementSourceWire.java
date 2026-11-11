// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.source;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import java.util.function.Consumer;
import rgn.internal.ffm.RgnGraphPresence;
import rgn.internal.ffm.RgnHostMovementRequest;
import rgn.internal.ffm.RgnMovementLookup;
import rgn.internal.ffm.RgnMovementNodeResult;
import rgn.internal.ffm.RgnMovementSourceCallbacks;
import rgn.internal.ffm.RgnMovementSourceDescribe;
import rgn.internal.ffm.RgnMovementSourceExpand;
import rgn.internal.ffm.RgnMovementSourceState;
import rgn.internal.ffm.RgnMovementTransition;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSearchExhaustion;
import rgn.internal.ffm.RgnSearchPresence;
import rgn.internal.ffm.RgnSearchRevision;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.search.SearchCallback;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.source.MovementSource;
import rgn.support.Status;

/** Borrowed descriptors; stubs and revision storage use the context's sole lifetime arena. */
public final class MovementSourceWire {
    private final Thread owner = Thread.currentThread();
    private final MovementSource source;
    private final HostCallbacks callbacks;
    private final Consumer<Throwable> persistentFailure;
    private final long maximumCallbackBytes;
    private final MemorySegment epoch, binding;
    public MovementSourceWire(MovementSource source, Arena lifetime, Payload wire,
                              HostCallbacks callbacks, Consumer<Throwable> persistentFailure,
                              MovementSource.Limits limits) {
        this.source = source;
        this.callbacks = callbacks;
        this.persistentFailure = persistentFailure;
        maximumCallbackBytes = limits.maximumCallbackBytes();
        wire.charge(RgnRevision.sizeof());
        epoch = RgnRevision.allocate(lifetime);
        binding = RgnMovementSourceCallbacks.allocate(wire);
        RgnMovementSourceCallbacks.revision(
            binding, RgnSearchRevision.allocate(user -> revision(), lifetime));
        RgnMovementSourceCallbacks.state(
            binding, RgnMovementSourceState.allocate(
                         (user, token, state, out) -> state(token, state, out), lifetime));
        RgnMovementSourceCallbacks.expand(
            binding, RgnMovementSourceExpand.allocate(
                         (user, token, state, out) -> expand(token, state, out, false), lifetime));
        RgnMovementSourceCallbacks.describe(
            binding, RgnMovementSourceDescribe.allocate(
                         (user, token, action, out) -> describe(token, action, out), lifetime));
        RgnMovementSourceCallbacks.presence(
            binding, RgnGraphPresence.allocate(
                         (user, token, state, out) -> presence(token, state, out), lifetime));
        RgnMovementSourceCallbacks.incoming(
            binding, RgnMovementSourceExpand.allocate(
                         (user, token, state, out) -> expand(token, state, out, true), lifetime));
        RgnMovementSourceCallbacks.exhaustion(
            binding, RgnSearchExhaustion.allocate(user -> exhaustion(), lifetime));
    }
    public MemorySegment binding() { return binding; }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Movement source belongs to another thread");
    }
    private MemorySegment revision() {
        try {
            requireOwner();
            GeometryWire.write(epoch, Objects.requireNonNull(source.revision()));
        } catch (Throwable error) {
            // C latches invalid revision metadata and stops upcalling it. Preserve the
            // first cause independently of per-query transient error resets.
            persistentFailure.accept(error);
            callbacks.failed(error);
            epoch.fill((byte)0);
        }
        return epoch;
    }
    private int exhaustion() {
        try {
            requireOwner();
            return SearchWire.availability(Objects.requireNonNull(source.exhaustion()));
        } catch (Throwable error) {
            callbacks.failed(error);
            return RgnNative.rgnSearchSourceCallbackFailure();
        }
    }
    private int state(long token, long id, MemorySegment pointer) {
        try (var context = new PhysicalCallback(token, maximumCallbackBytes)) {
            requireOwner();
            var out = context.view(pointer, RgnMovementNodeResult.sizeof());
            var result = Objects.requireNonNull(source.state(id, context));
            RgnMovementNodeResult.status(out, SearchWire.availability(result.status()));
            RgnMovementNodeResult.hasState(out, result.state().isPresent() ? 1 : 0);
            if (result.state().isPresent())
                GeometryWire.write(RgnMovementNodeResult.state(out), result.state().orElseThrow());
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refused) {
            return NativeStatus.encode(refused.status());
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }
    private int describe(long token, long action, MemorySegment pointer) {
        try (var context = new PhysicalCallback(token, maximumCallbackBytes)) {
            requireOwner();
            var out = context.view(pointer, RgnMovementLookup.sizeof());
            var result = Objects.requireNonNull(source.describe(action, context));
            RgnMovementLookup.status(out, SearchWire.availability(result.status()));
            RgnMovementLookup.hasTransition(out, result.transition().isPresent() ? 1 : 0);
            if (result.transition().isPresent())
                write(RgnMovementLookup.transition(out), result.transition().orElseThrow());
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refused) {
            return NativeStatus.encode(refused.status());
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }
    private int presence(long token, long id, MemorySegment pointer) {
        try (var context = new PhysicalCallback(token, maximumCallbackBytes)) {
            requireOwner();
            var out = context.view(pointer, RgnSearchPresence.sizeof());
            var result = Objects.requireNonNull(source.presence(id, context));
            RgnSearchPresence.status(out, SearchWire.availability(result.status()));
            RgnSearchPresence.present(out, result.present() ? 1 : 0);
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refused) {
            return NativeStatus.encode(refused.status());
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }
    private int expand(long token, long id, MemorySegment pointer, boolean incoming) {
        try (var context = new PhysicalCallback(token, maximumCallbackBytes)) {
            requireOwner();
            var out = context.view(pointer, ValueLayout.JAVA_INT.byteSize());
            var result = Objects.requireNonNull(incoming ? source.incoming(id, context, context)
                                                         : source.expand(id, context, context));
            out.set(ValueLayout.JAVA_INT, 0, SearchWire.availability(result));
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refused) {
            return NativeStatus.encode(refused.status());
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }
    private static void write(MemorySegment out, MovementSource.Transition value) {
        RgnMovementTransition.from(out, value.from());
        RgnMovementTransition.target(out, value.target());
        RgnMovementTransition.action(out, value.action());
        RgnMovementTransition.model(out, value.model());
        var request = RgnMovementTransition.request(out);
        GeometryWire.write(RgnHostMovementRequest.initial(request), value.request().initial());
        GeometryWire.write(RgnHostMovementRequest.terminal(request), value.request().terminal());
        RgnHostMovementRequest.body(request, value.request().body());
        RgnHostMovementRequest.duration(request, value.request().duration());
    }
    private static final class PhysicalCallback
        extends SearchCallback implements MovementSource.Sink {
        private MemorySegment transition;
        PhysicalCallback(long token, long maximumBytes) { super(token, maximumBytes); }
        @Override
        public boolean offer(MovementSource.Transition value) {
            active();
            Objects.requireNonNull(value);
            // E offers: O(E) encoding/visited bytes, O(1) reusable transport slot.
            // Native pins, search/validation, callback objects and host work are separate.
            if (transition == null)
                transition = RgnMovementTransition.allocate(payload());
            else
                payload().charge(RgnMovementTransition.sizeof());
            write(transition, value);
            var status = NativeStatus.decode(RgnNative.rgnMovementSourceEmit(token(), transition));
            if (status == Status.REFUSED || status == Status.WORK_LIMIT)
                return false;
            if (status != Status.READY)
                throw new SearchException(status);
            return true;
        }
    }
}
