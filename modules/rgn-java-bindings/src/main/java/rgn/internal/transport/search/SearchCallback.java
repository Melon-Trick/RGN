// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchTransition;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Synchronous native context, with one arena and reusable slots per callback, not per edge. */
public class SearchCallback implements SearchSpace.Context, SearchSpace.Sink, AutoCloseable {
    private final Thread owner = Thread.currentThread();
    private final Arena arena;
    private final SearchWire.Payload wire;
    private final long token;
    private final MemorySegment remaining, allocation;
    private MemorySegment transition;
    private final boolean borrowed;
    private Arena scratch;
    private boolean closed, paused;
    protected SearchCallback(long token, long maximumBytes) {
        this.token = token;
        arena = Arena.ofConfined();
        borrowed = false;
        wire = new SearchWire.Payload(arena, maximumBytes);
        try {
            remaining = wire.allocate(ValueLayout.JAVA_LONG);
            allocation = wire.allocate(ValueLayout.ADDRESS);
        } catch (Throwable error) {
            arena.close();
            throw error;
        }
    }
    SearchCallback(SearchCallback parent, long token) {
        this.token = token;
        arena = parent.arena;
        wire = parent.wire;
        remaining = parent.remaining;
        allocation = parent.allocation;
        borrowed = true;
        wire.charge(ValueLayout.JAVA_LONG.byteSize() + ValueLayout.ADDRESS.byteSize());
    }
    protected final void active() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Search callback belongs to another thread");
        if (closed || !arena.scope().isAlive())
            throw new IllegalStateException("Search callback has ended");
        if (paused) {
            wire.refuse(Status.INVALID);
            throw new SearchException(Status.INVALID);
        }
    }
    protected final long token() { return token; }
    protected final MemorySegment allocationSlot() { return allocation; }
    protected final SearchWire.Payload payload() { return wire; }
    protected final void pause() {
        active();
        paused = true;
    }
    protected final void resume() { paused = false; }
    public final MemorySegment view(MemorySegment pointer, long bytes) {
        active();
        wire.charge(bytes);
        return pointer.reinterpret(bytes, arena, null);
    }
    public final int finish(int status) {
        return wire.failure() == null ? status : NativeStatus.encode(wire.failure());
    }
    @Override
    public long remainingWork() {
        active();
        var status = NativeStatus.decode(RgnNative.rgnSearchRemaining(token, remaining));
        if (status != Status.READY)
            throw new SearchException(status);
        return remaining.get(ValueLayout.JAVA_LONG, 0);
    }
    @Override
    public boolean consume(long credits) {
        active();
        if (credits < 0)
            throw new IllegalArgumentException("Negative credits");
        var status = NativeStatus.decode(RgnNative.rgnSearchConsume(token, credits));
        if (status != Status.READY && status != Status.WORK_LIMIT)
            throw new SearchException(status);
        return status == Status.READY;
    }
    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        active();
        if (bytes <= 0 || alignment <= 0 || (alignment & (alignment - 1)) != 0)
            throw new IllegalArgumentException("Invalid scratch size/alignment");
        var status = NativeStatus.decode(
            RgnNative.rgnSearchScratchAllocate(token, bytes, alignment, allocation));
        if (status != Status.READY)
            throw new SearchException(status);
        if (borrowed && scratch == null)
            scratch = Arena.ofConfined();
        return allocation.get(ValueLayout.ADDRESS, 0)
            .reinterpret(bytes, borrowed ? scratch : arena, null);
    }
    @Override
    public boolean offer(SearchSpace.Transition value) {
        active();
        Objects.requireNonNull(value);
        // D offers: O(D) encode/visited bytes, O(1) retained transport slots.
        // Native search/sink work and host allocations are excluded here.
        if (transition == null)
            transition = RgnSearchTransition.allocate(wire);
        else
            wire.charge(RgnSearchTransition.sizeof());
        RgnSearchTransition.target(transition, value.target());
        RgnSearchTransition.action(transition, value.action());
        RgnSearchTransition.cost(transition, value.cost());
        RgnSearchTransition.priority(transition, value.priority());
        var status = NativeStatus.decode(RgnNative.rgnSearchEmit(token, transition));
        if (status == Status.REFUSED || status == Status.WORK_LIMIT)
            return false;
        if (status != Status.READY)
            throw new SearchException(status);
        return true;
    }
    @Override
    public void close() {
        if (closed)
            return;
        closed = true;
        if (borrowed) {
            if (scratch != null)
                scratch.close();
        } else
            arena.close();
    }
}
