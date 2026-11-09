// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import rgn.coordination.GroupStop.Member;
import rgn.coordination.GroupStop;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.TickJourney.Reading;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.SeparationProof.BoundsResult;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.movement.State;
import rgn.support.Status;

import static rgn.minecraft.probe.Fixture.POSITION_ERROR;
import static rgn.minecraft.probe.Fixture.STOP_ERROR;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TickJourney.horizontal;
import static rgn.minecraft.probe.TickJourney.length;
import static rgn.minecraft.probe.TickJourney.subtract;

/** Bridges one proved group stop to the Paper clock without intermediate native receipts. */
final class PaperGroupBrake {
    private record Trace(State initial, int brakeTicks) {
        Vec3 position(double time) {
            double moving = Math.min(time, brakeTicks);
            int whole = (int) moving;
            // Sum the first whole displacements of a discrete linear ramp,
            // then interpolate the remaining fraction of a tick. O(1) time
            // and scratch, independent of trace length and query subdivision.
            double scale = whole * (1 - (whole + 1.0) / (2 * brakeTicks))
                + (moving - whole) * (1 - (whole + 1.0) / brakeTicks);
            var p = initial.position();
            var v = initial.velocity();
            return new Vec3(p.x() + scale * v.x(), p.y(), p.z() + scale * v.z());
        }

        BoundsResult bounds(double begin, double end, long work) {
            if (work == 0) {
                return new BoundsResult(Status.WORK_LIMIT, null, 0);
            }
            // A nonnegative scalar times the initial horizontal velocity
            // makes each axis monotone, including the terminal hold.
            return new BoundsResult(Status.READY, Terrain.between(position(begin), position(end),
                new Bounds(ZERO, ZERO)), 1);
        }
    }

    private record Lane(TickJourney journey, Trace trace, long sequence) {
        Member member(int index, int duration) {
            var initial = trace.initial();
            var terminal = new State(trace.position(duration), ZERO, initial.support(), initial.hostState());
            return new Member(journey.execution(), journey.observed().owner().orElseThrow(), sequence,
                index, POSITION_ERROR, terminal, trace::bounds);
        }
    }

    private final List<Lane> lanes;
    private final int duration;
    private final boolean delayReceipt;
    private final double clearance;
    private List<Reading> before;
    private List<Reading> stopped;
    private int step;
    private int firstTick;
    private double leftDistance;
    private double rightDistance;
    private double leftSpeed;
    private double rightSpeed;

    PaperGroupBrake(List<TickJourney> journeys, int brakeTicks, int holdTicks,
                    boolean delayReceipt, double clearance) {
        this.duration = brakeTicks + holdTicks;
        this.delayReceipt = delayReceipt;
        this.clearance = clearance;
        this.lanes = journeys.stream().map(journey -> new Lane(journey,
            new Trace(journey.observed().state(), brakeTicks), journey.appliedSequence())).toList();
        leftSpeed = horizontal(lanes.get(0).trace().initial().velocity());
        rightSpeed = horizontal(lanes.get(1).trace().initial().velocity());
    }

    Report verify(Metadata snapshot, List<Actor> actors, Separation separation, Limits limits) {
        return GroupStop.verify(snapshot, actors, List.of(lanes.get(0).member(0, duration),
            lanes.get(1).member(1, duration)), duration, separation, limits);
    }

    Status verifyTerrain() {
        // One check per monotone trace encloses all its ticks. Terrain work
        // is bounded by its existing cell grant, separate from native proof.
        for (var lane : lanes) {
            var sweep = lane.journey().step(lane.trace().position(0), lane.trace().position(duration));
            var status = lane.journey().brakingClearance(sweep);
            if (status != Status.READY) {
                return status;
            }
        }
        return Status.READY;
    }

    void begin(int tick) {
        require(leftSpeed > STOP_ERROR && (rightSpeed > STOP_ERROR || rightSpeed == 0),
            "braking begins from the observed moving or held boundary");
        firstTick = tick;
        for (var lane : lanes) {
            lane.journey().beginBraking(tick, lane.sequence());
        }
    }

    boolean start(int tick) {
        require(tick == firstTick + step && before == null, "out-of-order braking tick");
        var left = lanes.get(0);
        var right = lanes.get(1);
        if (stopped != null) {
            require(readings().equals(stopped), "body changed before delayed receipt");
            settle(tick - 1, stopped);
            return true;
        }
        before = readings();
        var a = left.journey().step(before.get(0).position(), left.trace().position(step + 1));
        var b = right.journey().step(before.get(1).position(), right.trace().position(step + 1));
        require(left.journey().brakingClearance(a) == Status.READY
            && right.journey().brakingClearance(b) == Status.READY
            && Terrain.gap(a.sweep(), b.sweep()) >= clearance + 2 * POSITION_ERROR,
            "braking tick has no common clear interval");
        left.journey().drive(a);
        right.journey().drive(b);
        return false;
    }

    boolean end(int tick) {
        require(tick == firstTick + step && before != null, "missing published braking tick");
        ++step;
        var after = readings();
        var left = measure(0, after.get(0), leftSpeed);
        var right = measure(1, after.get(1), rightSpeed);
        leftDistance += left;
        rightDistance += right;
        leftSpeed = left;
        rightSpeed = right;
        before = null;
        if (step != duration) {
            return false;
        }
        require(leftDistance > POSITION_ERROR && leftSpeed <= STOP_ERROR && rightSpeed <= STOP_ERROR,
            "braking failed to progress and reach rest");
        if (delayReceipt) {
            lanes.getFirst().journey().reportUnknownBraking();
            stopped = after;
            return false;
        }
        settle(tick, after);
        return true;
    }

    String evidence() {
        return " brake_ticks=" + duration + " distance=" + leftDistance + " peer_distance=" + rightDistance
            + " delayed_receipt=" + delayReceipt;
    }

    private List<Reading> readings() {
        return List.of(lanes.get(0).journey().checkedReading(), lanes.get(1).journey().checkedReading());
    }

    private double measure(int index, Reading reading, double previousSpeed) {
        var trace = lanes.get(index).trace();
        var delta = subtract(reading.position(), before.get(index).position());
        var expected = subtract(trace.position(step), trace.position(step - 1));
        require(length(subtract(reading.position(), trace.position(step))) <= POSITION_ERROR
            && length(subtract(delta, expected)) <= STOP_ERROR
            && horizontal(delta) <= previousSpeed + STOP_ERROR, "Paper left the deceleration trace");
        if (horizontal(trace.initial().velocity()) == 0) {
            require(reading.position().equals(trace.initial().position()), "held body drifted");
        }
        return horizontal(delta);
    }

    private void settle(int tick, List<Reading> observations) {
        for (int i = 0; i < lanes.size(); ++i) {
            lanes.get(i).journey().finishBraking(tick, observations.get(i));
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
