// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnYieldInput;
import rgn.internal.ffm.RgnYieldReport;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.avoidance.NativeAvoidanceSnapshot;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Observed yield preference for one actor in a host-defined interaction. */
public final class YieldSteering {
    public enum Mode {
        APPROACH(RgnNative.rgnYieldModeApproach()),
        GIVE_WAY(RgnNative.rgnYieldModeGiveWay()),
        UNTIL_CLEAR(RgnNative.rgnYieldModeUntilClear());

        private final int wire;

        Mode(int wire) {
            this.wire = wire;
        }
    }

    public enum Action {
        APPROACH(RgnNative.rgnYieldActionApproach()),
        GIVE_WAY(RgnNative.rgnYieldActionGiveWay()),
        HOLD(RgnNative.rgnYieldActionHold()),
        RESUME(RgnNative.rgnYieldActionResume());

        private final int wire;

        Action(int wire) {
            this.wire = wire;
        }

        private static Action fromWire(int wire) {
            for (var action : values()) {
                if (action.wire == wire) {
                    return action;
                }
            }
            throw new IllegalStateException("Unknown native yield action " + wire);
        }
    }

    /** Approach and give-way require a waiting point. Until-clear requires an empty one. */
    public record Directive(Revision interaction, Revision population, long yielding, long priority,
        Bounds conflict, Mode mode, boolean released, Optional<Vec3> waitingPoint) {}

    /** Hold radius at least the configured arrival radius. Clearance horizon covers the intended next phase. */
    public record Settings(double holdRadius, double clearanceHorizon) {}

    public record Request(Observation observed, int selfIndex, Revision expectedInteraction,
        Epoch epoch, Settings settings) {}

    /** Apply the chosen linear strategy with its target or terminal speed limit. */
    public record
        Guidance(String linearAlgorithm, Optional<Vec3> target, OptionalDouble terminalSpeedLimit) {
    }

    /** Resume leaves guidance empty and still requires the owner's physical admission. */
    public record
        Preference(Action action, Optional<Guidance> guidance, long possibleBlockers, Epoch epoch) {
    }

    public record
        Outcome(Status status, Optional<Preference> preference, long work, long wireBytes) {}

    private YieldSteering() {}

    public static Outcome evaluate(
        AvoidanceSnapshot snapshot, Directive directive, Request request, FixedLimits limits) {
        if (snapshot instanceof NativePopulation population)
            return NativePopulationGuidance.yield(population, directive, request, limits);
        var handle = NativeAvoidanceSnapshot.handle(snapshot);
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // O(1) encoding work and wire space. The native snapshot owns the population and its spatial index.
                var input = RgnYieldInput.allocate(wire);
                var output = RgnYieldReport.allocate(wire);
                MovementWire.write(RgnYieldInput.observed(input), request.observed());
                SteeringWire.writeEpoch(RgnYieldInput.epoch(input), request.epoch());
                GeometryWire.write(RgnYieldInput.interaction(input), directive.interaction());
                GeometryWire.write(
                    RgnYieldInput.expectedInteraction(input), request.expectedInteraction());
                GeometryWire.write(RgnYieldInput.population(input), directive.population());
                GeometryWire.write(RgnYieldInput.conflict(input), directive.conflict());
                directive.waitingPoint().ifPresent(point -> {
                    GeometryWire.write(RgnYieldInput.waitingPoint(input), point);
                    RgnYieldInput.hasWaitingPoint(input, 1);
                });
                RgnYieldInput.mode(input, directive.mode().wire);
                RgnYieldInput.released(input, directive.released() ? 1 : 0);
                RgnYieldInput.yielding(input, directive.yielding());
                RgnYieldInput.priority(input, directive.priority());
                RgnYieldInput.selfIndex(input, request.selfIndex());
                RgnYieldInput.holdRadius(input, request.settings().holdRadius());
                RgnYieldInput.clearanceHorizon(input, request.settings().clearanceHorizon());
                RgnYieldInput.work(input, limits.work());
                var status =
                    NativeStatus.decode(RgnNative.rgnSteeringEvaluateYield(handle, input, output));
                var preference = status == Status.READY
                    ? Optional.of(new Preference(Action.fromWire(RgnYieldReport.action(output)),
                          readGuidance(output), RgnYieldReport.possibleBlockers(output),
                          SteeringWire.readEpoch(RgnYieldReport.epoch(output))))
                    : Optional.<Preference>empty();
                return new Outcome(status, preference, RgnYieldReport.work(output), wire.used());
            } catch (SteeringWire.Failure failure) {
                return new Outcome(failure.status, Optional.empty(), 0, wire.used());
            }
        }
    }

    private static Optional<Guidance> readGuidance(MemorySegment output) {
        var kind = RgnYieldReport.guidance(output);
        if (kind == RgnNative.rgnYieldGuidanceNone()) {
            return Optional.empty();
        }
        if (kind == RgnNative.rgnYieldGuidanceArrive()) {
            return Optional.of(new Guidance("rgn.arrive",
                Optional.of(GeometryWire.point(RgnYieldReport.target(output))),
                OptionalDouble.empty()));
        }
        if (kind == RgnNative.rgnYieldGuidanceStop()) {
            return Optional.of(new Guidance("rgn.stop", Optional.empty(),
                OptionalDouble.of(RgnYieldReport.terminalSpeedLimit(output))));
        }
        throw new IllegalStateException("Unknown native yield guidance " + kind);
    }
}
