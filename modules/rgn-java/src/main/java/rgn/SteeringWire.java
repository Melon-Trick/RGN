// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.ValueLayout;
import java.nio.CharBuffer;
import java.nio.charset.StandardCharsets;
import java.util.Optional;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Vec3;
import rgn.Steering.Composition;
import rgn.Steering.Epoch;
import rgn.Steering.Facing;
import rgn.Steering.Input;
import rgn.Steering.Issue;
import rgn.Steering.Limits;
import rgn.Steering.Report;
import rgn.Steering.Target;
import rgn.Steering.Term;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringComposition;
import rgn.internal.ffm.RgnSteeringDisplacement;
import rgn.internal.ffm.RgnSteeringEpoch;
import rgn.internal.ffm.RgnSteeringFacing;
import rgn.internal.ffm.RgnSteeringFacingObservation;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringInput;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringPredictionSettings;
import rgn.internal.ffm.RgnSteeringRangeSettings;
import rgn.internal.ffm.RgnSteeringReport;
import rgn.internal.ffm.RgnSteeringTarget;
import rgn.internal.ffm.RgnSteeringTargetMotion;
import rgn.internal.ffm.RgnSteeringTerm;
import rgn.internal.ffm.RgnVec3;

final class SteeringWire implements SegmentAllocator {
    static final class Failure extends RuntimeException {
        final Status status;
        final Issue issue;

        Failure(Status status, Issue issue) {
            this.status = status;
            this.issue = issue;
        }
    }

    private final Arena arena;
    private final Limits limits;
    private long used;

    SteeringWire(Arena arena, Limits limits) {
        this.arena = arena;
        this.limits = limits;
    }

