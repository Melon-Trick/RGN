// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.Objects;
import rgn.GroundPlanner.Plan;
import rgn.MixedRequest.Port;
import rgn.VolumeHost.Classifier;
import rgn.internal.ffm.RgnMixedHost;
import rgn.internal.ffm.RgnMixedInput;
import rgn.internal.ffm.RgnMixedPort;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnVolumeRegionInput;

/** Ground and Volume planning with one native plan and one execution owner. */
public final class MixedPlanner {
    private static final int PORT_COUNT = 2;

    private MixedPlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */
    public static MixedPlanner load(Path path) throws IOException {
        GroundPlanner.loadLibrary(path);
        return new MixedPlanner();
    }

    /** The host validates every phase in world coordinates. Only classification is Volume-local. */
    public Plan open(MixedRequest request, GroundHost host, Classifier classifier) {
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        var ground = GroundWire.geometry(request.ground());
        var volume = request.volume();
        var air = VolumeWire.inputs(volume.variants(), volume.moves());
        var limits = request.ground().limits();
        if (ground.wireBytes() + air.wireBytes() + PORT_COUNT * RgnMixedPort.sizeof() > limits.inputBytes()
            || (long) ground.moveCount() + air.moveCount() + PORT_COUNT > limits.movementChoices()) {
            throw GroundPlanner.inputLimit();
        }
        return GroundPlanner.openNative(false, (call, lifetime, callback, handle, report) -> {
            var input = RgnMixedInput.allocate(call);
            GroundWire.writeInput(RgnMixedInput.ground(input), request.ground());
            var region = RgnMixedInput.volume(input);
            GroundWire.write(RgnVolumeRegionInput.origin(region), volume.domain().origin());
            GroundWire.write(RgnVolumeRegionInput.localBounds(region), volume.domain().localBounds());
            RgnVolumeRegionInput.maximumDepth(region, volume.domain().maximumDepth());
            RgnVolumeRegionInput.temporaryBytes(region, volume.temporaryBytes());
            RgnVolumeRegionInput.retainedBytes(region, volume.retainedBytes());
            RgnVolumeRegionInput.cells(region, volume.cells());
            RgnVolumeRegionInput.sourceBytes(region, volume.sourceBytes());
            RgnVolumeRegionInput.sourceScratchBytes(region, volume.sourceScratchBytes());
            RgnVolumeRegionInput.proposalsPerState(region, volume.proposalsPerState());
            writePort(RgnMixedInput.departure(input), request.departure());
            writePort(RgnMixedInput.arrival(input), request.arrival());

            var callbacks = RgnMixedHost.allocate(call);
            RgnMixedHost.sample(callbacks, callback.sampler(host, call));
            RgnMixedHost.classify(callbacks, VolumePlanner.classifier(call, callback, classifier));
            RgnMixedHost.validate(callbacks, callback.validator(host::validate, lifetime));
            return RgnNative.rgnMixedPlan(input, ground.triangles(call), ground.triangleCount(),
                ground.moves(call), ground.moveCount(), air.variants(call), air.variantCount(),
                air.moves(call), air.moveCount(), callbacks, handle, report);
        });
    }

    private static void writePort(MemorySegment output, Port port) {
        GroundWire.write(RgnMixedPort.ground(output), port.ground());
        GroundWire.write(RgnMixedPort.volume(output), port.volume());
        GroundWire.write(RgnMixedPort.transfer(output), port.transfer());
    }
}
