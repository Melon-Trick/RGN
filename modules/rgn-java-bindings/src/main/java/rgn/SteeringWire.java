// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.ValueLayout;
import java.nio.CharBuffer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.Steering.Acceleration;
import rgn.Steering.AngularVelocityTarget;
import rgn.Steering.AttitudeTarget;
import rgn.Steering.Brake;
import rgn.Steering.Coast;
import rgn.Steering.Composition;
import rgn.Steering.Condition;
import rgn.Steering.DirectedAcceleration;
import rgn.Steering.Direction;
import rgn.Steering.Drive;
import rgn.Steering.Epoch;
import rgn.Steering.ExtendedComposition;
import rgn.Steering.Facing;
import rgn.Steering.FacingObservation;
import rgn.Steering.Frame;
import rgn.Steering.Input;
import rgn.Steering.Issue;
import rgn.Steering.Lead;
import rgn.Steering.Limits;
import rgn.Steering.Orbit;
import rgn.Steering.PlaneCorrection;
import rgn.Steering.PredictionSettings;
import rgn.Steering.Report;
import rgn.Steering.Selection;
import rgn.Steering.SpringSettings;
import rgn.Steering.Target;
import rgn.Steering.TargetMotion;
import rgn.Steering.Term;
import rgn.Steering.Velocity;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringAngularVelocity;
import rgn.internal.ffm.RgnSteeringComposition;
import rgn.internal.ffm.RgnSteeringCondition;
import rgn.internal.ffm.RgnSteeringDirectedAcceleration;
import rgn.internal.ffm.RgnSteeringDirection;
import rgn.internal.ffm.RgnSteeringDisplacement;
import rgn.internal.ffm.RgnSteeringDrive;
import rgn.internal.ffm.RgnSteeringDriveValue;
import rgn.internal.ffm.RgnSteeringEllipse;
import rgn.internal.ffm.RgnSteeringEpoch;
import rgn.internal.ffm.RgnSteeringExtendedComposition;
import rgn.internal.ffm.RgnSteeringFacing;
import rgn.internal.ffm.RgnSteeringFacingObservation;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringFrame;
import rgn.internal.ffm.RgnSteeringGuardNode;
import rgn.internal.ffm.RgnSteeringGuardSelection;
import rgn.internal.ffm.RgnSteeringInput;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringLead;
import rgn.internal.ffm.RgnSteeringNormalVelocity;
import rgn.internal.ffm.RgnSteeringOwnedTarget;
import rgn.internal.ffm.RgnSteeringPlaneCorrection;
import rgn.internal.ffm.RgnSteeringPredictionSettings;
import rgn.internal.ffm.RgnSteeringRadiusProgram;
import rgn.internal.ffm.RgnSteeringRangeSettings;
import rgn.internal.ffm.RgnSteeringReport;
import rgn.internal.ffm.RgnSteeringSelection;
import rgn.internal.ffm.RgnSteeringSpringRequest;
import rgn.internal.ffm.RgnSteeringSpringSettings;
import rgn.internal.ffm.RgnSteeringTarget;
import rgn.internal.ffm.RgnSteeringTargetMotion;
import rgn.internal.ffm.RgnSteeringTerm;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.BindingFailures;
import rgn.support.Status;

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
    private final long maximumWireBytes;
    private final long maximumKeyBytes;
    private long used;
    private final boolean recipeKeys;

    SteeringWire(Arena arena, Limits limits) {
        this(arena, limits, false);
    }

    SteeringWire(Arena arena, Limits limits, boolean recipeKeys) {
        this(arena, limits.maximumWireBytes(), limits.maximumKeyBytes(), recipeKeys);
    }

    SteeringWire(Arena arena, long maximumWireBytes, long maximumKeyBytes) {
        this(arena, maximumWireBytes, maximumKeyBytes, false);
    }

    SteeringWire(Arena arena, long maximumWireBytes, long maximumKeyBytes, boolean recipeKeys) {
        this.recipeKeys = recipeKeys;
        this.arena = arena;
        this.maximumWireBytes = maximumWireBytes;
        this.maximumKeyBytes = maximumKeyBytes;
    }

    long used() {
        return used;
    }

    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        if (bytes > maximumWireBytes - used) {
            throw new Failure(Status.MEMORY_LIMIT, Issue.NONE);
        }
        var memory = arena.allocate(bytes, alignment);
        used += bytes;
        return memory;
    }

    // O(K) UTF-8 length and encoding, O(K) arena bytes and O(1) codec state for
    // K UTF-16 units. Encode directly into bounded native storage.
    void writeKey(MemorySegment output, String key, boolean required) {
        writeKey(output, key, required, maximumKeyBytes);
    }

    void writeKey(MemorySegment output, String key, boolean required, long maximumKeyBytes) {
        if (key == null && !required) {
            return;
        }
        if (key == null || key.isEmpty() || key.length() > maximumKeyBytes) {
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
            if (bytes > maximumKeyBytes || bytes > Integer.MAX_VALUE) {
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

    void writeProfileKey(MemorySegment output, String key) {
        // The UTF-16 length is a lower bound on UTF-8 bytes. Refuse before
        // scanning the key if the remaining wire quota cannot hold it.
        if (key.length() > maximumWireBytes - used) {
            throw BindingFailures.inputLimit();
        }
        writeKey(output, key, true);
    }

    private MemorySegment scalar(double value) {
        var memory = allocate(ValueLayout.JAVA_DOUBLE);
        memory.set(ValueLayout.JAVA_DOUBLE, 0, value);
        return memory;
    }

    MemorySegment optionalScalar(OptionalDouble value) {
        return value.isPresent() ? scalar(value.getAsDouble()) : MemorySegment.NULL;
    }

    MemorySegment vector(Vec3 value) {
        var memory = RgnVec3.allocate(this);
        GroundWire.write(memory, value);
        return memory;
    }

    static void writeEpoch(MemorySegment output, Epoch epoch) {
        GroundWire.write(RgnSteeringEpoch.frame(output), epoch.frame());
        RgnSteeringEpoch.time(output, epoch.time());
    }

    static Epoch readEpoch(MemorySegment input) {
        return new Epoch(GroundWire.revision(RgnSteeringEpoch.frame(input)), RgnSteeringEpoch.time(input));
    }

    static String readBuiltinKey(MemorySegment key) {
        // Copy the static native key so the decoded value does not borrow native memory.
        var bytes = RgnSteeringKey.data(key).reinterpret(RgnSteeringKey.bytes(key)).toArray(ValueLayout.JAVA_BYTE);
        return new String(bytes, StandardCharsets.UTF_8);
    }

    static PlaneCorrection readPlaneCorrection(MemorySegment input) {
        return new PlaneCorrection(readBuiltinKey(RgnSteeringPlaneCorrection.strategy(input)),
            GroundWire.point(RgnSteeringPlaneCorrection.origin(input)),
            GroundWire.point(RgnSteeringPlaneCorrection.normal(input)),
            RgnSteeringPlaneCorrection.signedDistance(input), readEpoch(RgnSteeringPlaneCorrection.epoch(input)));
    }

    static Drive readVelocityDrive(MemorySegment input) {
        if (RgnSteeringDrive.kind(input) != RgnNative.rgnSteeringDriveVelocity()) {
            throw new IllegalStateException("Unexpected native velocity drive kind");
        }
        return new Drive(readBuiltinKey(RgnSteeringDrive.strategy(input)), readEpoch(RgnSteeringDrive.epoch(input)),
            new Velocity(GroundWire.point(RgnSteeringDriveValue.velocity(RgnSteeringDrive.value(input)))));
    }

    MemorySegment epoch(Epoch value) {
        var output = RgnSteeringEpoch.allocate(this);
        writeEpoch(output, value);
        return output;
    }

    MemorySegment predictionSettings(PredictionSettings value) {
        var output = RgnSteeringPredictionSettings.allocate(this);
        RgnSteeringPredictionSettings.maximumTime(output, value.maximumTime());
        RgnSteeringPredictionSettings.maximumAcceleration(output, optionalScalar(value.maximumAcceleration()));
        return output;
    }

    private void writeSpringSettings(MemorySegment output, SpringSettings value) {
        RgnSteeringSpringSettings.stiffness(output, value.stiffness());
        RgnSteeringSpringSettings.damping(output, value.damping());
        RgnSteeringSpringSettings.maximumInterval(output, value.maximumInterval());
        RgnSteeringSpringSettings.preferredDistance(output, optionalScalar(value.preferredDistance()));
    }

    MemorySegment springSettings(SpringSettings value) {
        var output = RgnSteeringSpringSettings.allocate(this);
        writeSpringSettings(output, value);
        return output;
    }

    MemorySegment springRequest(SpringSettings value, MemorySegment composition,
                                MemorySegment selection, MemorySegment guards) {
        var output = RgnSteeringSpringRequest.allocate(this);
        RgnSteeringSpringRequest.composition(output, composition);
        RgnSteeringSpringRequest.selection(output, selection);
        RgnSteeringSpringRequest.guards(output, guards);
        writeSpringSettings(RgnSteeringSpringRequest.settings(output), value);
        return output;
    }

    MemorySegment lead(Lead value) {
        var output = RgnSteeringLead.allocate(this);
        GroundWire.write(RgnSteeringLead.acceleration(output), value.acceleration());
        RgnSteeringLead.anticipation(output, value.anticipation());
        RgnSteeringLead.modelUntil(output, value.modelUntil());
        return output;
    }

    MemorySegment frame(Frame value) {
        var output = RgnSteeringFrame.allocate(this);
        writeFrame(output, value);
        return output;
    }

    static void writeFrame(MemorySegment output, Frame value) {
        GroundWire.write(RgnSteeringFrame.origin(output), value.origin());
        GroundWire.write(RgnSteeringFrame.forward(output), value.forward());
        GroundWire.write(RgnSteeringFrame.upHint(output), value.upHint());
        GroundWire.write(RgnSteeringFrame.linearVelocity(output), value.linearVelocity());
        GroundWire.write(RgnSteeringFrame.angularVelocity(output), value.angularVelocity());
        writeEpoch(RgnSteeringFrame.epoch(output), value.epoch());
        GroundWire.write(RgnSteeringFrame.observation(output), value.observation());
    }

    MemorySegment target(Target value) {
        var output = RgnSteeringTarget.allocate(this);
        writeTarget(output, value);
        return output;
    }

    MemorySegment input(Input input) {
        var output = RgnSteeringInput.allocate(this);
        writeInput(output, input);
        return output;
    }

    void writeInput(MemorySegment output, Input input) {
        GroundWire.write(RgnSteeringInput.observed(output), input.observed());
        GroundWire.write(RgnSteeringInput.configuration(output), input.configuration());
        if (input.epoch() != null) {
            RgnSteeringInput.epoch(output, epoch(input.epoch()));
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
            RgnSteeringInput.prediction(output, predictionSettings(settings.prediction()));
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
        var limits = input.limits();
        RgnSteeringInput.maximumTerms(output, limits.maximumTerms());
        RgnSteeringInput.maximumKeyBytes(output, limits.maximumKeyBytes());
        RgnSteeringInput.maximumConversionBytes(output, limits.maximumConversionBytes());
        RgnSteeringInput.maximumScratchBytes(output, limits.maximumScratchBytes());
        RgnSteeringInput.work(output, limits.work());
    }

    private void writeTarget(MemorySegment output, Target target) {
        GroundWire.write(RgnSteeringTarget.position(output), target.position());
        if (target.motion() == null) {
            return;
        }
        var motion = RgnSteeringTargetMotion.allocate(this);
        writeMotion(motion, target.motion());
        RgnSteeringTarget.motion(output, motion);
    }

    static void writeOwnedTarget(MemorySegment output, Target target) {
        GroundWire.write(RgnSteeringOwnedTarget.position(output), target.position());
        if (target.motion() != null) {
            RgnSteeringOwnedTarget.hasMotion(output, 1);
            writeMotion(RgnSteeringOwnedTarget.motion(output), target.motion());
        }
    }

    private static void writeMotion(MemorySegment motion, TargetMotion value) {
        GroundWire.write(RgnSteeringTargetMotion.velocity(motion), value.velocity());
        GroundWire.write(RgnSteeringTargetMotion.frame(motion), value.frame());
        GroundWire.write(RgnSteeringTargetMotion.observation(motion), value.observation());
        RgnSteeringTargetMotion.sampledAt(motion, value.sampledAt());
        RgnSteeringTargetMotion.validUntil(motion, value.validUntil());
        RgnSteeringTargetMotion.timeModel(motion, switch (value.timeModel()) {
            case LINEAR -> RgnNative.rgnSteeringLinearTarget();
            case INSTANTANEOUS -> RgnNative.rgnSteeringInstantaneousTarget();
        });
    }

    void writeTerm(MemorySegment output, Term term) {
        writeKey(RgnSteeringTerm.strategy(output), term.strategy(), true);
        writeTarget(RgnSteeringTerm.target(output), term.target());
        RgnSteeringTerm.weight(output, term.weight());
    }

    MemorySegment composition(Composition value) {
        var output = RgnSteeringComposition.allocate(this);
        writeComposition(output, value);
        return output;
    }

    private void writeComposition(MemorySegment output, Composition value) {
        writeTarget(RgnSteeringComposition.target(output), value.target());
        writeKey(RgnSteeringComposition.radial(output), value.radial(), false);
        writeKey(RgnSteeringComposition.tangential(output), value.tangential(), false);
        if (value.tangentNormal() != null) {
            RgnSteeringComposition.tangentNormal(output, vector(value.tangentNormal()));
        }
        if (value.facing() != null) {
            RgnSteeringComposition.facing(output, facing(value.facing()));
        }
    }

    private MemorySegment facingObservation(FacingObservation value) {
        var output = RgnSteeringFacingObservation.allocate(this);
        GroundWire.write(RgnSteeringFacingObservation.forward(output), value.forward());
        GroundWire.write(RgnSteeringFacingObservation.angularVelocity(output), value.angularVelocity());
        writeEpoch(RgnSteeringFacingObservation.epoch(output), value.epoch());
        if (value.upHint() != null) {
            RgnSteeringFacingObservation.upHint(output, vector(value.upHint()));
        }
        return output;
    }

    private MemorySegment facing(Facing value) {
        var output = RgnSteeringFacing.allocate(this);
        writeKey(RgnSteeringFacing.strategy(output), value.strategy(), !recipeKeys);
        if (value.observed() != null) {
            RgnSteeringFacing.observed(output, facingObservation(value.observed()));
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

    MemorySegment selection(Selection selection) {
        var count = selection.branches().size();
        var conditions = count == 0 ? MemorySegment.NULL : RgnSteeringCondition.allocateArray(count, this);
        var choices = RgnSteeringExtendedComposition.allocateArray((long) count + 1, this);
        int index = 0;
        for (var branch : selection.branches()) {
            writeCondition(RgnSteeringCondition.asSlice(conditions, index), branch.condition());
            writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, index++),
                branch.composition());
        }
        writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, count), selection.fallback());
        var output = RgnSteeringSelection.allocate(this);
        RgnSteeringSelection.conditions(output, conditions);
        RgnSteeringSelection.choices(output, choices);
        RgnSteeringSelection.conditionCount(output, count);
        RgnSteeringSelection.choiceCount(output, (long) count + 1);
        RgnSteeringSelection.maximumConditions(output, selection.maximumConditions());
        return output;
    }

    MemorySegment guardSelection(SteeringGuard.Selection selection, long work) {
        if (selection.nodes > work) {
            throw new Failure(Status.WORK_LIMIT, Issue.NONE);
        }
        if (selection.nodes > (maximumWireBytes - used) / RgnSteeringGuardNode.sizeof()) {
            throw new Failure(Status.MEMORY_LIMIT, Issue.NONE);
        }
        var nodes = selection.nodes == 0 ? MemorySegment.NULL : RgnSteeringGuardNode.allocateArray(selection.nodes, this);
        var count = selection.branches.size();
        var choices = RgnSteeringExtendedComposition.allocateArray((long) count + 1, this);
        var pending = new ArrayDeque<GuardVisit>();
        int choice = 0;
        long root = 0;
        // O(N) conversion and wire bytes. Keep only unvisited siblings, at
        // most O(D) transient Java records for the declared depth D.
        for (var branch : selection.branches) {
            pending.push(new GuardVisit(branch.guard(), root, root));
            while (!pending.isEmpty()) {
                var visit = pending.pop();
                var guard = visit.guard();
                var index = visit.index();
                var node = RgnSteeringGuardNode.asSlice(nodes, index);
                RgnSteeringGuardNode.parent(node, visit.parent());
                RgnSteeringGuardNode.end(node, index + guard.nodes);
                RgnSteeringGuardNode.kind(node, switch (guard.kind) {
                    case PREDICATE -> RgnNative.rgnSteeringGuardPredicate();
                    case ALL -> RgnNative.rgnSteeringGuardAll();
                    case ANY -> RgnNative.rgnSteeringGuardAny();
                    case NOT -> RgnNative.rgnSteeringGuardNot();
                });
                if (guard.predicate != null) {
                    writeCondition(RgnSteeringGuardNode.predicate(node), guard.predicate);
                } else {
                    if (guard.right != null) {
                        pending.push(new GuardVisit(guard.right, index + 1 + guard.left.nodes, index));
                    }
                    pending.push(new GuardVisit(guard.left, index + 1, index));
                }
            }
            root += branch.guard().nodes;
            writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, choice++), branch.composition());
        }
        writeExtendedComposition(RgnSteeringExtendedComposition.asSlice(choices, count), selection.fallback);
        var output = RgnSteeringGuardSelection.allocate(this);
        RgnSteeringGuardSelection.nodes(output, nodes);
        RgnSteeringGuardSelection.choices(output, choices);
        RgnSteeringGuardSelection.nodeCount(output, selection.nodes);
        RgnSteeringGuardSelection.choiceCount(output, (long) count + 1);
        RgnSteeringGuardSelection.maximumConditions(output, selection.limits.maximumConditions());
        RgnSteeringGuardSelection.maximumNodes(output, selection.limits.maximumNodes());
        RgnSteeringGuardSelection.maximumDepth(output, selection.limits.maximumDepth());
        return output;
    }

    private record GuardVisit(SteeringGuard guard, long index, long parent) {}

    private static void writeCondition(MemorySegment output, Condition condition) {
        RgnSteeringCondition.support(output, switch (condition.support()) {
            case ANY -> RgnNative.rgnSteeringSupportAny();
            case PRESENT -> RgnNative.rgnSteeringSupportPresent();
            case ABSENT -> RgnNative.rgnSteeringSupportAbsent();
        });
        var maximumSpeed = condition.maximumSpeed();
        if (maximumSpeed.isPresent()) {
            RgnSteeringCondition.hasMaximumSpeed(output, 1);
            RgnSteeringCondition.maximumSpeed(output, maximumSpeed.getAsDouble());
        }
    }

    MemorySegment extendedComposition(ExtendedComposition value) {
        var output = RgnSteeringExtendedComposition.allocate(this);
        writeExtendedComposition(output, value);
        return output;
    }

    void writeExtendedComposition(MemorySegment output, ExtendedComposition value) {
        writeComposition(RgnSteeringExtendedComposition.axes(output), value.axes());
        writeKey(RgnSteeringExtendedComposition.linear(output), value.linear(), false);
        if (value.normal() != null) {
            var input = value.normal();
            var normal = RgnSteeringPlaneCorrection.allocate(this);
            writeKey(RgnSteeringPlaneCorrection.strategy(normal), input.strategy(), !recipeKeys);
            GroundWire.write(RgnSteeringPlaneCorrection.origin(normal), input.origin());
            GroundWire.write(RgnSteeringPlaneCorrection.normal(normal), input.normal());
            RgnSteeringPlaneCorrection.signedDistance(normal, input.signedDistance());
            writeEpoch(RgnSteeringPlaneCorrection.epoch(normal), input.epoch());
            RgnSteeringExtendedComposition.normal(output, normal);
        }
        if (value.drive() != null) {
            RgnSteeringExtendedComposition.drive(output, drive(value.drive()));
        }
        RgnSteeringExtendedComposition.terminalSpeedLimit(output, optionalScalar(value.terminalSpeedLimit()));
        if (value.normalVelocity() != null) {
            var input = value.normalVelocity();
            var normal = RgnSteeringNormalVelocity.allocate(this);
            GroundWire.write(RgnSteeringNormalVelocity.normal(normal), input.normal());
            RgnSteeringNormalVelocity.signedSpeed(normal, input.signedSpeed());
            writeEpoch(RgnSteeringNormalVelocity.epoch(normal), input.epoch());
            RgnSteeringExtendedComposition.normalVelocity(output, normal);
        }
        if (value.orbit() != null) {
            writeOrbit(output, value.orbit());
        }
        if (value.lead() != null) {
            RgnSteeringExtendedComposition.lead(output, lead(value.lead()));
        }
        switch (value.facingTarget()) {
            case AttitudeTarget attitude ->
                RgnSteeringExtendedComposition.attitudeTarget(output, facingObservation(attitude.observation()));
            case AngularVelocityTarget angular -> {
                var rate = RgnSteeringAngularVelocity.allocate(this);
                GroundWire.write(RgnSteeringAngularVelocity.velocity(rate), angular.velocity());
                writeEpoch(RgnSteeringAngularVelocity.epoch(rate), angular.epoch());
                RgnSteeringExtendedComposition.angularVelocityTarget(output, rate);
            }
            case null -> { }
        }
        RgnSteeringExtendedComposition.planeResponseTime(output, optionalScalar(value.settings().planeResponseTime()));
        RgnSteeringExtendedComposition.rendezvousResponseTime(output,
            optionalScalar(value.settings().rendezvousResponseTime()));
    }

    private MemorySegment drive(Drive value) {
        var output = RgnSteeringDrive.allocate(this);
        writeKey(RgnSteeringDrive.strategy(output), value.strategy(), !recipeKeys);
        writeEpoch(RgnSteeringDrive.epoch(output), value.epoch());
        var payload = RgnSteeringDrive.value(output);
        RgnSteeringDrive.kind(output, switch (value.target()) {
            case Direction direction -> {
                var selected = RgnSteeringDriveValue.direction(payload);
                GroundWire.write(RgnSteeringDirection.direction(selected), direction.direction());
                RgnSteeringDirection.speed(selected, direction.speed());
                yield RgnNative.rgnSteeringDriveDirection();
            }
            case Velocity velocity -> {
                GroundWire.write(RgnSteeringDriveValue.velocity(payload), velocity.velocity());
                yield RgnNative.rgnSteeringDriveVelocity();
            }
            case DirectedAcceleration acceleration -> {
                var selected = RgnSteeringDriveValue.directedAcceleration(payload);
                GroundWire.write(RgnSteeringDirectedAcceleration.direction(selected), acceleration.direction());
                RgnSteeringDirectedAcceleration.magnitude(selected, acceleration.magnitude());
                yield RgnNative.rgnSteeringDriveDirectedAcceleration();
            }
            case Acceleration acceleration -> {
                GroundWire.write(RgnSteeringDriveValue.acceleration(payload), acceleration.acceleration());
                yield RgnNative.rgnSteeringDriveAcceleration();
            }
            case Brake brake -> {
                RgnSteeringDriveValue.deceleration(payload, brake.deceleration());
                yield RgnNative.rgnSteeringDriveBrake();
            }
            case Coast coast -> RgnNative.rgnSteeringDriveCoast();
        });
        return output;
    }

    private void writeOrbit(MemorySegment output, Orbit value) {
        if (value.planeNormal() != null) {
            RgnSteeringExtendedComposition.linearPlaneNormal(output, vector(value.planeNormal()));
        }
        if (value.radius() != null) {
            var radius = RgnSteeringRadiusProgram.allocate(this);
            writeEpoch(RgnSteeringRadiusProgram.begin(radius), value.radius().begin());
            RgnSteeringRadiusProgram.endTime(radius, value.radius().endTime());
            RgnSteeringRadiusProgram.initialRadius(radius, value.radius().initialRadius());
            RgnSteeringRadiusProgram.finalRadius(radius, value.radius().finalRadius());
            RgnSteeringExtendedComposition.radiusProgram(output, radius);
        }
        if (value.ellipse() != null) {
            var ellipse = RgnSteeringEllipse.allocate(this);
            GroundWire.write(RgnSteeringEllipse.firstAxis(ellipse), value.ellipse().firstAxis());
            RgnSteeringEllipse.firstRadius(ellipse, value.ellipse().firstRadius());
            RgnSteeringEllipse.secondRadius(ellipse, value.ellipse().secondRadius());
            RgnSteeringExtendedComposition.ellipse(output, ellipse);
        }
        if (value.frame() != null) {
            RgnSteeringExtendedComposition.orbitFrame(output, frame(value.frame()));
        }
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