    long used() {
        return used;
    }

    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        if (bytes > limits.maximumWireBytes() - used) {
            throw new Failure(Status.MEMORY_LIMIT, Issue.NONE);
        }
        var memory = arena.allocate(bytes, alignment);
        used += bytes;
        return memory;
    }

    // O(K) UTF-8 length and encoding, O(K) arena bytes and O(1) codec state for
    // K UTF-16 units. Encode directly into bounded native storage.
    private void writeKey(MemorySegment output, String key, boolean required) {
        if (key == null && !required) {
            return;
        }
        if (key == null || key.isEmpty() || key.length() > limits.maximumKeyBytes()) {
            throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
        }
        long bytes = 0;
        for (int index = 0; index < key.length();) {
            int codePoint = key.codePointAt(index);
            int width = Character.charCount(codePoint);
            if (width == 1 && Character.isSurrogate(key.charAt(index))) {
                throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
            }
            bytes += codePoint < 0x80 ? 1 : codePoint < 0x800 ? 2 : width + 2;
            if (bytes > limits.maximumKeyBytes() || bytes > Integer.MAX_VALUE) {
                throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
            }
            index += width;
        }
        var memory = allocate(bytes, 1);
        var encoder = StandardCharsets.UTF_8.newEncoder();
        var buffer = memory.asByteBuffer();
        if (!encoder.encode(CharBuffer.wrap(key), buffer, true).isUnderflow()
            || !encoder.flush(buffer).isUnderflow()) {
            throw new Failure(Status.INVALID, Issue.INVALID_INPUT);
        }
        RgnSteeringKey.data(output, memory);
        RgnSteeringKey.bytes(output, bytes);
    }

    private MemorySegment scalar(double value) {
        var memory = allocate(ValueLayout.JAVA_DOUBLE);
        memory.set(ValueLayout.JAVA_DOUBLE, 0, value);
        return memory;
    }

    private MemorySegment vector(Vec3 value) {
        var memory = RgnVec3.allocate(this);
        GroundWire.write(memory, value);
        return memory;
    }

    private static void writeEpoch(MemorySegment output, Epoch epoch) {
        GroundWire.write(RgnSteeringEpoch.frame(output), epoch.frame());
        RgnSteeringEpoch.time(output, epoch.time());
    }

    private static Epoch readEpoch(MemorySegment input) {
        return new Epoch(GroundWire.revision(RgnSteeringEpoch.frame(input)), RgnSteeringEpoch.time(input));
    }

    MemorySegment input(Input input) {
        var output = RgnSteeringInput.allocate(this);
        GroundWire.write(RgnSteeringInput.observed(output), input.observed());
        GroundWire.write(RgnSteeringInput.configuration(output), input.configuration());
        if (input.epoch() != null) {
            var epoch = RgnSteeringEpoch.allocate(this);
            writeEpoch(epoch, input.epoch());
            RgnSteeringInput.epoch(output, epoch);
        }
        RgnSteeringInput.interval(output, input.interval());
        var settings = input.settings();
        RgnSteeringInput.maximumSpeed(output, settings.maximumSpeed());
        RgnSteeringInput.maximumAcceleration(output, settings.maximumAcceleration());
        RgnSteeringInput.arrivalRadius(output, settings.arrivalRadius());
        RgnSteeringInput.slowingRadius(output, settings.slowingRadius());
        if (settings.fleeDistance().isPresent()) {
            RgnSteeringInput.fleeDistance(output, scalar(settings.fleeDistance().getAsDouble()));
        }
        if (settings.prediction() != null) {
            var prediction = RgnSteeringPredictionSettings.allocate(this);
            RgnSteeringPredictionSettings.maximumTime(prediction, settings.prediction().maximumTime());
            var acceleration = settings.prediction().maximumAcceleration();
            if (acceleration.isPresent()) {
                RgnSteeringPredictionSettings.maximumAcceleration(prediction, scalar(acceleration.getAsDouble()));
            }
            RgnSteeringInput.prediction(output, prediction);
        }
        if (settings.range() != null) {
            var range = RgnSteeringRangeSettings.allocate(this);
            RgnSteeringRangeSettings.minimumDistance(range, settings.range().minimumDistance());
            RgnSteeringRangeSettings.preferredDistance(range, settings.range().preferredDistance());
            RgnSteeringRangeSettings.maximumDistance(range, settings.range().maximumDistance());
            RgnSteeringRangeSettings.responseTime(range, settings.range().responseTime());
            RgnSteeringInput.range(output, range);
        }
        if (settings.tangentialSpeed().isPresent()) {
            RgnSteeringInput.tangentialSpeed(output, scalar(settings.tangentialSpeed().getAsDouble()));
        }
        if (settings.facing() != null) {
            var facing = RgnSteeringFacingSettings.allocate(this);
            RgnSteeringFacingSettings.responseTime(facing, settings.facing().responseTime());
            RgnSteeringFacingSettings.maximumSpeed(facing, settings.facing().maximumSpeed());
            RgnSteeringFacingSettings.maximumAcceleration(facing, settings.facing().maximumAcceleration());
            RgnSteeringInput.facing(output, facing);
        }
        RgnSteeringInput.maximumTerms(output, limits.maximumTerms());
        RgnSteeringInput.maximumKeyBytes(output, limits.maximumKeyBytes());
        RgnSteeringInput.maximumConversionBytes(output, limits.maximumConversionBytes());
        RgnSteeringInput.maximumScratchBytes(output, limits.maximumScratchBytes());
        RgnSteeringInput.work(output, limits.work());
        return output;
    }

    private void writeTarget(MemorySegment output, Target target) {
        GroundWire.write(RgnSteeringTarget.position(output), target.position());
        if (target.motion() == null) {
            return;
        }
        var value = target.motion();
        var motion = RgnSteeringTargetMotion.allocate(this);
        GroundWire.write(RgnSteeringTargetMotion.velocity(motion), value.velocity());
        GroundWire.write(RgnSteeringTargetMotion.frame(motion), value.frame());
        GroundWire.write(RgnSteeringTargetMotion.observation(motion), value.observation());
        RgnSteeringTargetMotion.sampledAt(motion, value.sampledAt());
        RgnSteeringTargetMotion.validUntil(motion, value.validUntil());
        RgnSteeringTargetMotion.timeModel(motion, switch (value.timeModel()) {
            case LINEAR -> RgnNative.rgnSteeringLinearTarget();
            case INSTANTANEOUS -> RgnNative.rgnSteeringInstantaneousTarget();
        });
        RgnSteeringTarget.motion(output, motion);
    }

    void writeTerm(MemorySegment output, Term term) {
        writeKey(RgnSteeringTerm.strategy(output), term.strategy(), true);
        writeTarget(RgnSteeringTerm.target(output), term.target());
        RgnSteeringTerm.weight(output, term.weight());
    }

    MemorySegment composition(Composition value) {
        var output = RgnSteeringComposition.allocate(this);
        writeTarget(RgnSteeringComposition.target(output), value.target());
        writeKey(RgnSteeringComposition.radial(output), value.radial(), false);
        writeKey(RgnSteeringComposition.tangential(output), value.tangential(), false);
        if (value.tangentNormal() != null) {
            RgnSteeringComposition.tangentNormal(output, vector(value.tangentNormal()));
        }
        if (value.facing() != null) {
            RgnSteeringComposition.facing(output, facing(value.facing()));
        }
        return output;
    }

    private MemorySegment facing(Facing value) {
        var output = RgnSteeringFacing.allocate(this);
        writeKey(RgnSteeringFacing.strategy(output), value.strategy(), true);
        if (value.observed() != null) {
            var observed = RgnSteeringFacingObservation.allocate(this);
            GroundWire.write(RgnSteeringFacingObservation.forward(observed), value.observed().forward());
            GroundWire.write(RgnSteeringFacingObservation.angularVelocity(observed), value.observed().angularVelocity());
            writeEpoch(RgnSteeringFacingObservation.epoch(observed), value.observed().epoch());
            if (value.observed().upHint() != null) {
                RgnSteeringFacingObservation.upHint(observed, vector(value.observed().upHint()));
            }
            RgnSteeringFacing.observed(output, observed);
        }
        if (value.planeNormal() != null) {
            RgnSteeringFacing.planeNormal(output, vector(value.planeNormal()));
        }
        if (value.reversalAxis() != null) {
            RgnSteeringFacing.reversalAxis(output, vector(value.reversalAxis()));
        }
        if (value.target() != null) {
            var target = RgnSteeringTarget.allocate(this);
            writeTarget(target, value.target());
            RgnSteeringFacing.target(output, target);
        }
        if (value.prediction() != null) {
            var prediction = RgnSteeringDisplacement.allocate(this);
            GroundWire.write(RgnSteeringDisplacement.displacement(prediction), value.prediction().displacement());
            RgnSteeringDisplacement.horizon(prediction, value.prediction().horizon());
            writeEpoch(RgnSteeringDisplacement.epoch(prediction), value.prediction().epoch());
            RgnSteeringFacing.prediction(output, prediction);
        }
        return output;
    }

    static Report report(Status status, MemorySegment report, long wireBytes) {
        var configuration = GroundWire.revision(RgnSteeringReport.configuration(report));
        return new Report(status, Issue.fromWire(RgnSteeringReport.issue(report)),
            RgnSteeringReport.hasVelocity(report) == 0 ? Optional.empty()
                : Optional.of(GroundWire.point(RgnSteeringReport.velocity(report))),
            RgnSteeringReport.hasAngularVelocity(report) == 0 ? Optional.empty()
                : Optional.of(GroundWire.point(RgnSteeringReport.angularVelocity(report))),
            configuration.identity() == 0 ? Optional.empty() : Optional.of(configuration),
            RgnSteeringReport.hasEpoch(report) == 0 ? Optional.empty()
                : Optional.of(readEpoch(RgnSteeringReport.epoch(report))),
            RgnSteeringReport.work(report), wireBytes,
            RgnSteeringReport.conversionPeakBytes(report), RgnSteeringReport.scratchPeakBytes(report));
    }
}
