// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.charset.StandardCharsets;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringRecipeInfo;
import rgn.internal.ffm.RgnSteeringRecipeInput;
import rgn.internal.ffm.RgnSteeringRecipeReport;
import rgn.internal.transport.NativeStatus;
import rgn.internal.runtime.steering.NativeSteeringRegistry;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Status;

/** Internal native owner; the public contract never exposes its token. */
public final class NativeSteeringRecipe implements SteeringRecipe {
    private final Thread owner = Thread.currentThread();
    private final Axes axes;
    private final Report report;
    private MemorySegment handle;
    private boolean borrowed;

    private NativeSteeringRecipe(MemorySegment handle, Axes axes, Report report) {
        this.handle = handle;
        this.axes = axes;
        this.report = report;
    }

    /** Owned Java snapshot, readable after close; contains no borrowed native pointer. */
    @Override
    public Axes axes() {
        return axes;
    }
    @Override
    public Report report() {
        return report;
    }

    @Override
    public ExtendedReport compose(Input input, ExtendedComposition observations) {
        return compose(input, observations, null);
    }

    /** Null role keys inherit from the recipe. Explicit keys must match.
     * Required observation blocks, epochs, settings and all native checks still apply.
     */
    @Override
    public ExtendedReport compose(Input input, ExtendedComposition observations,
                                  SpringSettings spring) {
        try (var access = borrow(this)) {
            return SteeringWire.composeRecipe(access.handle(), input, observations, spring);
        } catch (ExecutionException refused) {
            if (refused.status() != Status.REENTRANT)
                throw refused;
            return new ExtendedReport(new Steering.Report(Status.REENTRANT, Steering.Issue.NONE,
                                                          Optional.empty(), Optional.empty(),
                                                          Optional.empty(), Optional.empty(), 0, 0,
                                                          0, 0),
                                      false, OptionalDouble.empty());
        }
    }

