// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.Objects;
import rgn.GroundPlanner.Plan;
import rgn.MixedRequest.Frame;
import rgn.MixedRequest.Port;
import rgn.VolumeHost.Classifier;
import rgn.internal.ffm.RgnMixedHost;
import rgn.internal.ffm.RgnMixedFrame;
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
        return openMixed(request, host, classifier, null, null);
    }

    /** Rotate Volume-local axes into the world frame while preserving the region's origin. */
    public Plan open(MixedRequest request, GroundHost host, Classifier classifier, Frame frame) {
        return openMixed(request, host, classifier, Objects.requireNonNull(frame), null);
    }

    public Plan openWithSmoothing(MixedRequest request, GroundHost host, Classifier classifier,
                                  PlanSmoothing.Settings smoothing) {
        return openMixed(request, host, classifier, null, Objects.requireNonNull(smoothing));
    }

    public Plan openWithSmoothing(MixedRequest request, GroundHost host, Classifier classifier, Frame frame,
                                  PlanSmoothing.Settings smoothing) {
        return openMixed(request, host, classifier, Objects.requireNonNull(frame), Objects.requireNonNull(smoothing));
    }

    private Plan openMixed(MixedRequest request, GroundHost host, Classifier classifier, Frame frame,
                           PlanSmoothing.Settings smoothing) {
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        var ground = GroundWire.geometry(request.ground());
        var volume = request.volume();
        var air = VolumeWire.inputs(volume.variants(), volume.moves());
        var limits = request.ground().limits();
        long frameBytes = frame == null ? 0 : RgnMixedFrame.sizeof();
        if (ground.wireBytes() + air.wireBytes() + PORT_COUNT * RgnMixedPort.sizeof() + frameBytes > limits.inputBytes()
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
            var triangles = ground.triangles(call);
            var groundMoves = ground.moves(call);
            var variants = air.variants(call);
            var volumeMoves = air.moves(call);
            var orientation = MemorySegment.NULL;
            if (frame != null) {
                orientation = RgnMixedFrame.allocate(call);
                RgnMixedFrame.scalar(orientation, frame.scalar());
                GroundWire.write(RgnMixedFrame.vector(orientation), frame.vector());
                RgnMixedFrame.maximumPositionError(orientation, frame.maximumPositionError());
                RgnMixedFrame.maximumVelocityError(orientation, frame.maximumVelocityError());
            }
            if (smoothing != null) {
                return RgnNative.rgnMixedPlanWithSmoothing(input, orientation, triangles, ground.triangleCount(), groundMoves,
                    ground.moveCount(), variants, air.variantCount(), volumeMoves, air.moveCount(), callbacks,
                    PlanSmoothing.write(call, smoothing), handle, report);
            }
            if (frame == null) {
                return RgnNative.rgnMixedPlan(input, triangles, ground.triangleCount(), groundMoves,
                    ground.moveCount(), variants, air.variantCount(), volumeMoves, air.moveCount(), callbacks, handle, report);
            }
            return RgnNative.rgnMixedPlanInFrame(input, orientation, triangles, ground.triangleCount(), groundMoves,
                ground.moveCount(), variants, air.variantCount(), volumeMoves, air.moveCount(), callbacks, handle, report);
        });
    }

    private static void writePort(MemorySegment output, Port port) {
        GroundWire.write(RgnMixedPort.ground(output), port.ground());
        GroundWire.write(RgnMixedPort.volume(output), port.volume());
        GroundWire.write(RgnMixedPort.transfer(output), port.transfer());
    }
}
