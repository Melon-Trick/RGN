// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.lang.foreign.MemorySegment;
import java.util.Optional;
import java.util.function.Function;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringCorridorSection;
import rgn.internal.ffm.RgnSteeringLaneSection;
import rgn.internal.ffm.RgnSteeringSectionQuery;
import rgn.internal.ffm.RgnSteeringSectionReport;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.steering.TargetWire;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.SideSteering.Guide;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.support.Revision;

/** Steering preferences from one host-defined section at an observed phase boundary. */
public final class SectionSteering {
    public record Lane(Guide guide, double length) {}

    /** The target is chosen by the host, for example inside an overlap with the next section. */
    public record Corridor(Bounds bounds, Vec3 target, Epoch epoch, Revision revision) {}

    public record Request(GuideEpoch expected, Vec3 position, double lookAhead) {}

    /** Compose the dated target with the returned linear strategy and optional normal. */
    public record
        Preference(Target target, String linearAlgorithm, Optional<PlaneCorrection> normal) {}

    private SectionSteering() {}

    public static Outcome<Preference> follow(Lane lane, Request request, FixedLimits limits) {
        return resolve(
            request, limits, wire -> writeLane(wire, lane), RgnNative::rgnSteeringFollowLane);
    }

    public static Outcome<Preference> center(Lane lane, Request request, FixedLimits limits) {
        return resolve(
            request, limits, wire -> writeLane(wire, lane), RgnNative::rgnSteeringCenterLane);
    }

    /** The movement owner verifies the swept body and keeps the prior section protected during a handoff. */
    public static Outcome<Preference> follow(
        Corridor corridor, Request request, FixedLimits limits) {
        return resolve(request, limits, wire -> {
            var input = RgnSteeringCorridorSection.allocate(wire);
            GeometryWire.write(RgnSteeringCorridorSection.bounds(input), corridor.bounds());
            GeometryWire.write(RgnSteeringCorridorSection.target(input), corridor.target());
            SteeringWire.writeEpoch(RgnSteeringCorridorSection.epoch(input), corridor.epoch());
            GeometryWire.write(RgnSteeringCorridorSection.revision(input), corridor.revision());
            return input;
        }, RgnNative::rgnSteeringFollowCorridor);
    }

    private static MemorySegment writeLane(SteeringWire wire, Lane lane) {
        var input = RgnSteeringLaneSection.allocate(wire);
        var guide = lane.guide();
        SteeringWire.writeFrame(RgnSteeringLaneSection.frame(input), guide.frame());
        RgnSteeringLaneSection.minimumOffset(input, guide.minimumOffset());
        RgnSteeringLaneSection.maximumOffset(input, guide.maximumOffset());
        RgnSteeringLaneSection.length(input, lane.length());
        return input;
    }

    @FunctionalInterface
    private interface Resolve {
        int invoke(MemorySegment section, MemorySegment query, MemorySegment output);
    }

    private static Outcome<Preference> resolve(Request request, FixedLimits limits,
        Function<SteeringWire, MemorySegment> encode, Resolve operation) {
        return TargetWire.resolve(limits.maximumWireBytes(), wire -> {
            // A single section, query and report take O(1) encoding work and wire space.
            var section = encode.apply(wire);
            var query = RgnSteeringSectionQuery.allocate(wire);
            var output = RgnSteeringSectionReport.allocate(wire);
            SteeringWire.writeEpoch(
                RgnSteeringSectionQuery.expected(query), request.expected().steering());
            GeometryWire.write(
                RgnSteeringSectionQuery.expectedGuide(query), request.expected().guide());
            GeometryWire.write(RgnSteeringSectionQuery.position(query), request.position());
            RgnSteeringSectionQuery.lookAhead(query, request.lookAhead());
            RgnSteeringSectionQuery.work(query, limits.work());
            var status = operation.invoke(section, query, output);
            return TargetWire.outcome(
                status, RgnSteeringSectionReport.diagnostics(output), wire, () -> {
                    var normal = RgnSteeringSectionReport.hasNormal(output) == 0
                        ? Optional.<PlaneCorrection>empty()
                        : Optional.of(SteeringWire.readPlaneCorrection(
                              RgnSteeringSectionReport.normal(output)));
                    return new Preference(
                        TargetWire.readTarget(RgnSteeringSectionReport.target(output)),
                        SteeringWire.readBuiltinKey(RgnSteeringSectionReport.linear(output)),
                        normal);
                });
        });
    }
}
