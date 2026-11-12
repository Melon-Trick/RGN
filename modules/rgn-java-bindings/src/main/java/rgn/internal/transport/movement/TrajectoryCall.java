// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.movement;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.internal.ffm.RgnAnchorBoundary;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnHostMovementSample;
import rgn.internal.ffm.RgnMovementCheck;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnTrajectoryInfo;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.search.SearchCallback;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementTrajectory.AnchorBoundary;
import rgn.movement.MovementTrajectory.Check;
import rgn.movement.MovementTrajectory.Coverage;
import rgn.movement.MovementTrajectory.Detail;
import rgn.movement.MovementTrajectory.Query;
import rgn.movement.MovementTrajectory.Refusal;
import rgn.movement.MovementTrajectory.Sample;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Revision;
import rgn.support.Status;

/** Callback-owned slots, not an owner of a model, trajectory or execution authority. */
public final class TrajectoryCall extends SearchCallback {
    private final MemorySegment info, sample, bounds, boundary, check, detail;
    private final Revision source, model;
    private final long body;
    private final double duration;
    private final MovementTrajectory view = new View();
    private static long wireBytes() {
        // Fixed records plus SearchCallback's two technical slots: O(1) requested
        // wire bytes and objects, no per-query slot growth. Arena/VM metadata,
        // native query scratch and host-owned allocations are separate costs.
        return ValueLayout.JAVA_LONG.byteSize() + ValueLayout.ADDRESS.byteSize() +
            RgnTrajectoryInfo.sizeof() + RgnHostMovementSample.sizeof() + RgnBounds.sizeof() +
            RgnAnchorBoundary.sizeof() + RgnMovementCheck.sizeof() +
            ValueLayout.JAVA_INT.byteSize();
    }
    public TrajectoryCall(long token) {
        super(token, wireBytes());
        boolean initialized = false;
        try {
            info = RgnTrajectoryInfo.allocate(payload());
            sample = RgnHostMovementSample.allocate(payload());
            bounds = RgnBounds.allocate(payload());
            boundary = RgnAnchorBoundary.allocate(payload());
            check = RgnMovementCheck.allocate(payload());
            detail = payload().allocate(ValueLayout.JAVA_INT);
            var status = NativeStatus.decode(RgnNative.rgnTrajectoryInspect(token, info));
            if (status != Status.READY)
                throw new SearchException(status);
            source = GeometryWire.revision(RgnTrajectoryInfo.source(info));
            model = GeometryWire.revision(RgnTrajectoryInfo.model(info));
            body = RgnTrajectoryInfo.body(info);
            duration = RgnTrajectoryInfo.duration(info);
            initialized = true;
        } finally {
            if (!initialized)
                close();
        }
    }
    public MovementTrajectory view() {
        active();
        return view;
    }
    private static boolean flag(int value) {
        if (value != 0 && value != 1)
            throw new LinkageError("Invalid movement presence flag");
        return value != 0;
    }
    private static Detail detail(int code) {
        if (code == RgnNative.rgnTrajectoryUnavailable())
            return Detail.UNAVAILABLE;
        if (code == RgnNative.rgnTrajectoryReady())
            return Detail.READY;
        if (code == RgnNative.rgnTrajectoryRefused())
            return Detail.REFUSED;
        if (code == RgnNative.rgnTrajectoryUnsupported())
            return Detail.UNSUPPORTED;
        if (code == RgnNative.rgnTrajectoryInvalidInput())
            return Detail.INVALID_INPUT;
        if (code == RgnNative.rgnTrajectoryInvalidSettings())
            return Detail.INVALID_SETTINGS;
        if (code == RgnNative.rgnTrajectoryStale())
            return Detail.STALE;
        if (code == RgnNative.rgnTrajectoryWorkLimit())
            return Detail.WORK_LIMIT;
        if (code == RgnNative.rgnTrajectoryMemoryLimit())
            return Detail.MEMORY_LIMIT;
        if (code == RgnNative.rgnTrajectoryAllocationFailure())
            return Detail.ALLOCATION_FAILURE;
        if (code == RgnNative.rgnTrajectoryCallbackFailure())
            return Detail.CALLBACK_FAILURE;
        if (code == RgnNative.rgnTrajectoryNumericRange())
            return Detail.NUMERIC_RANGE;
        if (code == RgnNative.rgnTrajectoryMissingData())
            return Detail.MISSING_DATA;
        if (code == RgnNative.rgnTrajectoryPhaseLimit())
            return Detail.PHASE_LIMIT;
        throw new LinkageError("Unknown native movement detail: " + code);
    }
    private static Refusal refusal(int code) {
        if (code == RgnNative.rgnMovementRefusalNone())
            return Refusal.NONE;
        if (code == RgnNative.rgnMovementRefusalDuration())
            return Refusal.DURATION;
        if (code == RgnNative.rgnMovementRefusalRange())
            return Refusal.RANGE;
        if (code == RgnNative.rgnMovementRefusalVelocity())
            return Refusal.VELOCITY;
        if (code == RgnNative.rgnMovementRefusalAcceleration())
            return Refusal.ACCELERATION;
        if (code == RgnNative.rgnMovementRefusalLaunch())
            return Refusal.LAUNCH;
        if (code == RgnNative.rgnMovementRefusalLanding())
            return Refusal.LANDING;
        if (code == RgnNative.rgnMovementRefusalSupport())
            return Refusal.SUPPORT;
        if (code == RgnNative.rgnMovementRefusalCollision())
            return Refusal.COLLISION;
        if (code == RgnNative.rgnMovementRefusalCapability())
            return Refusal.CAPABILITY;
        if (code == RgnNative.rgnMovementRefusalCoverage())
            return Refusal.COVERAGE;
        if (code == RgnNative.rgnMovementRefusalEndpoint())
            return Refusal.ENDPOINT;
        throw new LinkageError("Unknown native movement refusal: " + code);
    }
    private static Coverage coverage(int code) {
        if (code == RgnNative.rgnMovementEndpoints())
            return Coverage.ENDPOINTS;
        if (code == RgnNative.rgnMovementWhole())
            return Coverage.WHOLE_MOVEMENT;
        throw new LinkageError("Unknown native movement coverage: " + code);
    }
    private Query<Sample> sample(double time) {
        active();
        pause();
        try {
            var status =
                NativeStatus.decode(RgnNative.rgnTrajectorySample(token(), time, sample, detail));
            var value = Optional.<Sample>empty();
            if (status == Status.READY) {
                var state = GeometryWire.state(RgnHostMovementSample.state(sample));
                boolean contact = flag(RgnHostMovementSample.hasContact(sample));
                if (!contact && state.support().isPresent())
                    throw new LinkageError("Support without a contact prediction");
                value = Optional.of(new Sample(
                    state, GeometryWire.point(RgnHostMovementSample.acceleration(sample)),
                    contact));
            }
            return new Query<>(status, detail(detail.get(ValueLayout.JAVA_INT, 0)), value);
        } finally {
            resume();
        }
    }
    private Query<Bounds> bounds(double begin, double end) {
        active();
        pause();
        try {
            var status = NativeStatus.decode(
                RgnNative.rgnTrajectoryBounds(token(), begin, end, bounds, detail));
            return new Query<>(status, detail(detail.get(ValueLayout.JAVA_INT, 0)),
                               status == Status.READY ? Optional.of(GeometryWire.bounds(bounds))
                                                      : Optional.empty());
        } finally {
            resume();
        }
    }
    private Query<Check> check(AnchorBoundary value) {
        active();
        GeometryWire.write(RgnAnchorBoundary.center(boundary), value.center());
        RgnAnchorBoundary.radius(boundary, value.radius());
        RgnAnchorBoundary.maximumSubdivision(boundary, value.maximumSubdivision());
        GeometryWire.write(RgnAnchorBoundary.source(boundary), value.source());
        pause();
        try {
            var status =
                NativeStatus.decode(RgnNative.rgnTrajectoryCheckBoundary(token(), boundary, check));
            var proof =
                flag(RgnMovementCheck.hasCheck(check))
                    ? Optional.of(new Check(refusal(RgnMovementCheck.refusal(check)),
                                            coverage(RgnMovementCheck.coverage(check)),
                                            GeometryWire.revision(RgnMovementCheck.source(check))))
                    : Optional.<Check>empty();
            return new Query<>(status, detail(RgnMovementCheck.detail(check)), proof);
        } finally {
            resume();
        }
    }
    private final class View implements MovementTrajectory {
        @Override
        public Revision source() {
            active();
            return source;
        }
        @Override
        public Revision model() {
            active();
            return model;
        }
        @Override
        public long body() {
            active();
            return body;
        }
        @Override
        public double duration() {
            active();
            return duration;
        }
        @Override
        public Query<Sample> sample(double time) {
            return TrajectoryCall.this.sample(time);
        }
        @Override
        public Query<Bounds> bounds(double begin, double end) {
            return TrajectoryCall.this.bounds(begin, end);
        }
        @Override
        public Query<Check> checkAnchorBoundary(AnchorBoundary boundary) {
            return check(boundary);
        }
        @Override
        public long remainingWork() {
            return TrajectoryCall.this.remainingWork();
        }
        @Override
        public boolean consume(long credits) {
            return TrajectoryCall.this.consume(credits);
        }
        @Override
        public MemorySegment allocate(long bytes, long alignment) {
            return TrajectoryCall.this.allocate(bytes, alignment);
        }
    }
}
