// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.steering;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringAlgorithm;
import rgn.internal.ffm.RgnSteeringAlgorithmDefinition;
import rgn.internal.ffm.RgnSteeringExtendedReport;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringRegistryInput;
import rgn.internal.ffm.RgnSteeringRegistryReport;
import rgn.internal.ffm.RgnSteeringReport;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.NativeSteeringRecipe;
import rgn.internal.transport.steering.NativeSteeringProgram;
import rgn.internal.transport.steering.SteeringAlgorithmWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.steering.SteeringProgramWire;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRegistry;
import rgn.support.Status;

/** Owns only ABI lifetime and diagnostics; registry calculations and quotas remain native. */
public final class NativeSteeringRegistry implements SteeringRegistry {
    private final Thread owner = Thread.currentThread();
    private final Limits limits;
    // Explicit empty capacity: ensureCapacity(1) must allocate before publication;
    // ArrayList's default-capacity constructor can defer that allocation until add.
    private final ArrayList<Arena> stubs = new ArrayList<>(0);
    private MemorySegment handle;
    private Report latest;
    private boolean busy, inCallback;
    private Throwable callbackFailure;

    private NativeSteeringRegistry(MemorySegment handle, Limits limits, Report report) {
        this.handle = handle;
        this.limits = limits;
        latest = report;
    }

