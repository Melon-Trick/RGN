// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.lang.foreign.Arena;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnQueueInput;
import rgn.internal.ffm.RgnQueueReport;
import rgn.internal.ffm.RgnQueueSettings;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Longitudinal steering preference for a host-published local queue. */
public final class QueueSteering {
    /** Snapshot indices for the host order at rank and rank - 1. The head ignores the latter. */
    public record
        Link(Revision order, Revision population, int count, int selfIndex, int predecessorIndex) {}

    public record Settings(double minimumGap, double timeHeadway, double responseTime,
        double maximumSpeed, double brakingDeceleration) {}

    public record Request(Observation observed, int rank, Revision expectedOrder, Epoch epoch,
        Vec3 forward, Settings settings) {}

    /** Apply the velocity and terminal speed limit together at this epoch. */
    public record Preference(
        long predecessor, double gap, Vec3 velocity, double terminalSpeedLimit, Epoch epoch) {}

    public record Outcome(
        Status status, Issue issue, Optional<Preference> preference, long work, long wireBytes) {}

    private QueueSteering() {}

    /** READY with an empty preference means the head keeps its own guidance. */
    public static Outcome evaluate(
        AvoidanceSnapshot snapshot, Link link, Request request, FixedLimits limits) {
        if (snapshot instanceof NativePopulation population)
            return NativePopulationGuidance.queue(population, link, request, limits);
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // One fixed request and report take O(1) encoding work and
                // wire bytes. The queue and the borrowed snapshot stay with the host.
                var input = RgnQueueInput.allocate(wire);
                var output = RgnQueueReport.allocate(wire);
                MovementWire.write(RgnQueueInput.observed(input), request.observed());
                SteeringWire.writeEpoch(RgnQueueInput.epoch(input), request.epoch());
                GeometryWire.write(RgnQueueInput.order(input), link.order());
                GeometryWire.write(RgnQueueInput.expectedOrder(input), request.expectedOrder());
                GeometryWire.write(RgnQueueInput.population(input), link.population());
                GeometryWire.write(RgnQueueInput.forward(input), request.forward());
                RgnQueueInput.rank(input, request.rank());
                RgnQueueInput.count(input, link.count());
                RgnQueueInput.selfIndex(input, link.selfIndex());
                RgnQueueInput.predecessorIndex(input, link.predecessorIndex());
                RgnQueueInput.work(input, limits.work());
                var settings = RgnQueueInput.settings(input);
                var configured = request.settings();
                RgnQueueSettings.minimumGap(settings, configured.minimumGap());
                RgnQueueSettings.timeHeadway(settings, configured.timeHeadway());
                RgnQueueSettings.responseTime(settings, configured.responseTime());
                RgnQueueSettings.maximumSpeed(settings, configured.maximumSpeed());
                RgnQueueSettings.brakingDeceleration(settings, configured.brakingDeceleration());
                var status =
                    NativeStatus.decode(RgnNative.rgnSteeringEvaluateQueue(handle, input, output));
                var preference = RgnQueueReport.hasPreference(output) == 0
                    ? Optional.<Preference>empty()
                    : Optional.of(new Preference(RgnQueueReport.predecessor(output),
                          RgnQueueReport.gap(output),
                          GeometryWire.point(RgnQueueReport.velocity(output)),
                          RgnQueueReport.terminalSpeedLimit(output),
                          SteeringWire.readEpoch(RgnQueueReport.epoch(output))));
                return new Outcome(status, SteeringWire.issue(RgnQueueReport.issue(output)),
                    preference, RgnQueueReport.work(output), wire.used());
            } catch (SteeringWire.Failure failure) {
                return new Outcome(failure.status, failure.issue, Optional.empty(), 0, wire.used());
            }
        }
    }
}
