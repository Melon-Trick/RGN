// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.internal.ffm.RgnAgentWorldInput;
import rgn.internal.ffm.RgnAgentWorldBindings;
import rgn.internal.ffm.RgnHostMovementRequest;
import rgn.internal.ffm.RgnMovementCatalogueInput;
import rgn.internal.ffm.RgnMovementCatalogueRow;
import rgn.internal.ffm.RgnMovementConfigurationReport;
import rgn.internal.ffm.RgnMovementDefinition;
import rgn.internal.ffm.RgnMovementDescription;
import rgn.internal.ffm.RgnMovementGeneration;
import rgn.internal.ffm.RgnMovementLookup;
import rgn.internal.ffm.RgnMovementNodeResult;
import rgn.internal.ffm.RgnMovementSourceCallbacks;
import rgn.internal.ffm.RgnMovementSourceDescribe;
import rgn.internal.ffm.RgnMovementSourceExpand;
import rgn.internal.ffm.RgnMovementSourceState;
import rgn.internal.ffm.RgnMovementTransition;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationCompositionReport;
import rgn.internal.ffm.RgnNavigationContextLimits;
import rgn.internal.ffm.RgnNavigationContextReport;
import rgn.internal.ffm.RgnNavigationProfileAssembly;
import rgn.internal.ffm.RgnNavigationProfileInput;
import rgn.internal.ffm.RgnNavigationProfileOptions;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSearchRevision;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnValidatePhase;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.movement.catalogue.MovementCatalogue.Declared;
import rgn.MovementCatalogueFfmContract.Catalogue;
import rgn.support.Revision;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static rgn.MovementSourceContract.CATALOGUE_LIMITS;
import static rgn.MovementSourceContract.CATALOGUE_REVISION;
import static rgn.MovementSourceContract.INITIAL;
import static rgn.MovementSourceContract.TERMINAL;
import static rgn.MovementSourceContract.catalogueEntries;

