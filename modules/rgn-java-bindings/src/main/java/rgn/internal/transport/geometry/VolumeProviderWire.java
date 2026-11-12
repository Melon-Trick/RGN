// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.geometry;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeProvider;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.ffm.RgnVolumeCell;
import rgn.internal.ffm.RgnVolumeHostCell;
import rgn.internal.ffm.RgnVolumeHostDefinition;
import rgn.internal.ffm.RgnVolumeHostLocate;
import rgn.internal.ffm.RgnVolumeHostRegionQuery;
import rgn.internal.ffm.RgnVolumeHostResult;
import rgn.internal.ffm.RgnVolumeHostRevision;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.search.SearchCallback;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Status;

/** Persistent FFM producer stubs; no geometry tree, navigation algorithm or second token protocol. */
public final class VolumeProviderWire {
    private final Thread owner = Thread.currentThread();
    private final VolumeProvider provider;
    private final long maximumCallbackBytes;
    private final MemorySegment epoch;
    private final HostCallbacks metadata = new HostCallbacks();
    // Fixed diagnostic roots contain no producer/arena reference. Metadata failures
    // survive resets because the native revision guard latches malformed metadata.
    private final HostCallbacks diagnostic = new HostCallbacks(null, metadata::failure);

    public VolumeProviderWire(VolumeProvider provider, long maximumCallbackBytes, Payload wire,
                              Arena lifetime) {
        this.provider = Objects.requireNonNull(provider);
        this.maximumCallbackBytes = maximumCallbackBytes;
        wire.charge(RgnRevision.sizeof());
        epoch = RgnRevision.allocate(lifetime);
    }
    public HostCallbacks diagnostic() { return diagnostic; }
    public void retired() {
        diagnostic.clearFailure();
        metadata.clearFailure();
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Volume provider belongs to another thread");
    }
    public void bind(MemorySegment definition, Arena lifetime) {
        RgnVolumeHostDefinition.revision(
            definition, RgnVolumeHostRevision.allocate(user -> revision(), lifetime));
        RgnVolumeHostDefinition.locate(
            definition, RgnVolumeHostLocate.allocate(
                            (user, token, point, out) -> invoke(token, out, (call, result) -> {
                                var reply = Objects.requireNonNull(provider.locate(
                                    GeometryWire.point(call.view(point, RgnVec3.sizeof())), call));
                                cell(result, reply);
                            }), lifetime));
        RgnVolumeHostDefinition.cell(
            definition,
            RgnVolumeHostCell.allocate(
                (user, token, id, out)
                    -> invoke(token, out,
                              (call, result)
                                  -> cell(result, Objects.requireNonNull(provider.cell(
                                                      Integer.toUnsignedLong(id), call)))),
                lifetime));
        RgnVolumeHostDefinition.classify(
            definition,
            RgnVolumeHostRegionQuery.allocate(
                (user, token, bounds, out) -> invoke(token, out, (call, result) -> {
                    var reply = Objects.requireNonNull(provider.classify(
                        GeometryWire.bounds(call.view(bounds, RgnBounds.sizeof())), call));
                    RgnVolumeHostResult.detail(result, VolumeResourceWire.detail(reply.detail()));
                    RgnVolumeHostResult.visitedCells(result, reply.visitedCells());
                    // Preserve optional presence across the C result without a presence bit.
                    // UINT32_MAX is invalid, while zero is a real FREE wire classification.
                    int region = 0;
                    if (reply.detail() == Detail.READY)
                        region = reply.region().isPresent()
                                     ? VolumeResourceWire.region(reply.region().get())
                                     : -1;
                    else if (reply.region().isPresent())
                        region = -1;
                    RgnVolumeHostResult.region(result, region);
                }), lifetime));
        RgnVolumeHostDefinition.visit(
            definition,
            RgnVolumeHostRegionQuery.allocate(
                (user, token, bounds, out) -> invoke(token, out, (call, result) -> {
                    var reply = Objects.requireNonNull(provider.visit(
                        GeometryWire.bounds(call.view(bounds, RgnBounds.sizeof())), call, call));
                    RgnVolumeHostResult.detail(result, VolumeResourceWire.detail(reply.detail()));
                    RgnVolumeHostResult.visitedCells(result, reply.visitedCells());
                }), lifetime));
    }
    private MemorySegment revision() {
        try {
            requireOwner();
            diagnostic.enterCallback();
            try {
                GeometryWire.write(epoch, Objects.requireNonNull(provider.revision()));
            } finally {
                diagnostic.leaveCallback();
            }
        } catch (Throwable failure) {
            metadata.failed(failure);
            epoch.fill((byte)0);
        }
        return epoch;
    }
    private static void cell(MemorySegment out, VolumeProvider.CellResult reply) {
        RgnVolumeHostResult.detail(out, VolumeResourceWire.detail(reply.detail()));
        RgnVolumeHostResult.visitedCells(out, reply.visitedCells());
        if (reply.cell().isPresent()) {
            RgnVolumeHostResult.hasCell(out, 1);
            VolumeResourceWire.cell(RgnVolumeHostResult.cell(out), reply.cell().get());
        }
    }
    @FunctionalInterface
    private interface Query {
        void run(Call context, MemorySegment result);
    }
    private int invoke(long token, MemorySegment output, Query query) {
        try (var context = new Call(token, maximumCallbackBytes)) {
            requireOwner();
            diagnostic.enterCallback();
            try {
                var result = context.view(output, RgnVolumeHostResult.sizeof());
                result.fill((byte)0);
                query.run(context, result);
                return context.finish(RgnNative.rgnReady());
            } finally {
                diagnostic.leaveCallback();
            }
        } catch (SearchException refusal) {
            return NativeStatus.encode(refusal.status());
        } catch (Throwable failure) {
            return diagnostic.failed(failure);
        }
    }
    private static final class Call extends SearchCallback implements VolumeProvider.Sink {
        private MemorySegment cell;
        Call(long token, long maximumBytes) { super(token, maximumBytes); }
        @Override
        public boolean offer(Cell value) {
            active();
            Objects.requireNonNull(value);
            // K offers: O(K) encoding/visited wire bytes, O(1) retained slot.
            // Native sink/provider traversal, native scratch and VM costs are separate.
            if (cell == null)
                cell = RgnVolumeCell.allocate(payload());
            else
                payload().charge(RgnVolumeCell.sizeof());
            VolumeResourceWire.cell(cell, value);
            var status = NativeStatus.decode(RgnNative.rgnVolumeHostOffer(token(), cell));
            if (status == Status.CANCELLED || status == Status.WORK_LIMIT)
                return false;
            if (status != Status.READY)
                throw new SearchException(status);
            return true;
        }
    }
}
