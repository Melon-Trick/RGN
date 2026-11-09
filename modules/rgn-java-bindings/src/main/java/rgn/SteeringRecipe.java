// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;


import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.charset.StandardCharsets;
import java.util.Objects;
import java.util.Optional;
import rgn.GroundPlanner.Status;
import rgn.GroundExecution.ExecutionException;
import rgn.Steering.ExtendedComposition;
import rgn.Steering.ExtendedReport;
import rgn.Steering.Input;
import rgn.Steering.Issue;
import rgn.Steering.SpringSettings;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringRecipeInfo;
import rgn.internal.ffm.RgnSteeringRecipeInput;
import rgn.internal.ffm.RgnSteeringRecipeReport;
import rgn.internal.transport.NativeStatus;

/** Owned native axis recipe. Observations and physical admission remain per use.
 * Close explicitly on the creating thread; no native cleanup is delegated to GC.
 */
public final class SteeringRecipe implements AutoCloseable {
    /** Native payload and Java wire have independent caps; fixed owner/control sizes are reported. */
    public record Limits(long maximumKeyBytes, long maximumBytes, long maximumWireBytes, long work) {
        public Limits {
            if (maximumKeyBytes < 0 || maximumKeyBytes > Integer.MAX_VALUE
                || maximumBytes < 0 || maximumWireBytes < 0 || work < 0)
                throw new IllegalArgumentException("Invalid steering recipe limits");
        }
    }
    public record Axes(Optional<String> radial, Optional<String> tangential, Optional<String> linear,
                       Optional<String> normal, Optional<String> facing, Optional<String> drive,
                       boolean normalVelocity) {}
    public record Report(Status status, Issue issue, long work, long keyBytes, long residentBytes,
                         long peakBytes, long quotaControlBytes, long handleBytes, long wireBytes) {}
    public record Build(Report report, Optional<SteeringRecipe> recipe) {}

    private final Thread owner = Thread.currentThread();
    private final Axes axes;
    private final Report report;
    private MemorySegment handle;

    private SteeringRecipe(MemorySegment handle, Axes axes, Report report) {
        this.handle = handle;
        this.axes = axes;
        this.report = report;
    }

    public static Builder builder(Limits limits) {
        return new Builder(Objects.requireNonNull(limits));
    }

    /** Owned Java snapshot, readable after close; contains no borrowed native pointer. */
    public Axes axes() { return axes; }
    public Report report() { return report; }

    public ExtendedReport compose(Input input, ExtendedComposition observations) {
        return compose(input, observations, null);
    }

    /** Null role keys inherit from the recipe. Explicit keys must match.
     * Required observation blocks, epochs, settings and all native checks still apply.
     */
    public ExtendedReport compose(Input input, ExtendedComposition observations, SpringSettings spring) {
        requireOpen();
        return Steering.composeRecipe(handle, input, observations, spring);
    }

