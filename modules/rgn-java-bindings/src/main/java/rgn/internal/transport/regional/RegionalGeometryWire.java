// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.regional;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnMixedFrame;
import rgn.internal.ffm.RgnRegionalGroundView;
import rgn.internal.ffm.RgnRegionalNativeLoad;
import rgn.internal.ffm.RgnRegionalNativeView;
import rgn.internal.ffm.RgnRegionalVolumeView;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnVolumeRegionInput;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.navigation.regional.RegionalGeometry.Ground;
import rgn.navigation.regional.RegionalGeometry.Provider;
import rgn.navigation.regional.RegionalGeometry.Volume;
import rgn.support.Status;

public final class RegionalGeometryWire implements AutoCloseable {
    private final Provider provider;
    private final HostCallbacks callbacks;
    private Arena transfer;

    public RegionalGeometryWire(Provider provider, HostCallbacks callbacks) {
        this.provider = provider;
        this.callbacks = callbacks;
    }

    public MemorySegment stub(Arena call) {
        return RgnRegionalNativeLoad.allocate(this::load, call);
    }

    private int load(MemorySegment user, MemorySegment region, MemorySegment output, long bytes,
        long available, MemorySegment work) {
        try {
            close();
            var requested = GeometryWire.revision(region.reinterpret(RgnRevision.sizeof()));
            var result = provider.load(requested, bytes, available);
            int status = CallbackStatus.outcome(result.status(), result.work(), available, work);
            if (status != NativeStatus.encode(Status.READY)) {
                return status;
            }
            var value = result.region();
            if (!requested.equals(value.revision())) {
                return NativeStatus.encode(Status.STALE);
            }
            var wire = output.reinterpret(RgnRegionalNativeView.sizeof());
            // One arena owns the current region's arrays and short-lived upcalls.
            // Conversion is linear in the current region's declared inputs.
            transfer = Arena.ofConfined();
            status = switch (value.source()) {
                case Ground ground -> ground(wire, ground, bytes, available, result.work(), work);
                case Volume volume -> volume(wire, volume, bytes, available, result.work(), work);
            };
            if (status != NativeStatus.encode(Status.READY)) {
                return status;
            }
            GeometryWire.write(RgnRegionalNativeView.region(wire), value.revision());
            GeometryWire.write(RgnRegionalNativeView.bounds(wire), value.bounds());
            GeometryWire.write(RgnRegionalNativeView.translation(wire), value.translation());
            value.rotation().ifPresent(rotation -> {
                var frame = RgnMixedFrame.allocate(transfer);
                RgnMixedFrame.scalar(frame, rotation.scalar());
                GeometryWire.write(RgnMixedFrame.vector(frame), rotation.vector());
                RgnMixedFrame.maximumPositionError(frame, rotation.maximumPositionError());
                RgnMixedFrame.maximumVelocityError(frame, rotation.maximumVelocityError());
                RgnRegionalNativeView.frame(wire, frame);
            });
            return status;
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }

    private int ground(MemorySegment wire, Ground value, long bytes, long available, long used,
        MemorySegment work) {
        var triangles = value.mesh().triangles();
        var moves = value.moves();
        var geometry = new GroundWire.Geometry(triangles, moves, triangles.size(), moves.size());
        int anchorCount = value.anchors().size();
        if (geometry.moveCount() > value.limits().movementChoices()) {
            return NativeStatus.encode(Status.MEMORY_LIMIT);
        }
        long encodeWork = (long) geometry.triangleCount() + geometry.moveCount() + anchorCount;
        int status = charge(geometry.wireBytes() + anchorCount * RgnState.sizeof(), encodeWork,
            bytes, available, used, work);
        if (status != NativeStatus.encode(Status.READY)) {
            return status;
        }
        var config = RgnGroundInput.allocate(transfer);
        GroundWire.writeMesh(config, value.mesh());
        RgnGroundInput.edgeSpacing(config, value.edgeSpacing());
        RgnGroundInput.projectionDistance(config, value.projectionDistance());
        var limits = value.limits();
        RgnGroundInput.meshTemporaryBytes(config, limits.meshTemporaryBytes());
        RgnGroundInput.meshRetainedBytes(config, limits.meshRetainedBytes());
        RgnGroundInput.meshCells(config, limits.meshCells());
        RgnGroundInput.sourceStates(config, limits.sourceStates());
        RgnGroundInput.sourceBytes(config, limits.sourceBytes());
        RgnGroundInput.movementChoices(config, limits.movementChoices());
        var anchors =
            anchorCount == 0 ? MemorySegment.NULL : RgnState.allocateArray(anchorCount, transfer);
        int index = 0;
        for (var anchor : value.anchors()) {
            GeometryWire.write(RgnState.asSlice(anchors, index++), anchor);
        }
        MovementWire.requireSize(index, anchorCount);
        var detail = RgnRegionalGroundView.allocate(transfer);
        RgnRegionalGroundView.geometry(detail, config);
        RgnRegionalGroundView.triangles(detail, geometry.triangles(transfer));
        RgnRegionalGroundView.triangleCount(detail, geometry.triangleCount());
        RgnRegionalGroundView.moves(detail, geometry.moves(transfer));
        RgnRegionalGroundView.moveCount(detail, geometry.moveCount());
        RgnRegionalGroundView.anchors(detail, anchors);
        RgnRegionalGroundView.anchorCount(detail, anchorCount);
        RgnRegionalGroundView.sample(
            detail, GroundHostWire.sampler(value.sampler(), transfer, callbacks));
        RgnRegionalNativeView.ground(wire, detail);
        return status;
    }

    private int volume(MemorySegment wire, Volume value, long bytes, long available, long used,
        MemorySegment work) {
        var inputs = VolumeWire.inputs(value.variants(), value.moves());
        int status = charge(inputs.wireBytes(), (long) inputs.variantCount() + inputs.moveCount(),
            bytes, available, used, work);
        if (status != NativeStatus.encode(Status.READY)) {
            return status;
        }
        var detail = RgnRegionalVolumeView.allocate(transfer);
        var config = RgnRegionalVolumeView.geometry(detail);
        var domain = value.domain();
        GeometryWire.write(RgnVolumeRegionInput.origin(config), domain.origin());
        GeometryWire.write(RgnVolumeRegionInput.localBounds(config), domain.localBounds());
        RgnVolumeRegionInput.maximumDepth(config, domain.maximumDepth());
        var limits = value.limits();
        RgnVolumeRegionInput.temporaryBytes(config, limits.temporaryBytes());
        RgnVolumeRegionInput.retainedBytes(config, limits.retainedBytes());
        RgnVolumeRegionInput.cells(config, limits.cells());
        RgnVolumeRegionInput.sourceBytes(config, limits.sourceBytes());
        RgnVolumeRegionInput.sourceScratchBytes(config, limits.sourceScratchBytes());
        RgnVolumeRegionInput.proposalsPerState(config, limits.proposalsPerState());
        GeometryWire.write(RgnRegionalVolumeView.entry(detail), value.entry());
        GeometryWire.write(RgnRegionalVolumeView.exit(detail), value.exit());
        RgnRegionalVolumeView.variants(detail, inputs.variants(transfer));
        RgnRegionalVolumeView.variantCount(detail, inputs.variantCount());
        RgnRegionalVolumeView.moves(detail, inputs.moves(transfer));
        RgnRegionalVolumeView.moveCount(detail, inputs.moveCount());
        RgnRegionalVolumeView.classify(
            detail, VolumeHostWire.classifier(transfer, callbacks, value.classifier()));
        RgnRegionalNativeView.volume(wire, detail);
        return status;
    }

    private static int charge(
        long bytes, long encodeWork, long limit, long available, long used, MemorySegment work) {
        if (bytes > limit) {
            return NativeStatus.encode(Status.MEMORY_LIMIT);
        }
        if (encodeWork > available - used) {
            return NativeStatus.encode(Status.WORK_LIMIT);
        }
        return CallbackStatus.outcome(Status.READY, used + encodeWork, available, work);
    }

    @Override
    public void close() {
        if (transfer != null) {
            transfer.close();
            transfer = null;
        }
    }
}
