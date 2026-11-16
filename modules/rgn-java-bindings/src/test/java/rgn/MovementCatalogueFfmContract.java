// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.internal.ffm.RgnBorrowHostMovementCallbacks;
import rgn.internal.ffm.RgnHostMovementDefinition;
import rgn.internal.ffm.RgnHostMovementEnclose;
import rgn.internal.ffm.RgnHostMovementEvaluate;
import rgn.internal.ffm.RgnHostMovementPredict;
import rgn.internal.ffm.RgnMovementCatalogueEntry;
import rgn.internal.ffm.RgnMovementCatalogueInput;
import rgn.internal.ffm.RgnMovementCatalogueReport;
import rgn.internal.ffm.RgnMovementCatalogueRow;
import rgn.internal.ffm.RgnMovementCatalogueUse;
import rgn.internal.ffm.RgnMovementConfigurationReport;
import rgn.internal.ffm.RgnMovementDefinition;
import rgn.internal.ffm.RgnMovementDescription;
import rgn.internal.ffm.RgnMovementGeneration;
import rgn.internal.ffm.RgnMovementObjective;
import rgn.internal.ffm.RgnMovementOverride;
import rgn.internal.ffm.RgnMovementProfileOverride;
import rgn.internal.ffm.RgnMovementTransfer;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationCompositionReport;
import rgn.internal.ffm.RgnNavigationProfileAssembly;
import rgn.internal.ffm.RgnNavigationProfileInput;
import rgn.internal.ffm.RgnNavigationProfileOptions;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnVelocityInterval;
import rgn.internal.runtime.NativeLibrary;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Generated protocol only: public fluent catalogue and physical journeys are separate lots. */
public final class MovementCatalogueFfmContract {
    private static final long credits = 10000000;
    private MovementCatalogueFfmContract() {}
    private static void require(boolean value, String reason) {
        if (!value)
            throw new AssertionError(reason);
    }
    private static void revision(MemorySegment value, long identity, long version) {
        RgnRevision.identity(value, identity);
        RgnRevision.revision(value, version);
    }
    private static void key(Arena arena, MemorySegment output, String text) {
        var bytes = arena.allocateFrom(text);
        RgnSteeringKey.data(output, bytes);
        RgnSteeringKey.bytes(output, bytes.byteSize() - 1);
    }
    private static MemorySegment description(Arena arena) {
        var result = RgnMovementDescription.allocate(arena);
        RgnMovementDescription.maximumSpeed(result, 100);
        RgnMovementDescription.maximumAcceleration(result, 100);
        RgnMovementDescription.maximumRange(result, 100);
        RgnMovementDescription.maximumDuration(result, 10);
        RgnMovementDescription.costPerSecond(result, 1);
        RgnMovementDescription.maximumControlAcceleration(result, 100);
        RgnMovementDescription.hasMaximumControlAcceleration(result, 1);
        RgnMovementDescription.metric(result, RgnNative.rgnSpatial());
        RgnMovementDescription.contact(result, RgnNative.rgnContinuousSupport());
        RgnMovementDescription.endpoints(result, RgnNative.rgnSupportRequired());
        return result;
    }
    private static MemorySegment row(Arena arena, String name, long identity, long version) {
        var result = RgnMovementCatalogueRow.allocate(arena);
        key(arena, RgnMovementCatalogueRow.key(result), name);
        var definition = RgnMovementCatalogueRow.definition(result);
        revision(RgnMovementDefinition.model(definition), identity, version);
        RgnMovementDefinition.description(definition, description(arena));
        var generation = RgnMovementCatalogueRow.generation(result);
        RgnMovementGeneration.maximumDistance(generation, 100);
        RgnMovementGeneration.durations(generation, arena.allocateFrom(JAVA_DOUBLE, 1, 2));
        RgnMovementGeneration.durationCount(generation, 2);
        return result;
    }
    private static MemorySegment input(Arena arena, MemorySegment row) {
        var result = RgnMovementCatalogueInput.allocate(arena);
        revision(RgnMovementCatalogueInput.revision(result), 201, 1);
        RgnMovementCatalogueInput.entries(result, row);
        RgnMovementCatalogueInput.entryCount(result, 1);
        RgnMovementCatalogueInput.maximumEntries(result, 8);
        RgnMovementCatalogueInput.maximumKeyBytes(result, 256);
        RgnMovementCatalogueInput.maximumDurations(result, 16);
        RgnMovementCatalogueInput.maximumBytes(result, 65536);
        RgnMovementCatalogueInput.conversionBytes(result, 65536);
        RgnMovementCatalogueInput.work(result, credits);
        return result;
    }
    static final class Catalogue implements AutoCloseable {
        MemorySegment handle = MemorySegment.NULL;
        final Arena arena = Arena.ofConfined();
        final MemorySegment report = RgnMovementCatalogueReport.allocate(arena);
        int create(MemorySegment input) {
            require(handle.equals(MemorySegment.NULL), "test must retire a live handle first");
            var address = arena.allocate(ADDRESS);
            int status = RgnNative.rgnMovementCatalogueCreate(input, address, report);
            handle = address.get(ADDRESS, 0);
            return status;
        }
        MemorySegment find(String text) {
            var name = RgnSteeringKey.allocate(arena);
            key(arena, name, text);
            var result = RgnMovementCatalogueEntry.allocate(arena);
            require(RgnNative.rgnMovementCatalogueFind(handle, name, 256, result) ==
                        RgnNative.rgnReady(),
                    "generated by-value key signature");
            return result;
        }
        void retire() {
            if (!handle.equals(MemorySegment.NULL)) {
                require(RgnNative.rgnMovementCatalogueDestroy(handle) == RgnNative.rgnReady(),
                        "catalogue destroy");
                handle = MemorySegment.NULL;
            }
        }
        @Override
        public void close() {
            retire();
            arena.close();
        }
    }
    private static void composition() {
        try (var first = new Catalogue(); var derived = new Catalogue()) {
            try (var call = Arena.ofConfined()) {
                var row = row(call, "main", 3, 1);
                var definition = RgnMovementCatalogueRow.definition(row);
                var fields = RgnMovementDefinition.description(definition)
                                 .reinterpret(RgnMovementDescription.sizeof());
                var transfer = RgnMovementTransfer.allocate(call);
                for (var interval :
                     new MemorySegment[] {RgnMovementTransfer.departureVelocity(transfer),
                                          RgnMovementTransfer.arrivalVelocity(transfer),
                                          RgnMovementTransfer.initialChange(transfer),
                                          RgnMovementTransfer.terminalChange(transfer)}) {
                    RgnVelocityInterval.minimum(interval, -10);
                    RgnVelocityInterval.maximum(interval, 10);
                }
                RgnMovementDescription.transfer(fields, transfer);
                RgnMovementDescription.poseFromWorld(fields, 1);
                RgnMovementDescription.contact(fields, RgnNative.rgnTakeoffAndLanding());
                RgnMovementDescription.metric(fields, RgnNative.rgnGravityPlane());
                require(first.create(input(call, row)) == RgnNative.rgnReady(),
                        "rich FFM definition");
            }
            // All conversion arenas are gone; the native owner must retain its payload.
            var before = first.find("main");
            var fields = RgnMovementCatalogueEntry.description(before);
            require(RgnMovementDescription.poseFromWorld(fields) == 1 &&
                        RgnMovementDescription.transfer(fields).address() ==
                            RgnMovementCatalogueEntry.transfer(before).address(),
                    "transfer points into the actual caller output");
            try (var call = Arena.ofConfined()) {
                var args = input(call, row(call, "extra", 4, 1));
                RgnMovementCatalogueInput.base(args, first.handle);
                revision(RgnMovementCatalogueInput.revision(args), 201, 2);
                require(derived.create(args) == RgnNative.rgnReady() &&
                            RgnMovementCatalogueReport.sharedEntries(derived.report) == 1,
                        "derived FFM catalogue");
            }
            var inherited = derived.find("main");
            require(RgnSteeringKey.data(RgnMovementCatalogueEntry.key(before)).address() ==
                        RgnSteeringKey.data(RgnMovementCatalogueEntry.key(inherited)).address(),
                    "native entry shared across generated calls");
            first.retire();
            var generation = RgnMovementCatalogueEntry.generation(derived.find("main"));
            require(RgnMovementGeneration.durationCount(generation) == 2 &&
                        RgnMovementGeneration.durations(generation)
                                .reinterpret(16)
                                .getAtIndex(JAVA_DOUBLE, 1) == 2,
                    "multi-duration payload survives source retirement");
        }
    }
    private static void contracts() {
        try (var call = Arena.ofConfined(); var failed = new Catalogue()) {
            var row = row(call, "main", 3, 1);
            var args = input(call, row);
            RgnMovementDefinition.description(RgnMovementCatalogueRow.definition(row),
                                              MemorySegment.NULL);
            require(failed.create(args) == RgnNative.rgnInvalid() &&
                        failed.handle.equals(MemorySegment.NULL),
                    "exclusive definition and atomic missing output");
            RgnMovementDefinition.description(RgnMovementCatalogueRow.definition(row),
                                              description(call));
            var rows = RgnMovementCatalogueRow.allocateArray(2, call);
            RgnMovementCatalogueRow.asSlice(rows, 0).copyFrom(row);
            RgnMovementCatalogueRow.asSlice(rows, 1).copyFrom(row);
            RgnMovementCatalogueInput.entries(args, rows);
            RgnMovementCatalogueInput.entryCount(args, 2);
            require(failed.create(args) == RgnNative.rgnInvalid() &&
                        RgnMovementCatalogueReport.movementIssue(failed.report) ==
                            RgnNative.rgnMovementIssueDuplicateKey(),
                    "native issue decoded through generated report");
            require(RgnNative.rgnNavigationProfileInspectMovements(
                        MemorySegment.NULL, RgnMovementConfigurationReport.allocate(call)) ==
                        RgnNative.rgnInvalid(),
                    "generated profile inspection symbol and null contract");
            require(RgnNative.rgnNavigationProfileAssembleWithCatalogue(
                        MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL,
                        MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL,
                        call.allocate(ADDRESS),
                        RgnNavigationCompositionReport.allocate(call)) == RgnNative.rgnInvalid(),
                    "generated assembly arity and null contract");
        }
    }
    private static void resources() {
        try (var call = Arena.ofConfined(); var measured = new Catalogue();
             var exact = new Catalogue()) {
            var args = input(call, row(call, "main", 3, 1));
            require(measured.create(args) == RgnNative.rgnReady(), "measure native resources");
            RgnMovementCatalogueInput.maximumEntries(args, 1);
            RgnMovementCatalogueInput.maximumKeyBytes(args, 4);
            RgnMovementCatalogueInput.maximumDurations(args, 2);
            RgnMovementCatalogueInput.maximumBytes(
                args, RgnMovementCatalogueReport.peakBytes(measured.report));
            RgnMovementCatalogueInput.conversionBytes(
                args, RgnMovementCatalogueReport.conversionPeakBytes(measured.report));
            RgnMovementCatalogueInput.work(args, RgnMovementCatalogueReport.work(measured.report));
            require(exact.create(args) == RgnNative.rgnReady(), "exact native quotas through FFM");
            for (int index = 0; index < 6; ++index) {
                var shortArgs = RgnMovementCatalogueInput.allocate(call);
                shortArgs.copyFrom(args);
                switch (index) {
                case 0 -> RgnMovementCatalogueInput.maximumEntries(shortArgs, 0);
                case 1 -> RgnMovementCatalogueInput.maximumKeyBytes(shortArgs, 3);
                case 2 -> RgnMovementCatalogueInput.maximumDurations(shortArgs, 1);
                case 3 ->
                    RgnMovementCatalogueInput.maximumBytes(
                        shortArgs, RgnMovementCatalogueInput.maximumBytes(args) - 1);
                case 4 ->
                    RgnMovementCatalogueInput.conversionBytes(
                        shortArgs, RgnMovementCatalogueInput.conversionBytes(args) - 1);
                case 5 ->
                    RgnMovementCatalogueInput.work(shortArgs,
                                                   RgnMovementCatalogueInput.work(args) - 1);
                }
                try (var refused = new Catalogue()) {
                    require(refused.create(shortArgs) == (index == 5
                                                              ? RgnNative.rgnWorkLimit()
                                                              : RgnNative.rgnMemoryLimit()) &&
                                refused.handle.equals(MemorySegment.NULL),
                            "exact-minus-one no publication");
                }
            }
        }
    }
    private static void ownership() throws Exception {
        try (var call = Arena.ofConfined(); var source = new Catalogue();
             var shared = new Catalogue()) {
            require(source.create(input(call, row(call, "main", 3, 1))) == RgnNative.rgnReady(),
                    "owner fixture");
            var address = call.allocate(ADDRESS);
            require(RgnNative.rgnMovementCatalogueShare(source.handle, address) ==
                        RgnNative.rgnReady(),
                    "share symbol");
            shared.handle = address.get(ADDRESS, 0);
            var otherStatus = new AtomicInteger();
            var other = new Thread(() -> {
                try (var arena = Arena.ofConfined()) {
                    var output = RgnMovementCatalogueReport.allocate(arena);
                    otherStatus.set(RgnNative.rgnMovementCatalogueInspect(shared.handle, output));
                    require(RgnMovementCatalogueReport.entries(output) == 0,
                            "wrong-thread clears output");
                }
            });
            other.setUncaughtExceptionHandler((thread, error) -> otherStatus.set(-1));
            other.start();
            other.join();
            require(otherStatus.get() == RgnNative.rgnWrongThread(),
                    "FFM carries native thread refusal");
            source.retire();
            require(RgnNative.rgnMovementCatalogueInspect(shared.handle, shared.report) ==
                            RgnNative.rgnReady() &&
                        RgnMovementCatalogueReport.entries(shared.report) == 1,
                    "share independent of source handle");
            var entry = RgnMovementCatalogueEntry.allocate(call);
            require(RgnNative.rgnMovementCatalogueEntry(shared.handle, 1, entry) ==
                            RgnNative.rgnAbsent() &&
                        RgnSteeringKey.bytes(RgnMovementCatalogueEntry.key(entry)) == 0,
                    "absent index output cleared");
        }
    }
    private static MemorySegment profile(Arena call) {
        var value = RgnNavigationProfileInput.allocate(call);
        revision(RgnNavigationProfileInput.profile(value), 200, 1);
        revision(RgnNavigationProfileInput.catalogue(value), 201, 1);
        RgnNavigationProfileInput.strategy(value, RgnNative.rgnAStar());
        RgnNavigationProfileInput.positionError(value, 1e-6);
        RgnNavigationProfileInput.velocityError(value, 1e-6);
        RgnNavigationProfileInput.timeError(value, 1e-6);
        RgnNavigationProfileInput.maximumStep(value, .125);
        RgnNavigationProfileInput.searchStates(value, 1024);
        RgnNavigationProfileInput.queueEntries(value, 2048);
        RgnNavigationProfileInput.searchBytes(value, 1 << 20);
        RgnNavigationProfileInput.pathBytes(value, 65536);
        RgnNavigationProfileInput.checkBytes(value, 65536);
        RgnNavigationProfileInput.sequencePhases(value, 128);
        RgnNavigationProfileInput.sequenceScratchBytes(value, 65536);
        RgnNavigationProfileInput.sequenceBytes(value, 65536);
        RgnNavigationProfileInput.samplingBytes(value, 65536);
        RgnNavigationProfileInput.work(value, credits);
        RgnNavigationProfileInput.inputBytes(value, 65536);
        RgnNavigationProfileInput.movementEntries(value, 1);
        RgnNavigationProfileInput.movementKeyBytes(value, 128);
        RgnNavigationProfileInput.catalogueBytes(value, 65536);
        RgnNavigationProfileInput.selectionBytes(value, 65536);
        return value;
    }
    private static void modelLoans() {
        try (var call = Arena.ofConfined()) {
            var host = RgnHostMovementDefinition.allocate(call);
            revision(RgnHostMovementDefinition.model(host), 3, 1);
            RgnHostMovementDefinition.predict(
                host,
                RgnHostMovementPredict.allocate(
                    (user, request, gravity, token, output) -> RgnNative.rgnUnsupported(), call));
            RgnHostMovementDefinition.evaluate(
                host,
                RgnHostMovementEvaluate.allocate(
                    (user, candidate, time, token, output) -> RgnNative.rgnUnsupported(), call));
            RgnHostMovementDefinition.enclose(
                host, RgnHostMovementEnclose.allocate((user, candidate, begin, end, token, output)
                                                          -> RgnNative.rgnUnsupported(),
                                                      call));
            var loans = new AtomicInteger();
            var identity = call.allocate(JAVA_LONG);
            RgnHostMovementDefinition.user(host, identity);
            RgnHostMovementDefinition.borrowCallbacks(
                host, RgnBorrowHostMovementCallbacks.allocate(user -> {
                    if (user.address() != identity.address())
                        return RgnNative.rgnInvalid();
                    loans.incrementAndGet();
                    return RgnNative.rgnReady();
                }, call));
            var address = call.allocate(ADDRESS);
            require(RgnNative.rgnHostMovementModelCreate(
                        host, 65536, address, call.allocate(JAVA_LONG)) == RgnNative.rgnReady(),
                    "FFM hosted model");
            var model = address.get(ADDRESS, 0);
            try {
                catalogueAndProfileLoans(call, model, loans);
            } finally {
                require(RgnNative.rgnMovementModelDestroy(model) == RgnNative.rgnReady(),
                        "FFM root released after catalogue and profile");
            }
        }
    }
    private static void catalogueAndProfileLoans(Arena call, MemorySegment model,
                                                 AtomicInteger loans) {
        try (var source = new Catalogue()) {
            var row = row(call, "main", 3, 1);
            var definition = RgnMovementCatalogueRow.definition(row);
            RgnMovementDefinition.description(definition, MemorySegment.NULL);
            RgnMovementDefinition.hosted(definition, model);
            require(source.create(input(call, row)) == RgnNative.rgnReady(),
                    "FFM hosted catalogue");
            var assembly = RgnNavigationProfileAssembly.allocate(call);
            RgnNavigationProfileAssembly.input(assembly, profile(call));
            RgnNavigationProfileAssembly.options(assembly,
                                                 RgnNavigationProfileOptions.allocate(call));
            var selection = RgnSteeringKey.allocate(call);
            key(call, selection, "main");
            RgnNavigationProfileAssembly.selection(assembly, selection);
            RgnNavigationProfileAssembly.selectionCount(assembly, 1);
            var use = RgnMovementCatalogueUse.allocate(call);
            RgnMovementCatalogueUse.catalogue(use, source.handle);
            RgnMovementCatalogueUse.maximumSelectedDurations(use, 2);
            var address = call.allocate(ADDRESS);
            var report = RgnNavigationCompositionReport.allocate(call);
            require(RgnNative.rgnNavigationProfileAssembleWithCatalogue(
                        assembly, MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL,
                        MemorySegment.NULL, use, address, report) == RgnNative.rgnReady(),
                    "FFM resolved hosted profile");
            var handle = address.get(ADDRESS, 0);
            try {
                require(RgnNative.rgnMovementCatalogueBorrowModelCallbacks(source.handle, 0) ==
                                RgnNative.rgnReady() &&
                            loans.get() == 1,
                        "FFM catalogue loans actual original stubs");
                var count = call.allocate(JAVA_LONG);
                require(RgnNative.rgnNavigationProfileModelCount(handle, count) ==
                                RgnNative.rgnReady() &&
                            count.get(JAVA_LONG, 0) == 1,
                        "FFM selected model count");
                source.retire();
                require(RgnNative.rgnNavigationProfileBorrowModelCallbacks(handle, 0) ==
                                RgnNative.rgnReady() &&
                            loans.get() == 2,
                        "FFM profile loans after catalogue close");
                require(RgnNative.rgnNavigationProfileBorrowModelCallbacks(handle, 1) ==
                                RgnNative.rgnInvalid() &&
                            loans.get() == 2,
                        "FFM loan index bounded");
                require(RgnNative.rgnMovementModelDestroy(model) ==
                            RgnNative.rgnAuthorityUnresolved(),
                        "native dependency keeps the FFM root alive");
            } finally {
                require(RgnNative.rgnNavigationProfileDestroy(handle) == RgnNative.rgnReady(),
                        "FFM profile released");
            }
        }
    }
    private static void publication() {
        try (var call = Arena.ofConfined(); var source = new Catalogue()) {
            require(source.create(input(call, row(call, "main", 3, 1))) == RgnNative.rgnReady(),
                    "publication fixture");
            var assembly = RgnNavigationProfileAssembly.allocate(call);
            RgnNavigationProfileAssembly.input(assembly, profile(call));
            RgnNavigationProfileAssembly.options(assembly,
                                                 RgnNavigationProfileOptions.allocate(call));
            var selection = RgnSteeringKey.allocate(call);
            key(call, selection, "main");
            RgnNavigationProfileAssembly.selection(assembly, selection);
            RgnNavigationProfileAssembly.selectionCount(assembly, 1);
            var use = RgnMovementCatalogueUse.allocate(call);
            RgnMovementCatalogueUse.catalogue(use, source.handle);
            RgnMovementCatalogueUse.maximumSelectedDurations(use, 2);
            var patch = RgnMovementProfileOverride.allocate(call);
            var values = RgnMovementProfileOverride.values(patch);
            key(call, RgnMovementOverride.key(values), "main");
            var objective = RgnMovementObjective.allocate(call);
            revision(RgnMovementObjective.model(objective), 3, 2);
            RgnMovementObjective.costPerSecond(objective, 2);
            RgnMovementOverride.objective(values, objective);
            RgnMovementCatalogueUse.overrides(use, patch);
            RgnMovementCatalogueUse.overrideCount(use, 1);
            var address = call.allocate(ADDRESS);
            var report = RgnNavigationCompositionReport.allocate(call);
            require(RgnNative.rgnNavigationProfileAssembleWithCatalogue(
                        assembly, MemorySegment.NULL, MemorySegment.NULL, MemorySegment.NULL,
                        MemorySegment.NULL, use, address, report) == RgnNative.rgnReady(),
                    "FFM profile consumes real native catalogue and typed objective");
            var handle = address.get(ADDRESS, 0);
            try {
                source.retire();
                var inspected = RgnMovementConfigurationReport.allocate(call);
                require(RgnNative.rgnNavigationProfileInspectMovements(handle, inspected) ==
                                RgnNative.rgnReady() &&
                            RgnMovementConfigurationReport.selected(inspected) == 1 &&
                            RgnMovementConfigurationReport.changedEntries(inspected) == 1,
                        "published native profile survives catalogue close");
            } finally {
                require(RgnNative.rgnNavigationProfileDestroy(handle) == RgnNative.rgnReady(),
                        "retire profile");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> {
            ownership();
            modelLoans();
        }
        case "publication" -> publication();
        default -> throw new IllegalArgumentException("Unknown catalogue FFM category: " + args[1]);
        }
        System.out.println("PASS movement catalogue FFM " + args[1]);
    }
}