/** Generated protocol only. The public source facade and observed execution are separate lots. */
public final class MovementSourceFfmContract {
    private static final long WORK = 10_000_000;
    private static final long GOAL = Long.MIN_VALUE + 7, ACTION = Long.MIN_VALUE + 91;
    private MovementSourceFfmContract() {}
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    private static Catalogue catalogue() {
        try (var call = Arena.ofConfined()) {
            var entries = catalogueEntries();
            var rows = RgnMovementCatalogueRow.allocateArray(entries.size(), call);
            for (int i = 0; i < entries.size(); ++i) {
                var entry = entries.get(i);
                var row = RgnMovementCatalogueRow.asSlice(rows, i);
                var key = RgnMovementCatalogueRow.key(row);
                var bytes = call.allocateFrom(entry.key());
                RgnSteeringKey.data(key, bytes);
                RgnSteeringKey.bytes(key, bytes.byteSize() - 1);
                var definition = RgnMovementCatalogueRow.definition(row);
                var declared = (Declared)entry.definition();
                GeometryWire.write(RgnMovementDefinition.model(definition), declared.revision());
                var movement = declared.description();
                var fields = RgnMovementDescription.allocate(call);
                RgnMovementDescription.maximumSpeed(fields, movement.maximumSpeed());
                RgnMovementDescription.maximumAcceleration(fields, movement.maximumAcceleration());
                RgnMovementDescription.maximumRange(fields, movement.maximumRange());
                RgnMovementDescription.maximumDuration(fields, movement.maximumDuration());
                RgnMovementDescription.costPerSecond(fields, movement.costPerSecond());
                RgnMovementDescription.maximumControlAcceleration(
                    fields, movement.maximumControlAcceleration().orElseThrow());
                RgnMovementDescription.hasMaximumControlAcceleration(fields, 1);
                RgnMovementDescription.metric(fields, MovementWire.metric(movement.metric()));
                RgnMovementDescription.contact(fields, MovementWire.contact(movement.contact()));
                RgnMovementDescription.endpoints(fields,
                                                 MovementWire.endpoints(movement.endpoints()));
                RgnMovementDefinition.description(definition, fields);
                var generation = RgnMovementCatalogueRow.generation(row);
                RgnMovementGeneration.maximumDistance(generation,
                                                      entry.generation().maximumDistance());
                var durations = entry.generation()
                                    .durations()
                                    .stream()
                                    .mapToDouble(Double::doubleValue)
                                    .toArray();
                RgnMovementGeneration.durations(generation,
                                                call.allocateFrom(JAVA_DOUBLE, durations));
                RgnMovementGeneration.durationCount(generation, durations.length);
            }
            var input = RgnMovementCatalogueInput.allocate(call);
            GeometryWire.write(RgnMovementCatalogueInput.revision(input), CATALOGUE_REVISION);
            RgnMovementCatalogueInput.entries(input, rows);
            RgnMovementCatalogueInput.entryCount(input, entries.size());
            RgnMovementCatalogueInput.maximumEntries(input, CATALOGUE_LIMITS.maximumEntries());
            RgnMovementCatalogueInput.maximumKeyBytes(input, CATALOGUE_LIMITS.maximumKeyBytes());
            RgnMovementCatalogueInput.maximumDurations(input, CATALOGUE_LIMITS.maximumDurations());
            RgnMovementCatalogueInput.maximumBytes(input, CATALOGUE_LIMITS.maximumBytes());
            RgnMovementCatalogueInput.conversionBytes(input, CATALOGUE_LIMITS.conversionBytes());
            RgnMovementCatalogueInput.work(input, CATALOGUE_LIMITS.work());
            var catalogue = new Catalogue();
            try {
                require(catalogue.create(input) == RgnNative.rgnReady(),
                        "FFM catalogue for the C contract");
                return catalogue;
            } catch (RuntimeException | Error error) {
                catalogue.close();
                throw error;
            }
        }
    }
    private static MemorySegment revision(Arena arena, long identity, long version) {
        var result = RgnRevision.allocate(arena);
        GeometryWire.write(result, new Revision(identity, version));
        return result;
    }
    static final class Source implements AutoCloseable {
        final Arena lifetime = Arena.ofConfined();
        final MemorySegment callbacks = RgnMovementSourceCallbacks.allocate(lifetime);
        final MemorySegment epoch = revision(lifetime, 22, 1);
        final MemorySegment address = lifetime.allocate(ADDRESS);
        final MemorySegment report = RgnPlanReport.allocate(lifetime);
        MemorySegment context = MemorySegment.NULL, profile = MemorySegment.NULL;
        MemorySegment request = MemorySegment.NULL, plan = MemorySegment.NULL;
        Throwable failure;
        long sourceVersion = 1, stateCalls, describes, validations, lastToken;
        boolean badFlags, badModel, throwState, throwMetadata, workFailure, scratchFailure, reenter,
            drift;
        boolean sawIds, sawAction, reentered;
        int failed(Throwable error) {
            if (failure == null)
                failure = error;
            return RgnNative.rgnCallbackFailure();
        }
        MemorySegment metadata() {
            try {
                if (throwMetadata)
                    throw new IllegalArgumentException("metadata marker");
                RgnRevision.revision(epoch, sourceVersion);
                return epoch;
            } catch (Throwable error) {
                failed(error);
                return epoch.fill((byte)0);
            }
        }
        int state(long token, long id, MemorySegment pointer) {
            try {
                lastToken = token;
                ++stateCalls;
                require(RgnNative.rgnSearchConsume(token, 1) == RgnNative.rgnReady(),
                        "source credit");
                if (throwState)
                    throw new IllegalArgumentException("state marker");
                if (reenter) {
                    require(RgnNative.rgnNavigationContextDestroy(context) ==
                                RgnNative.rgnReentrant(),
                            "reentry refuses before retirement");
                    reentered = true;
                }
                var result = pointer.reinterpret(RgnMovementNodeResult.sizeof());
                RgnMovementNodeResult.status(result, RgnNative.rgnSearchSourceReady());
                RgnMovementNodeResult.hasState(result, badFlags                ? 2
                                                       : id == 0 || id == GOAL ? 1
                                                                               : 0);
                GeometryWire.write(RgnMovementNodeResult.state(result),
                                   id == 0 ? INITIAL : TERMINAL);
                sawIds |= id == GOAL;
                if (workFailure)
                    RgnNative.rgnSearchConsume(token, -1);
                if (scratchFailure)
                    RgnNative.rgnSearchScratchAllocate(token, -8, 8, address);
                return RgnNative.rgnReady();
            } catch (Throwable error) {
                return failed(error);
            }
        }
        void transition(MemorySegment result) {
            RgnMovementTransition.from(result, 0);
            RgnMovementTransition.target(result, GOAL);
            RgnMovementTransition.action(result, ACTION);
            RgnMovementTransition.model(result, badModel ? 99 : 1);
            var physical = RgnMovementTransition.request(result);
            GeometryWire.write(RgnHostMovementRequest.initial(physical), INITIAL);
            GeometryWire.write(RgnHostMovementRequest.terminal(physical), TERMINAL);
            RgnHostMovementRequest.body(physical, 42);
            RgnHostMovementRequest.duration(physical, 2);
        }
        int expand(long token, long id, MemorySegment pointer) {
            try {
                lastToken = token;
                var result = pointer.reinterpret(JAVA_INT.byteSize());
                result.set(JAVA_INT, 0, RgnNative.rgnSearchSourceReady());
                if (drift)
                    ++sourceVersion;
                if (id == 0) {
                    try (var call = Arena.ofConfined()) {
                        var offered = RgnMovementTransition.allocate(call);
                        transition(offered);
                        int status = RgnNative.rgnMovementSourceEmit(token, offered);
                        if (status != RgnNative.rgnReady() && status != RgnNative.rgnRefused())
                            return status;
                    }
                }
                return RgnNative.rgnReady();
            } catch (Throwable error) {
                return failed(error);
            }
        }
        int describe(long token, long action, MemorySegment pointer) {
            try {
                lastToken = token;
                ++describes;
                require(action == ACTION, "original opaque action survives FFM");
                sawAction = true;
                var result = pointer.reinterpret(RgnMovementLookup.sizeof());
                RgnMovementLookup.status(result, RgnNative.rgnSearchSourceReady());
                RgnMovementLookup.hasTransition(result, 1);
                transition(RgnMovementLookup.transition(result));
                return RgnNative.rgnReady();
            } catch (Throwable error) {
                return failed(error);
            }
        }
        Source() {
            RgnMovementSourceCallbacks.revision(
                callbacks, RgnSearchRevision.allocate(user -> metadata(), lifetime));
            RgnMovementSourceCallbacks.state(
                callbacks, RgnMovementSourceState.allocate(
                               (user, token, id, out) -> state(token, id, out), lifetime));
            RgnMovementSourceCallbacks.expand(
                callbacks, RgnMovementSourceExpand.allocate(
                               (user, token, id, out) -> expand(token, id, out), lifetime));
            RgnMovementSourceCallbacks.describe(
                callbacks,
                RgnMovementSourceDescribe.allocate(
                    (user, token, action, out) -> describe(token, action, out), lifetime));
        }
        MemorySegment limits() {
            var result = RgnNavigationContextLimits.allocate(lifetime);
            RgnNavigationContextLimits.maximumBytes(result, 65536);
            RgnNavigationContextLimits.inputBytes(result, RgnMovementSourceCallbacks.sizeof());
            RgnNavigationContextLimits.work(result, WORK);
            return result;
        }
        int capture(Catalogue models, MemorySegment limits) {
            var output = RgnNavigationContextReport.allocate(lifetime);
            int status = RgnNative.rgnNavigationContextSource(
                callbacks, models.handle, 0, GOAL, MemorySegment.NULL, limits, address, output);
            context = address.get(ADDRESS, 0);
            require(status == RgnNavigationContextReport.status(output), "context report agrees");
            return status;
        }
        void setupProfile() {
            var input = RgnNavigationProfileInput.allocate(lifetime);
            GeometryWire.write(RgnNavigationProfileInput.profile(input), new Revision(200, 1));
            RgnNavigationProfileInput.strategy(input, RgnNative.rgnAStar());
            RgnNavigationProfileInput.positionError(input, 1e-6);
            RgnNavigationProfileInput.velocityError(input, 1e-6);
            RgnNavigationProfileInput.timeError(input, 1e-6);
            RgnNavigationProfileInput.maximumStep(input, .125);
            RgnNavigationProfileInput.searchStates(input, 32);
            RgnNavigationProfileInput.queueEntries(input, 64);
            RgnNavigationProfileInput.searchBytes(input, 1 << 20);
            RgnNavigationProfileInput.pathBytes(input, 65536);
            RgnNavigationProfileInput.checkBytes(input, 65536);
            RgnNavigationProfileInput.sequencePhases(input, 16);
            RgnNavigationProfileInput.sequenceScratchBytes(input, 65536);
            RgnNavigationProfileInput.sequenceBytes(input, 65536);
            RgnNavigationProfileInput.samplingBytes(input, 65536);
            RgnNavigationProfileInput.work(input, WORK);
            RgnNavigationProfileInput.inputBytes(input, 65536);
            var assembly = RgnNavigationProfileAssembly.allocate(lifetime);
            RgnNavigationProfileAssembly.input(assembly, input);
            RgnNavigationProfileAssembly.options(assembly,
                                                 RgnNavigationProfileOptions.allocate(lifetime));
            var output = RgnNavigationCompositionReport.allocate(lifetime);
            require(RgnNative.rgnNavigationProfileAssembleForSource(
                        assembly, MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL,
                        address, output) == RgnNative.rgnReady(),
                    "generated source-profile terminal");
            profile = address.get(ADDRESS, 0);
            var movements = RgnMovementConfigurationReport.allocate(lifetime);
            require(RgnNative.rgnNavigationProfileInspectMovements(profile, movements) ==
                            RgnNative.rgnReady() &&
                        RgnRevision.identity(RgnMovementConfigurationReport.catalogue(movements)) ==
                            0,
                    "source profile has no resolved movement catalogue");
        }
        void agent() {
            require(RgnNative.rgnNavigationContextAgent(context, 42, address) ==
                        RgnNative.rgnReady(),
                    "request from source context");
            request = address.get(ADDRESS, 0);
            require(RgnNative.rgnAgentRequestUsingProfile(request, profile) == RgnNative.rgnReady(),
                    "snapshot source profile");
            var world = RgnAgentWorldInput.allocate(lifetime);
            GeometryWire.write(RgnAgentWorldInput.revision(world), new Revision(7, 1));
            RgnAgentWorldInput.validate(
                world,
                RgnValidatePhase
                    .allocate((user, body, phase, bounds, trajectory, available, used) -> {
                        try {
                            ++validations;
                            var value = phase.reinterpret(RgnPhase.sizeof());
                            require(body == 42 && RgnRevision.identity(RgnPhase.model(value)) == 4,
                                    "sorted model reaches physical validator");
                            if (available == 0)
                                return RgnNative.rgnWorkLimit();
                            used.reinterpret(8).set(RgnNative.C_LONG_LONG, 0, 1);
                            return RgnNative.rgnReady();
                        } catch (Throwable error) {
                            return failed(error);
                        }
                    }, lifetime));
            var bindings = RgnAgentWorldBindings.allocate(lifetime);
            RgnAgentWorldBindings.world(bindings, world);
            require(RgnNative.rgnAgentRequestBindWorld(request, RgnNative.rgnAgentCurrentWorld(),
                                                       bindings) == RgnNative.rgnReady(),
                    "physical world");
            var initial = RgnState.allocate(lifetime);
            var terminal = RgnState.allocate(lifetime);
            GeometryWire.write(initial, INITIAL);
            GeometryWire.write(terminal, TERMINAL);
            require(RgnNative.rgnAgentRequestFrom(request, initial) == RgnNative.rgnReady() &&
                        RgnNative.rgnAgentRequestGoal(request, terminal) == RgnNative.rgnReady(),
                    "canonical source endpoints");
        }
        int run() {
            int status = RgnNative.rgnAgentRequestOpen(request, revision(lifetime, 30, 1), WORK,
                                                       address, report);
            plan = address.get(ADDRESS, 0);
            for (int i = 0; status == RgnNative.rgnPlanning() && i < 32; ++i)
                status = RgnNative.rgnPlanAdvance(plan, 4, report);
            require(status == RgnPlanReport.status(report), "plan report agrees with status");
            return status;
        }
        void retirePlan() {
            if (!plan.equals(MemorySegment.NULL)) {
                require(RgnNative.rgnPlanDestroy(plan) == RgnNative.rgnReady(),
                        "retire protocol plan");
                plan = MemorySegment.NULL;
            }
        }
        @Override
        public void close() {
            retirePlan();
            if (!request.equals(MemorySegment.NULL)) {
                require(RgnNative.rgnAgentRequestDestroy(request) == RgnNative.rgnReady(),
                        "retire protocol request");
                request = MemorySegment.NULL;
            }
            if (!context.equals(MemorySegment.NULL)) {
                require(RgnNative.rgnNavigationContextDestroy(context) == RgnNative.rgnReady(),
                        "retire context before stub arena");
                context = MemorySegment.NULL;
            }
            if (!profile.equals(MemorySegment.NULL)) {
                require(RgnNative.rgnNavigationProfileDestroy(profile) == RgnNative.rgnReady(),
                        "retire source profile");
                profile = MemorySegment.NULL;
            }
            lifetime.close();
        }
    }
    private static void setup(Source source, Catalogue models) {
        require(source.capture(models, source.limits()) == RgnNative.rgnReady(),
                "physical source capture");
        source.setupProfile();
        source.agent();
    }
    private static void composition() {
        try (var source = new Source(); var models = catalogue()) {
            setup(source, models);
            models.retire();
            require(RgnNative.rgnNavigationProfileDestroy(source.profile) == RgnNative.rgnReady(),
                    "source profile input can retire");
            source.profile = MemorySegment.NULL;
            source.callbacks.fill((byte)0);
            require(source.run() == RgnNative.rgnReady(), "real FFM source planning");
            require(source.sawIds && source.sawAction && source.validations > 0 &&
                        source.describes > 0,
                    "state/expand/describe and physical preparation exercised");
            require(RgnPlanReport.phases(source.report) == 1 &&
                        RgnPlanReport.duration(source.report) == 2,
                    "explicit source duration survives catalogue generation default");
            var phase = RgnPhase.allocate(source.lifetime);
            require(RgnNative.rgnPlanPhase(source.plan, 0, phase) == RgnNative.rgnReady() &&
                        RgnRevision.identity(RgnPhase.model(phase)) == 4,
                    "prepared physical phase from selected model index");
            require(source.failure == null, "no swallowed upcall exception");
        }
        for (int bad = 0; bad < 3; ++bad) {
            try (var source = new Source(); var models = catalogue()) {
                setup(source, models);
                source.badFlags = bad == 0;
                source.badModel = bad == 1;
                source.drift = bad == 2;
                require(source.run() == (bad == 2 ? RgnNative.rgnStale() : RgnNative.rgnInvalid()),
                        "generated flags, model index and revisions refuse correctly");
            }
        }
    }
    private static void resources() {
        for (int mode = 0; mode < 4; ++mode) {
            try (var source = new Source(); var models = catalogue()) {
                setup(source, models);
                source.workFailure = mode == 0;
                source.scratchFailure = mode == 1;
                source.throwState = mode == 2;
                source.throwMetadata = mode == 3;
                // The revision ABI returns a value, not a transport status. A caught
                // Java metadata exception supplies zero and preserves its cause;
                // the native source rejects that sentinel as INVALID.
                int expected = mode == 0   ? RgnNative.rgnWorkLimit()
                               : mode == 1 ? RgnNative.rgnMemoryLimit()
                               : mode == 2 ? RgnNative.rgnCallbackFailure()
                                           : RgnNative.rgnInvalid();
                require(source.run() == expected, "upcall resource/exception refusal");
                if (mode >= 2)
                    require(source.failure instanceof IllegalArgumentException,
                            "fixture preserves original host cause without unwinding");
            }
        }
        try (var source = new Source(); var models = catalogue()) {
            var limits = source.limits();
            RgnNavigationContextLimits.inputBytes(limits, RgnMovementSourceCallbacks.sizeof() - 1);
            require(source.capture(models, limits) == RgnNative.rgnMemoryLimit() &&
                        source.context.equals(MemorySegment.NULL) && source.stateCalls == 0,
                    "short descriptor cap publishes no context or callback");
        }
    }
    private static void ownership() throws Exception {
        long expired;
        try (var source = new Source(); var models = catalogue()) {
            setup(source, models);
            source.reenter = true;
            require(RgnNative.rgnNavigationContextDestroy(source.context) ==
                        RgnNative.rgnAuthorityUnresolved(),
                    "retained context refuses before freeing stubs");
            System.gc();
            require(source.run() == RgnNative.rgnReady() && source.reentered,
                    "callbacks alive after GC and close/reentry refusal");
            require(RgnNative.rgnAgentRequestDestroy(source.request) ==
                        RgnNative.rgnAuthorityUnresolved(),
                    "plan pins request");
            var result = new AtomicInteger(-1);
            var worker = new Thread(()
                                        -> result.set(RgnNative.rgnAgentRequestGoal(
                                            source.request, MemorySegment.NULL)));
            worker.start();
            worker.join();
            require(result.get() == RgnNative.rgnWrongThread(),
                    "native request remains thread confined");
            expired = source.lastToken;
            require(RgnNative.rgnMovementSourceEmit(expired, MemorySegment.NULL) ==
                        RgnNative.rgnStale(),
                    "sink token expires at callback return");
        }
        require(RgnNative.rgnSearchConsume(expired, 1) == RgnNative.rgnStale(),
                "retirement never revives callback token");
    }
    public static void main(String[] args) throws Exception {
        require(args.length == 2, "library/category");
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "resources" -> resources();
        case "ownership" -> ownership();
        default -> throw new AssertionError(args[1]);
        }
        System.out.println("PASS physical source generated FFM " + args[1]);
    }
}