    /** Prepare a direct composition through the existing physical authority builder. */
    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request, SteeringPhase.Host host) {
        return preparePhase(request, host, null);
    }

    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request, SteeringPhase.Host host,
                                                   SteeringPhase.Boundary boundary) {
        requireOpen();
        return SteeringPhase.prepareRecipe(this, request, host, boundary);
    }

    MemorySegment handle() {
        requireOpen();
        return handle;
    }

    private void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("Steering recipe is closed");
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new IllegalStateException("Steering recipe belongs to another thread");
    }
    @Override public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            return;
        var status = NativeStatus.decode(RgnNative.rgnSteeringRecipeDestroy(handle));
        if (status != Status.READY)
            throw new ExecutionException(status, null);
        handle = MemorySegment.NULL;
    }

    /** Setup values only: all axis validation, quota ownership and publication run in C++. */
    public static final class Builder {
        private final Limits limits;
        private final Thread owner = Thread.currentThread();
        private String radial, tangential, linear, normal, facing, drive;
        private boolean normalVelocity, sealed;
        private Builder(Limits limits) { this.limits = limits; }
        private void requireSetup() {
            if (Thread.currentThread() != owner || sealed)
                throw new IllegalStateException("Steering recipe builder is closed or on another thread");
        }
        public Builder radial(String key) { requireSetup(); radial = Objects.requireNonNull(key); return this; }
        public Builder tangential(String key) { requireSetup(); tangential = Objects.requireNonNull(key); return this; }
        public Builder linear(String key) { requireSetup(); linear = Objects.requireNonNull(key); return this; }
        public Builder normal(String key) { requireSetup(); normal = Objects.requireNonNull(key); return this; }
        public Builder facing(String key) { requireSetup(); facing = Objects.requireNonNull(key); return this; }
        public Builder drive(String key) { requireSetup(); drive = Objects.requireNonNull(key); return this; }
        public Builder normalVelocity() { requireSetup(); normalVelocity = true; return this; }

        public Build build() {
            requireSetup();
            sealed = true;
            try (var arena = Arena.ofConfined()) {
                var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
                try {
                    var input = RgnSteeringRecipeInput.allocate(wire);
                    RgnSteeringRecipeInput.radial(input, key(wire, radial));
                    RgnSteeringRecipeInput.tangential(input, key(wire, tangential));
                    RgnSteeringRecipeInput.linear(input, key(wire, linear));
                    RgnSteeringRecipeInput.normal(input, key(wire, normal));
                    RgnSteeringRecipeInput.facing(input, key(wire, facing));
                    RgnSteeringRecipeInput.drive(input, key(wire, drive));
                    RgnSteeringRecipeInput.normalVelocity(input, normalVelocity ? 1 : 0);
                    RgnSteeringRecipeInput.maximumKeyBytes(input, limits.maximumKeyBytes());
                    RgnSteeringRecipeInput.maximumBytes(input, limits.maximumBytes());
                    RgnSteeringRecipeInput.work(input, limits.work());
                    var output = RgnSteeringRecipeReport.allocate(wire);
                    var address = wire.allocate(ValueLayout.ADDRESS);
                    // Reserve the inspection buffer before publication: a wire refusal
                    // cannot strand a successfully allocated native owner.
                    var info = RgnSteeringRecipeInfo.allocate(wire);
                    var status = NativeStatus.decode(RgnNative.rgnSteeringRecipeCreate(input, address, output));
                    var nativeHandle = address.get(ValueLayout.ADDRESS, 0);
                    try {
                        var report = new Report(status, Issue.fromWire(RgnSteeringRecipeReport.issue(output)),
                            RgnSteeringRecipeReport.work(output), RgnSteeringRecipeReport.keyBytes(output),
                            RgnSteeringRecipeReport.residentBytes(output), RgnSteeringRecipeReport.peakBytes(output),
                            RgnSteeringRecipeReport.quotaControlBytes(output), RgnSteeringRecipeReport.handleBytes(output),
                            wire.used());
                        if (status != Status.READY)
                            return new Build(report, Optional.empty());
                        var inspected = NativeStatus.decode(RgnNative.rgnSteeringRecipeInspect(nativeHandle, info));
                        if (inspected != Status.READY)
                            throw new ExecutionException(inspected, null);
                        var remaining = new long[]{limits.maximumKeyBytes()};
                        var axes = new Axes(readKey(RgnSteeringRecipeInfo.radial(info), remaining),
                            readKey(RgnSteeringRecipeInfo.tangential(info), remaining),
                            readKey(RgnSteeringRecipeInfo.linear(info), remaining),
                            readKey(RgnSteeringRecipeInfo.normal(info), remaining),
                            readKey(RgnSteeringRecipeInfo.facing(info), remaining),
                            readKey(RgnSteeringRecipeInfo.drive(info), remaining),
                            RgnSteeringRecipeInfo.normalVelocity(info) != 0);
                        return new Build(report, Optional.of(new SteeringRecipe(nativeHandle, axes, report)));
                    } catch (RuntimeException | Error failure) {
                        if (status == Status.READY) {
                            var cleanup = NativeStatus.decode(RgnNative.rgnSteeringRecipeDestroy(nativeHandle));
                            if (cleanup != Status.READY)
                                failure.addSuppressed(new ExecutionException(cleanup, null));
                        }
                        throw failure;
                    }
                } catch (SteeringWire.Failure failure) {
                    return new Build(new Report(failure.status, failure.issue, 0, 0, 0, 0, 0, 0, wire.used()),
                        Optional.empty());
                }
            }
        }
        private static MemorySegment key(SteeringWire wire, String key) {
            if (key == null)
                return MemorySegment.NULL;
            var output = RgnSteeringKey.allocate(wire);
            wire.writeKey(output, key, true);
            return output;
        }
        private static Optional<String> readKey(MemorySegment value, long[] remaining) {
            long bytes = RgnSteeringKey.bytes(value);
            var data = RgnSteeringKey.data(value);
            if (bytes == 0 && data.equals(MemorySegment.NULL))
                return Optional.empty();
            if (bytes <= 0 || bytes > remaining[0] || data.equals(MemorySegment.NULL))
                throw new LinkageError("Invalid native recipe inspection");
            remaining[0] -= bytes;
            return Optional.of(new String(data.reinterpret(bytes).toArray(ValueLayout.JAVA_BYTE),
                                          StandardCharsets.UTF_8));
        }
    }
}
