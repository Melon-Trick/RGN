// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringPassingInput;
import rgn.internal.ffm.RgnSteeringSideGuide;
import rgn.internal.ffm.RgnSteeringSideReport;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Lateral steering preferences relative to a host-observed guide. */
public final class SideSteering {
    public enum Side {
        LEFT(RgnNative.rgnSteeringSideLeft()),
        RIGHT(RgnNative.rgnSteeringSideRight());

        private final int wire;

        Side(int wire) {
            this.wire = wire;
        }

        int wire() {
            return wire;
        }
    }

    /** Allowed signed offsets along the frame's left axis, in world units. */
    public record Guide(Frame frame, double minimumOffset, double maximumOffset) {}

    public record GuideEpoch(Epoch steering, Revision guide) {}

    /** The sampled observation must match the current body. Both bounds are conservative in the guide frame. */
    public record PassingRequest(Observation current, Observation sampled, Bounds bodyEnvelope,
        Bounds obstacleEnvelope, Epoch epoch, double minimumOffset, double clearance) {}

    public record Outcome(
        Status status, Issue issue, Optional<PlaneCorrection> normal, long work, long wireBytes) {}

    private SideSteering() {}

    public static Outcome keep(
        Guide guide, GuideEpoch expected, Side side, double offset, FixedLimits limits) {
        return resolve(guide, expected, side, limits,
            (wire, input, output)
                -> RgnNative.rgnSteeringResolveKeepSide(input, offset, limits.work(), output));
    }

    /** Size a lateral preference. The movement owner still validates the swept body. */
    public static Outcome pass(
        Guide guide, GuideEpoch expected, Side side, PassingRequest request, FixedLimits limits) {
        return resolve(guide, expected, side, limits, (wire, input, output) -> {
            var sample = RgnSteeringPassingInput.allocate(wire);
            MovementWire.write(RgnSteeringPassingInput.current(sample), request.current());
            MovementWire.write(RgnSteeringPassingInput.sampled(sample), request.sampled());
            GeometryWire.write(
                RgnSteeringPassingInput.bodyEnvelope(sample), request.bodyEnvelope());
            GeometryWire.write(
                RgnSteeringPassingInput.obstacleEnvelope(sample), request.obstacleEnvelope());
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

    private static Outcome resolve(
        Guide guide, GuideEpoch expected, Side side, FixedLimits limits, Resolve operation) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // Fixed guide, optional fixed sample and report take O(1) encoding work and wire space.
                var input = RgnSteeringSideGuide.allocate(wire);
                var output = RgnSteeringSideReport.allocate(wire);
                SteeringWire.writeFrame(RgnSteeringSideGuide.frame(input), guide.frame());
                SteeringWire.writeEpoch(RgnSteeringSideGuide.expected(input), expected.steering());
                GeometryWire.write(RgnSteeringSideGuide.expectedGuide(input), expected.guide());
                RgnSteeringSideGuide.minimumOffset(input, guide.minimumOffset());
                RgnSteeringSideGuide.maximumOffset(input, guide.maximumOffset());
                RgnSteeringSideGuide.side(input, side.wire);
                var status = NativeStatus.decode(operation.invoke(wire, input, output));
                var normal = RgnSteeringSideReport.hasNormal(output) == 0
                    ? Optional.<PlaneCorrection>empty()
                    : Optional.of(
                          SteeringWire.readPlaneCorrection(RgnSteeringSideReport.normal(output)));
                return new Outcome(status, SteeringWire.issue(RgnSteeringSideReport.issue(output)),
                    normal, RgnSteeringSideReport.work(output), wire.used());
            } catch (SteeringWire.Failure failure) {
                return new Outcome(failure.status, failure.issue, Optional.empty(), 0, wire.used());
            }
        }
    }
}