    /** Prepare a direct composition through the existing physical authority builder. */
    @Override
    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request,
                                                  SteeringPhase.Host host) {
        return preparePhase(request, host, null);
    }

    @Override
    public SteeringPhase.Preparation preparePhase(SteeringPhase.Request request,
                                                  SteeringPhase.Host host,
                                                  SteeringPhase.Boundary boundary) {
        requireOpen();
        return SteeringPhase.prepareRecipe(this, request, host, boundary);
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
    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            return;
        if (borrowed)
            throw new ExecutionException(Status.REENTRANT, null);
        var status = NativeStatus.decode(RgnNative.rgnSteeringRecipeDestroy(handle));
        if (status != Status.READY)
            throw new ExecutionException(status, null);
        handle = MemorySegment.NULL;
    }

    /** O(1) scoped pin, fixed Java storage, no new C owner/map/payload.
     * Holds through encoding and synchronous callbacks; native work/VM costs are separate. */
    public static Borrow borrow(SteeringRecipe recipe) {
        if (!(recipe instanceof NativeSteeringRecipe owner))
            throw new IllegalArgumentException("An RGN-built steering recipe is required");
        return new Borrow(owner);
    }

    /** Null means no resource and allocates no scope; try-with-resources accepts it. */
    public static Borrow borrowOptional(SteeringRecipe recipe) {
        return recipe == null ? null : borrow(recipe);
    }

    /** Independent fixed handle; payload/inspection snapshot are shared, not rebuilt.
     * The returned owner must close on this thread. No persistent pin on the input. */
    public static NativeSteeringRecipe share(SteeringRecipe recipe, long maximumWireBytes) {
        try (var access = borrow(recipe); var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, maximumWireBytes, 0);
            var output = wire.allocate(ValueLayout.ADDRESS);
            var status =
                NativeStatus.decode(RgnNative.rgnSteeringRecipeShare(access.handle(), output));
            if (status != Status.READY)
                throw new ExecutionException(status, null);
            var handle = output.get(ValueLayout.ADDRESS, 0);
            if (handle.equals(MemorySegment.NULL))
                throw new LinkageError("RGN returned no shared recipe handle");
            try {
                var source = (NativeSteeringRecipe)recipe;
                return new NativeSteeringRecipe(handle, source.axes, source.report);
            } catch (RuntimeException | Error failure) {
                RgnNative.rgnSteeringRecipeDestroy(handle);
                throw failure;
            }
        }
    }

    public static final class Borrow implements AutoCloseable {
        private NativeSteeringRecipe recipe;
        private Borrow(NativeSteeringRecipe recipe) {
            recipe.requireOpen();
            if (recipe.borrowed)
                throw new ExecutionException(Status.REENTRANT, null);
            this.recipe = recipe;
            recipe.borrowed = true;
        }
        public MemorySegment handle() {
            if (recipe == null)
                throw new IllegalStateException("Steering recipe borrow has ended");
            recipe.requireOwner();
            return recipe.handle;
        }
        @Override
        public void close() {
            if (recipe == null)
                return;
            recipe.requireOwner();
            recipe.borrowed = false;
            recipe = null;
        }
    }

    public static Build create(Limits limits, String radial, String tangential, String linear,
                               String normal, String facing, String drive, boolean normalVelocity) {
        return create(limits, radial, tangential, linear, normal, facing, drive, normalVelocity,
                      MemorySegment.NULL);
    }
    public static Build create(Limits limits, String radial, String tangential, String linear,
                               String normal, String facing, String drive, boolean normalVelocity,
                               SteeringRegistry registry) {
        try (var access = NativeSteeringRegistry.borrow(registry)) {
            return create(limits, radial, tangential, linear, normal, facing, drive, normalVelocity,
                          access.handle());
        }
    }
    private static Build create(Limits limits, String radial, String tangential, String linear,
                                String normal, String facing, String drive, boolean normalVelocity,
                                MemorySegment registry) {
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
                var status = NativeStatus.decode(RgnNative.rgnSteeringRecipeCreateWithRegistry(
                    input, registry, address, output));
                var nativeHandle = address.get(ValueLayout.ADDRESS, 0);
                try {
                    var report = new Report(
                        status, SteeringWire.issue(RgnSteeringRecipeReport.issue(output)),
                        RgnSteeringRecipeReport.work(output),
                        RgnSteeringRecipeReport.keyBytes(output),
                        RgnSteeringRecipeReport.residentBytes(output),
                        RgnSteeringRecipeReport.peakBytes(output),
                        RgnSteeringRecipeReport.quotaControlBytes(output),
                        RgnSteeringRecipeReport.handleBytes(output), wire.used());
                    if (status != Status.READY)
                        return new Build(report, Optional.empty());
                    var inspected =
                        NativeStatus.decode(RgnNative.rgnSteeringRecipeInspect(nativeHandle, info));
                    if (inspected != Status.READY)
                        throw new ExecutionException(inspected, null);
                    var remaining = new long[] {limits.maximumKeyBytes()};
                    var axes = new Axes(readKey(RgnSteeringRecipeInfo.radial(info), remaining),
                                        readKey(RgnSteeringRecipeInfo.tangential(info), remaining),
                                        readKey(RgnSteeringRecipeInfo.linear(info), remaining),
                                        readKey(RgnSteeringRecipeInfo.normal(info), remaining),
                                        readKey(RgnSteeringRecipeInfo.facing(info), remaining),
                                        readKey(RgnSteeringRecipeInfo.drive(info), remaining),
                                        RgnSteeringRecipeInfo.normalVelocity(info) != 0);
                    return new Build(
                        report, Optional.of(new NativeSteeringRecipe(nativeHandle, axes, report)));
                } catch (RuntimeException | Error failure) {
                    if (status == Status.READY) {
                        var cleanup =
                            NativeStatus.decode(RgnNative.rgnSteeringRecipeDestroy(nativeHandle));
                        if (cleanup != Status.READY)
                            failure.addSuppressed(new ExecutionException(cleanup, null));
                    }
                    throw failure;
                }
            } catch (SteeringWire.Failure failure) {
                return new Build(
                    new Report(failure.status, failure.issue, 0, 0, 0, 0, 0, 0, wire.used()),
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
