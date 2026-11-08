// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.charset.StandardCharsets;
import java.util.Optional;
import rgn.GroundExecution.Observation;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.Steering.Epoch;
import rgn.Steering.Frame;
import rgn.Steering.Issue;
import rgn.Steering.PlaneCorrection;
import rgn.SteeringTargets.FixedLimits;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringPassingInput;
import rgn.internal.ffm.RgnSteeringPlaneCorrection;
import rgn.internal.ffm.RgnSteeringSideGuide;
import rgn.internal.ffm.RgnSteeringSideReport;

/** Lateral steering preferences relative to a host-observed guide. */
public final class SideSteering {
    public enum Side {
        LEFT(RgnNative.rgnSteeringSideLeft()),
        RIGHT(RgnNative.rgnSteeringSideRight());

        private final int wire;

        Side(int wire) {
            this.wire = wire;
        }
    }

    /** Allowed signed offsets along the frame's left axis, in world units. */
    public record Guide(Frame frame, double minimumOffset, double maximumOffset) {}

    public record GuideEpoch(Epoch steering, Revision guide) {}

    /** The sampled observation must match the current body. Both bounds are conservative in the guide frame. */
    public record PassingRequest(Observation current, Observation sampled, Bounds bodyEnvelope, Bounds obstacleEnvelope,
                                 Epoch epoch, double minimumOffset, double clearance) {}

    public record Outcome(Status status, Issue issue, Optional<PlaneCorrection> normal, long work, long wireBytes) {}

    private SideSteering() {}

    public static Outcome keep(Guide guide, GuideEpoch expected, Side side, double offset, FixedLimits limits) {
        return resolve(guide, expected, side, limits,
            (wire, input, output) -> RgnNative.rgnSteeringResolveKeepSide(input, offset, limits.work(), output));
    }

    /** Size a lateral preference. The movement owner still validates the swept body. */
    public static Outcome pass(Guide guide, GuideEpoch expected, Side side, PassingRequest request, FixedLimits limits) {
        return resolve(guide, expected, side, limits, (wire, input, output) -> {
            var sample = RgnSteeringPassingInput.allocate(wire);
            ExecutionWire.write(RgnSteeringPassingInput.current(sample), request.current());
            ExecutionWire.write(RgnSteeringPassingInput.sampled(sample), request.sampled());
            GroundWire.write(RgnSteeringPassingInput.bodyEnvelope(sample), request.bodyEnvelope());
            GroundWire.write(RgnSteeringPassingInput.obstacleEnvelope(sample), request.obstacleEnvelope());
            SteeringWire.writeEpoch(RgnSteeringPassingInput.epoch(sample), request.epoch());
            RgnSteeringPassingInput.minimumOffset(sample, request.minimumOffset());
            RgnSteeringPassingInput.clearance(sample, request.clearance());
            return RgnNative.rgnSteeringResolvePassingSide(input, sample, limits.work(), output);
        });
    }

    @FunctionalInterface
    private interface Resolve {
        int invoke(SteeringWire wire, MemorySegment input, MemorySegment output);
    }

    private static Outcome resolve(Guide guide, GuideEpoch expected, Side side, FixedLimits limits, Resolve operation) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // Fixed guide, optional fixed sample and report take O(1) encoding work and wire space.
                var input = RgnSteeringSideGuide.allocate(wire);
                var output = RgnSteeringSideReport.allocate(wire);
                SteeringWire.writeFrame(RgnSteeringSideGuide.frame(input), guide.frame());
                SteeringWire.writeEpoch(RgnSteeringSideGuide.expected(input), expected.steering());
                GroundWire.write(RgnSteeringSideGuide.expectedGuide(input), expected.guide());
                RgnSteeringSideGuide.minimumOffset(input, guide.minimumOffset());
                RgnSteeringSideGuide.maximumOffset(input, guide.maximumOffset());
                RgnSteeringSideGuide.side(input, side.wire);
                var status = Status.fromWire(operation.invoke(wire, input, output));
                var normal = RgnSteeringSideReport.hasNormal(output) == 0 ? Optional.<PlaneCorrection>empty()
                    : Optional.of(readNormal(RgnSteeringSideReport.normal(output)));
                return new Outcome(status, Issue.fromWire(RgnSteeringSideReport.issue(output)), normal,
                    RgnSteeringSideReport.work(output), wire.used());
            } catch (SteeringWire.Failure failure) {
                return new Outcome(failure.status, failure.issue, Optional.empty(), 0, wire.used());
            }
        }
    }

    private static PlaneCorrection readNormal(MemorySegment input) {
        var key = RgnSteeringPlaneCorrection.strategy(input);
        // Copy the fixed native builtin key so the correction is an ordinary Java value.
        var bytes = RgnSteeringKey.data(key).reinterpret(RgnSteeringKey.bytes(key)).toArray(ValueLayout.JAVA_BYTE);
        return new PlaneCorrection(new String(bytes, StandardCharsets.UTF_8),
            GroundWire.point(RgnSteeringPlaneCorrection.origin(input)),
            GroundWire.point(RgnSteeringPlaneCorrection.normal(input)),
            RgnSteeringPlaneCorrection.signedDistance(input), SteeringWire.readEpoch(RgnSteeringPlaneCorrection.epoch(input)));
    }
}
