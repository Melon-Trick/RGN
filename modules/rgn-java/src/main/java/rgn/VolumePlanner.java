// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.Objects;
import rgn.GroundPlanner.HostCallbacks;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.Status;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnVolumeClassify;
import rgn.internal.ffm.RgnVolumeHost;
import rgn.internal.ffm.RgnVolumeMove;
import rgn.internal.ffm.RgnVolumeVariant;

import static java.lang.foreign.ValueLayout.JAVA_INT;

/** Host-owned Volume planning using the shared plan handle and owner thread. */
public final class VolumePlanner {
    private VolumePlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */
    public static VolumePlanner load(Path path) throws IOException {
        GroundPlanner.loadLibrary(path);
        return new VolumePlanner();
    }

    public Plan open(VolumeRequest request, VolumeHost host) {
        Objects.requireNonNull(host);
        var variants = request.variants();
        var moves = request.moves();
        int variantCount = variants.size();
        int moveCount = moves.size();
        var limits = request.limits().preparation();
        long wireBytes = RgnVolumeVariant.sizeof() * variantCount + RgnVolumeMove.sizeof() * moveCount;
        if (wireBytes > limits.inputBytes() || moveCount > limits.movementChoices()) {
            throw GroundPlanner.inputLimit();
        }
        return GroundPlanner.openNative(false, (call, lifetime, callback, handle, report) -> {
            var callbacks = RgnVolumeHost.allocate(call);
            var classifier = RgnVolumeClassify.allocate(
                (user, bounds, region, available, work) ->
                    classify(host, callback, bounds, region, available, work), call);
            RgnVolumeHost.classify(callbacks, classifier);
            RgnVolumeHost.validate(callbacks, callback.validator(host::validate, lifetime));

            // O(V + M) transfer time and temporary arena bytes for variants and moves.
            // Counts and wire bytes are checked before allocation. Native retained data
            // and callback work use the separate quotas of the C transport.
            var variantData = RgnVolumeVariant.allocateArray(variantCount, call);
            int index = 0;
            for (var variant : variants) {
                VolumeWire.write(RgnVolumeVariant.asSlice(variantData, index++), variant);
            }
            requireSize(index, variantCount);
            var moveData = RgnVolumeMove.allocateArray(moveCount, call);
            index = 0;
            for (var move : moves) {
                VolumeWire.write(RgnVolumeMove.asSlice(moveData, index++), move);
            }
            requireSize(index, moveCount);
            return RgnNative.rgnVolumePlan(VolumeWire.input(call, request), variantData, variantCount,
                moveData, moveCount, callbacks, handle, report);
        });
    }

    private static int classify(VolumeHost host, HostCallbacks callback, MemorySegment bounds,
                                MemorySegment region, long available, MemorySegment work) {
        try {
            var result = host.classify(GroundWire.bounds(bounds.reinterpret(RgnBounds.sizeof())), available);
            if (result.status() == Status.READY) {
                region.reinterpret(JAVA_INT.byteSize()).set(JAVA_INT, 0, result.region().wire);
            }
            return HostCallbacks.outcome(result.status(), result.work(), available, work);
        } catch (Throwable error) {
            return callback.failed(error);
        }
    }

    private static void requireSize(int actual, int expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Volume input lists changed during open");
        }
    }
}