    public static Build create(Limits limits) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
            try {
                var input = RgnSteeringRegistryInput.allocate(wire);
                RgnSteeringRegistryInput.maximumStrategies(input, limits.maximumStrategies());
                RgnSteeringRegistryInput.maximumKeyBytes(input, limits.maximumKeyBytes());
                RgnSteeringRegistryInput.work(input, limits.work());
                var output = RgnSteeringRegistryReport.allocate(wire);
                var address = wire.allocate(ValueLayout.ADDRESS);
                var status = NativeStatus.decode(
                    RgnNative.rgnSteeringRegistryCreate(input, address, output));
                var handle = address.get(ValueLayout.ADDRESS, 0);
                boolean transferred = false;
                try {
                    var report = report(status, output, wire.used());
                    if (status != Status.READY)
                        return new Build(report, Optional.empty());
                    if (handle.address() == 0)
                        throw new LinkageError("RGN returned no registry handle");
                    var result = new Build(
                        report, Optional.of(new NativeSteeringRegistry(handle, limits, report)));
                    transferred = true;
                    return result;
                } finally {
                    if (!transferred && handle.address() != 0)
                        RgnNative.rgnSteeringRegistryDestroy(handle);
                }
            } catch (SteeringWire.Failure refusal) {
                return new Build(new Report(refusal.status, 0, 0, 0, 0, wire.used()),
                                 Optional.empty());
            }
        }
    }

    private static Report report(Status status, MemorySegment output, long wireBytes) {
        return new Report(status, RgnSteeringRegistryReport.strategies(output),
                          RgnSteeringRegistryReport.keyBytes(output),
                          RgnSteeringRegistryReport.work(output),
                          RgnSteeringRegistryReport.handleBytes(output), wireBytes);
    }
    private Report refusal(Status status, long wireBytes) {
        return new Report(status, latest.strategies(), latest.keyBytes(), latest.work(),
                          latest.handleBytes(), wireBytes);
    }
    private Report capture(Status status, MemorySegment output, long wireBytes) {
        // Pre-entry refusals have no native inspection. Retain the last known
        // setup snapshot instead of reporting zero registrations for a live owner.
        if (RgnSteeringRegistryReport.handleBytes(output) == 0)
            return refusal(status, wireBytes);
        latest = report(status, output, wireBytes);
        return latest;
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Steering registry belongs to another thread");
    }
    private void requireOpen() {
        requireOwner();
        if (handle.address() == 0)
            throw new IllegalStateException("Steering registry is closed");
    }

    private static int axis(Axis axis) {
        return switch (axis) {
            case LINEAR -> RgnNative.rgnSteeringAxisLinear();
            case RADIAL -> RgnNative.rgnSteeringAxisRadial();
            case TANGENTIAL -> RgnNative.rgnSteeringAxisTangential();
            case ANGULAR -> RgnNative.rgnSteeringAxisAngular();
            case NORMAL -> RgnNative.rgnSteeringAxisNormal();
            case DRIVE -> RgnNative.rgnSteeringAxisDrive();
        };
    }

    @Override
    public Report add(String key, Axis axis, SteeringAlgorithm algorithm,
                      SteeringAlgorithm.Validator validator) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(axis);
        Objects.requireNonNull(algorithm);
        try (var access = borrow(this); var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
            var candidate = Arena.ofConfined();
            boolean retained = false;
            try {
                var name = RgnSteeringKey.allocate(wire);
                // This owner's key cap counts retained native storage, not the
                // syntactic length of an individual wire key. Bound encoding by
                // the wire grant; let C report its cumulative storage refusal.
                if (key.length() > limits.maximumWireBytes() - wire.used())
                    throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Steering.Issue.NONE);
                wire.writeKey(name, key, true, Long.MAX_VALUE);
                var definition = RgnSteeringAlgorithmDefinition.allocate(wire);
                RgnSteeringAlgorithmDefinition.axis(definition, axis(axis));
                RgnSteeringAlgorithmDefinition.calculate(
                    definition,
                    RgnSteeringAlgorithm.allocate(
                        (user, input, settings, token, output)
                            -> invoke(algorithm, validator, false, input, settings, token, output),
                        candidate));
                if (validator != null)
                    RgnSteeringAlgorithmDefinition.validate(
                        definition,
                        RgnSteeringAlgorithm.allocate((user, input, settings, token, output)
                                                          -> invoke(algorithm, validator, true,
                                                                    input, settings, token, output),
                                                      candidate));
                var output = RgnSteeringRegistryReport.allocate(wire);
                // N successful entries: O(N) retained stub owners. Reserve the Java
                // array before C publication (amortized O(1), growth O(N)); adopt
                // without allocation before decoding diagnostics. Keys/algorithms
                // and native map/allocator costs are accounted separately.
                stubs.ensureCapacity(Math.addExact(stubs.size(), 1));
                int code =
                    RgnNative.rgnSteeringRegistryAdd(access.handle(), name, definition, output);
                if (code == RgnNative.rgnReady()) {
                    stubs.add(candidate);
                    retained = true;
                }
                return capture(NativeStatus.decode(code), output, wire.used());
            } catch (SteeringWire.Failure refusal) {
                return refusal(refusal.status, wire.used());
            } finally {
                if (!retained)
                    candidate.close();
            }
        }
    }

    private int invoke(SteeringAlgorithm algorithm, SteeringAlgorithm.Validator validator,
                       boolean validation, MemorySegment input, MemorySegment settings, long token,
                       MemorySegment output) {
        try {
            requireOpen();
            if (inCallback)
                return RgnNative.rgnReentrant();
            inCallback = true;
            try {
                return SteeringAlgorithmWire.invoke(algorithm, validator, validation, input,
                                                    settings, token, output,
                                                    limits.maximumCallbackBytes(), error -> {
                                                        if (callbackFailure == null)
                                                            callbackFailure = error;
                                                    });
            } finally {
                inCallback = false;
            }
        } catch (Throwable error) {
            if (callbackFailure == null)
                callbackFailure = error;
            return RgnNative.rgnCallbackFailure();
        }
    }

    @Override
    public Report inspect() {
        try (var access = borrow(this); var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                var output = RgnSteeringRegistryReport.allocate(wire);
                return capture(NativeStatus.decode(
                                   RgnNative.rgnSteeringRegistryInspect(access.handle(), output)),
                               output, wire.used());
            } catch (SteeringWire.Failure refusal) {
                return refusal(refusal.status, wire.used());
            }
        }
    }

    private Evaluation evaluation(Steering.ExtendedReport result) {
        return new Evaluation(result, Optional.ofNullable(callbackFailure));
    }
    private Evaluation preference(Steering.Report report) {
        return evaluation(new Steering.ExtendedReport(report, false, OptionalDouble.empty()));
    }

    @Override
    public Evaluation evaluate(Steering.Input input, List<Steering.Term> terms,
                               Steering.SpringSettings spring) {
        Objects.requireNonNull(terms);
        try (var access = borrow(this)) {
            callbackFailure = null;
            int count = terms.size();
            if (count > input.limits().maximumTerms())
                return preference(
                    SteeringWire.refusal(Status.MEMORY_LIMIT, Steering.Issue.TERM_LIMIT, 0));
            return SteeringWire.withWire(input, (wire, request) -> {
                var output = RgnSteeringReport.allocate(wire);
                var values = wire.terms(terms, count);
                var status = NativeStatus.decode(RgnNative.rgnSteeringRegistryEvaluate(
                    access.handle(), request, values, count,
                    spring == null ? MemorySegment.NULL : wire.springSettings(spring), output));
                return preference(SteeringWire.report(status, output, wire.used()));
            }, this::preference);
        }
    }
    @Override
    public Evaluation compose(Steering.Input input, Steering.ExtendedComposition composition,
                              Steering.SpringSettings spring) {
        Objects.requireNonNull(composition);
        try (var access = borrow(this)) {
            callbackFailure = null;
            return SteeringWire.withWire(input, (wire, request) -> {
                var output = RgnSteeringExtendedReport.allocate(wire);
                var status = NativeStatus.decode(RgnNative.rgnSteeringRegistryCompose(
                    access.handle(), request, wire.extendedComposition(composition),
                    spring == null ? MemorySegment.NULL : wire.springSettings(spring), output));
                return evaluation(SteeringWire.readExtended(status, output, wire.used()));
            }, this::preference);
        }
    }
    @Override
    public Evaluation compose(SteeringRecipe recipe, Steering.Input input,
                              Steering.ExtendedComposition observations,
                              Steering.SpringSettings spring) {
        Objects.requireNonNull(observations);
        try (var access = borrow(this); var selected = NativeSteeringRecipe.borrow(recipe)) {
            callbackFailure = null;
            return SteeringWire.withWire(input, (wire, request) -> {
                var output = RgnSteeringExtendedReport.allocate(wire);
                var status = NativeStatus.decode(RgnNative.rgnSteeringRegistryComposeRecipe(
                    access.handle(), selected.handle(), request,
                    wire.extendedComposition(observations),
                    spring == null ? MemorySegment.NULL : wire.springSettings(spring), output));
                return evaluation(SteeringWire.readExtended(status, output, wire.used()));
            }, this::preference, true);
        }
    }

    public static Borrow borrow(SteeringRegistry registry) {
        if (!(registry instanceof NativeSteeringRegistry nativeRegistry))
            throw new IllegalArgumentException("An RGN-built steering registry is required");
        return new Borrow(nativeRegistry);
    }

    @Override
    public SteeringProgram.Evaluation compose(SteeringProgram program, Steering.Input input,
                                              SteeringProgram.ObservationSource source,
                                              Steering.SpringSettings spring) {
        try (var access = borrow(this); var selected = NativeSteeringProgram.borrow(program)) {
            callbackFailure = null;
            var evaluated = SteeringProgramWire.compose(selected.handle(), input, source, spring,
                                                        access.handle());
            return evaluated.callbackFailure().isPresent() || callbackFailure == null
                ? evaluated
                : new SteeringProgram.Evaluation(evaluated.preference(), evaluated.branch(),
                                                 Optional.of(callbackFailure));
        }
    }
    public static final class Borrow implements AutoCloseable {
        private NativeSteeringRegistry registry;
        private Borrow(NativeSteeringRegistry registry) {
            registry.requireOpen();
            if (registry.busy || registry.inCallback)
                throw new RegistryException(Status.REENTRANT);
            this.registry = registry;
            registry.busy = true;
        }
        public MemorySegment handle() {
            return active().handle;
        }
        private NativeSteeringRegistry active() {
            if (registry == null)
                throw new IllegalStateException("Steering registry borrow has ended");
            registry.requireOpen();
            return registry;
        }
        public boolean isFor(SteeringRegistry candidate) {
            return active() == candidate;
        }
        public void clearFailure() {
            active().callbackFailure = null;
        }
        public Throwable callbackFailure() {
            return active().callbackFailure;
        }
        @Override
        public void close() {
            if (registry == null)
                return;
            registry.requireOwner();
            registry.busy = false;
            registry = null;
        }
    }

    @Override
    public void close() {
        requireOwner();
        if (handle.address() == 0)
            return;
        if (busy || inCallback)
            throw new RegistryException(Status.REENTRANT);
        var status = NativeStatus.decode(RgnNative.rgnSteeringRegistryDestroy(handle));
        if (status != Status.READY)
            throw new RegistryException(status);
        handle = MemorySegment.NULL;
        for (var arena : stubs)
            arena.close();
        stubs.clear();
        stubs.trimToSize();
        callbackFailure = null;
    }
}
