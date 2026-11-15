// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnMergeInput;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnOvertakeInput;
import rgn.internal.ffm.RgnTrafficInput;
import rgn.internal.ffm.RgnTrafficReport;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.modes.SideSteering.Guide;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.motion.steering.modes.SideSteering.Side;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Local traffic preferences from an immutable observed population. */
public final class TrafficSteering {
    public enum Stage {
        SHIFT_TO_PASS(RgnNative.rgnTrafficShiftToPass()),
        PASS(RgnNative.rgnTrafficPass()),
        RETURN_TO_LANE(RgnNative.rgnTrafficReturnToLane()),
        MATCH_FLOW(RgnNative.rgnTrafficMatchFlow()),
        JOIN_FLOW(RgnNative.rgnTrafficJoinFlow());

        private final int wire;

        Stage(int wire) {
            this.wire = wire;
        }

        private static Stage fromWire(int wire) {
            for (var stage : values()) {
                if (stage.wire == wire) {
                    return stage;
                }
            }
            throw new IllegalStateException("Unknown native traffic stage " + wire);
        }
    }

    public record Request(Observation observed, int selfIndex, Guide guide, GuideEpoch expected,
        Revision population) {}

    public record Overtake(int slower, Side side, double cruiseSpeed, double minimumSpeedAdvantage,
        double returnGap, double minimumOffset, double clearance) {}

    /** Both opening ends are snapshot indices. The next physical phase must fit inside horizon. */
    public record Merge(int front, int rear, double minimumGap, double maximumSpeed,
        double speedTolerance, double horizon) {}

    public record Preference(Stage stage, Drive drive, Optional<PlaneCorrection> normal) {}

    public record Outcome(
        Status status, Issue issue, Optional<Preference> preference, long work, long wireBytes) {}

    private TrafficSteering() {}

    public static Outcome overtake(
        AvoidanceSnapshot snapshot, Request request, Overtake maneuver, FixedLimits limits) {
        if (snapshot instanceof NativePopulation population)
            return NativePopulationGuidance.overtake(population, request, maneuver, limits);
        return evaluate(snapshot, request, limits, (wire, handle, input, output) -> {
            var settings = RgnOvertakeInput.allocate(wire);
            RgnOvertakeInput.slower(settings, maneuver.slower());
            RgnOvertakeInput.side(settings, maneuver.side().wire());
            RgnOvertakeInput.cruiseSpeed(settings, maneuver.cruiseSpeed());
            RgnOvertakeInput.minimumSpeedAdvantage(settings, maneuver.minimumSpeedAdvantage());
            RgnOvertakeInput.returnGap(settings, maneuver.returnGap());
            RgnOvertakeInput.minimumOffset(settings, maneuver.minimumOffset());
            RgnOvertakeInput.clearance(settings, maneuver.clearance());
            return RgnNative.rgnSteeringEvaluateOvertake(handle, input, settings, output);
        });
    }

    public static Outcome merge(
        AvoidanceSnapshot snapshot, Request request, Merge maneuver, FixedLimits limits) {
        if (snapshot instanceof NativePopulation population)
            return NativePopulationGuidance.merge(population, request, maneuver, limits);
        return evaluate(snapshot, request, limits, (wire, handle, input, output) -> {
            var settings = RgnMergeInput.allocate(wire);
            RgnMergeInput.front(settings, maneuver.front());
            RgnMergeInput.rear(settings, maneuver.rear());
            RgnMergeInput.minimumGap(settings, maneuver.minimumGap());
            RgnMergeInput.maximumSpeed(settings, maneuver.maximumSpeed());
            RgnMergeInput.speedTolerance(settings, maneuver.speedTolerance());
            RgnMergeInput.horizon(settings, maneuver.horizon());
            return RgnNative.rgnSteeringEvaluateMerge(handle, input, settings, output);
        });
    }

    @FunctionalInterface
    private interface Evaluate {
        int invoke(
            SteeringWire wire, MemorySegment handle, MemorySegment input, MemorySegment output);
    }

    private static Outcome evaluate(
        AvoidanceSnapshot snapshot, Request request, FixedLimits limits, Evaluate operation) {
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // One guide, observed body, maneuver and report take O(1) encoding work and wire space.
                var input = RgnTrafficInput.allocate(wire);
                var output = RgnTrafficReport.allocate(wire);
                SteeringWire.writeFrame(RgnTrafficInput.frame(input), request.guide().frame());
                MovementWire.write(RgnTrafficInput.observed(input), request.observed());
                SteeringWire.writeEpoch(
                    RgnTrafficInput.expected(input), request.expected().steering());
                GeometryWire.write(
                    RgnTrafficInput.expectedGuide(input), request.expected().guide());
                GeometryWire.write(RgnTrafficInput.population(input), request.population());
                RgnTrafficInput.minimumOffset(input, request.guide().minimumOffset());
                RgnTrafficInput.maximumOffset(input, request.guide().maximumOffset());
                RgnTrafficInput.selfIndex(input, request.selfIndex());
                RgnTrafficInput.work(input, limits.work());
                var status = NativeStatus.decode(operation.invoke(wire, handle, input, output));
                var preference = RgnTrafficReport.hasPreference(output) == 0
                    ? Optional.<Preference>empty()
                    : Optional.of(readPreference(output));
                return new Outcome(status, SteeringWire.issue(RgnTrafficReport.issue(output)),
                    preference, RgnTrafficReport.work(output), wire.used());
            } catch (SteeringWire.Failure failure) {
                return new Outcome(failure.status, failure.issue, Optional.empty(), 0, wire.used());
            }
        }
    }

    private static Preference readPreference(MemorySegment output) {
        var decoded = SteeringWire.readVelocityDrive(RgnTrafficReport.drive(output));
        var normal = RgnTrafficReport.hasNormal(output) == 0
            ? Optional.<PlaneCorrection>empty()
            : Optional.of(SteeringWire.readPlaneCorrection(RgnTrafficReport.normal(output)));
        return new Preference(Stage.fromWire(RgnTrafficReport.stage(output)), decoded, normal);
    }
}
