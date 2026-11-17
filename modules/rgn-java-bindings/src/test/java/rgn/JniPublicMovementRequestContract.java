// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static rgn.JniProfileContract.movementAt;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.support.Revision;
import rgn.support.Status;

/** Data-only requests reach the native resolver without rebuilding a selection/catalogue. */
public final class JniPublicMovementRequestContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final String MOVE = "move\u0000é";
    private static final NavigationRequest NAV = new NavigationRequest(
        new Revision(20, 1), Optional.empty(), Optional.empty(), OptionalLong.empty());
    private static final MovementRequest.Limits LIMITS = limits(WORK, BYTES, BYTES, BYTES, 4);
    private static MovementRequest.Limits limits(long work, long wire, long input, long tables,
                                                 long entries) {
        return new MovementRequest.Limits(
            new NavigationRequest.Limits(work, 4096, entries, 4096, 8, 8), wire, input, tables);
    }
    private static MovementRequest changed(boolean selection) {
        return new MovementRequest(
            selection ? Optional.of(List.of(MOVE)) : Optional.empty(),
            List.of(new MovementRequest.Patch(
                MOVE, Optional.of(new MovementRequest.Objective(new Revision(13, 2), 3, 7, 2)),
                Optional.of(new MovementRequest.Generation(.5, List.of(1.0))))));
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void refused(NativeProfile.MovementBuild result) {
        require(result.report().status() != Status.READY && result.profile().isEmpty() &&
                    result.requestReport().navigation().isEmpty() &&
                    result.requestReport().configuration().isEmpty(),
                "no partial native request " + result);
    }
    private static void composition() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var source = movementAt(f.profile, 0, 4096, 8, WORK).movement().orElseThrow();
            var result = f.profile.request(NAV, changed(true), LIMITS);
            require(result.report().status() == Status.READY, "native changed request " + result);
            try (var child = result.profile().orElseThrow()) {
                var report = result.requestReport();
                var config = report.configuration().orElseThrow();
                require(report.navigation().orElseThrow().configuration().effective().equals(
                            NAV.revision()) &&
                            config.selectionOrigin() == Origin.REQUEST &&
                            config.changedEntries() == 1 && config.selected() == 1 &&
                            !config.sharedTable(),
                        "actual changed table/provenance");
                require(report.inputPeakBytes() > 0 && report.tablesResidentBytes() > 0 &&
                            report.work() > 0,
                        "actual conversion/table counters");
                var data = movementAt(child, 0, 4096, 8, WORK).movement().orElseThrow();
                var before = source.entry().description().orElseThrow();
                var after = data.entry().description().orElseThrow();
                require(data.entry().model().equals(new Revision(13, 2)) &&
                            data.objectiveOrigin() == Origin.REQUEST &&
                            data.generationOrigin() == Origin.REQUEST &&
                            data.definitionOrigin() == source.definitionOrigin() &&
                            after.costPerSecond() == 3 && after.fixedCost() == 7 &&
                            after.priority() == 2 &&
                            after.maximumSpeed() == before.maximumSpeed() &&
                            after.maximumAcceleration() == before.maximumAcceleration() &&
                            after.maximumRange() == before.maximumRange() &&
                            after.endpoints().equals(before.endpoints()) &&
                            after.contact().equals(before.contact()),
                        "objective preserves real physics");
                require(data.entry().generation().maximumDistance() == .5 &&
                            data.entry().generation().durations().equals(List.of(1.0)),
                        "native generation restriction");
                f.profile.close();
                require(child.movementConfiguration(false).orElseThrow().equals(config),
                        "independent child report");
            }
        }
    }
    private static void contracts() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var inherited =
                f.profile.request(NAV, new MovementRequest(Optional.empty(), List.of()), LIMITS);
            require(inherited.report().status() == Status.READY &&
                        inherited.requestReport().configuration().orElseThrow().selected() == 1 &&
                        inherited.requestReport().configuration().orElseThrow().sharedTable(),
                    "absence shares original selection");
            inherited.profile().orElseThrow().close();
            var empty = f.profile.request(
                NAV, new MovementRequest(Optional.of(List.of()), List.of()), LIMITS);
            require(empty.report().status() == Status.READY &&
                        empty.requestReport().configuration().orElseThrow().selected() == 0,
                    "explicit empty selection");
            empty.profile().orElseThrow().close();
            for (var data :
                 List.of(new MovementRequest(Optional.of(List.of("unselected")), List.of()),
                         new MovementRequest(Optional.of(List.of(MOVE, MOVE)), List.of()),
                         new MovementRequest(
                             Optional.empty(),
                             List.of(new MovementRequest.Patch(
                                 MOVE, Optional.empty(),
                                 Optional.of(new MovementRequest.Generation(2, List.of(1.0)))))),
                         new MovementRequest(
                             Optional.empty(),
                             List.of(new MovementRequest.Patch(
                                 MOVE, Optional.empty(),
                                 Optional.of(new MovementRequest.Generation(.5, List.of(2.0)))))),
                         new MovementRequest(Optional.empty(),
                                             List.of(new MovementRequest.Patch(
                                                 MOVE,
                                                 Optional.of(new MovementRequest.Objective(
                                                     new Revision(13, 1), 3, 7, 2)),
                                                 Optional.empty()))))) {
                refused(f.profile.request(NAV, data, LIMITS));
            }
            var good = f.profile.request(NAV, changed(false), limits(WORK, BYTES, BYTES, BYTES, 1));
            require(good.report().status() == Status.READY, "one patch fits one entry cap");
            good.profile().orElseThrow().close();
            var selected =
                f.profile.request(NAV, changed(true), limits(WORK, BYTES, BYTES, BYTES, 1));
            require(selected.report().status() == Status.READY,
                    "selection and patches each obey the entry cap");
            selected.profile().orElseThrow().close();
            var deniedKey = new MovementRequest.Limits(
                new NavigationRequest.Limits(WORK, 4096, 4, 0, 8, 8), BYTES, BYTES, BYTES);
            refused(f.profile.request(NAV, changed(true), deniedKey));
            refused(f.profile.request(
                NAV,
                new MovementRequest(Optional.empty(),
                                    List.of(changed(false).overrides().getFirst(),
                                            changed(false).overrides().getFirst())),
                LIMITS));
        }
        permissions();
    }
    private static void permissions() {
        var entry = new MovementCatalogue.Entry(
            MOVE,
            new MovementCatalogue.Declared(new Revision(13, 1),
                                           JniModelOwnersContract.description(false)),
            new MovementCatalogue.Generation(1, List.of(1.0)));
        try (var catalogue =
                 NativeCatalogue
                     .create(new Revision(1, 1), List.of(entry),
                             new NativeCatalogue.Limits(4, 4096, 8, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var selection =
                 NativeSelection
                     .create(catalogue, List.of(MOVE), List.of(),
                             new NativeSelection.Limits(4, 4096, 8, BYTES, BYTES, WORK, BYTES))
                     .selection()
                     .orElseThrow()) {
            var base = JniProfileContract.setupInput(Optional.empty());
            var input = new NativeProfile.Input(
                base.common(), base.profile(), base.revisions(), Optional.of(selection),
                Optional.of(new MovementRequest.Policy(false, false, false)), base.internalPolicy(),
                base.externalPolicy(), base.commonRepair(), base.repair());
            try (var root = NativeProfile.create(input, JniProfileContract.setupLimits(WORK, BYTES))
                                .profile()
                                .orElseThrow()) {
                refused(root.request(NAV, changed(true), LIMITS));
                refused(root.request(NAV, changed(false), LIMITS));
                var inherited =
                    root.request(NAV, new MovementRequest(Optional.empty(), List.of()), LIMITS);
                require(inherited.report().status() == Status.READY,
                        "denied overrides still allow inheritance");
                inherited.profile().orElseThrow().close();
            }
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static MovementRequest polluted(boolean keys) {
        List values = List.of(42);
        return keys ? new MovementRequest(Optional.of(values), List.of())
                    : new MovementRequest(Optional.empty(), values);
    }
    private static void ownership() throws Exception {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            for (boolean keys : new boolean[] {false, true}) {
                try {
                    f.profile.request(NAV, polluted(keys), LIMITS);
                    throw new AssertionError("erased element type accepted");
                } catch (ClassCastException expected) {
                    require(f.profile.movementConfiguration(false).orElseThrow().selected() == 1,
                            "conversion failure preserves owner");
                }
            }
            var failure = new AtomicReference<Throwable>();
            var t = new Thread(() -> {
                try {
                    f.profile.request(NAV, changed(true), LIMITS);
                } catch (Throwable e) {
                    failure.set(e);
                }
            });
            t.start();
            t.join();
            require(failure.get() instanceof PlanningException p &&
                        p.report().status() == Status.WRONG_THREAD,
                    "public wrong-thread diagnostic");
            f.host.during = () -> {
                try {
                    f.profile.request(NAV, changed(true), LIMITS);
                    throw new AssertionError("nested mutation");
                } catch (PlanningException e) {
                    require(e.report().status() == Status.REENTRANT, "public reentrance");
                }
            };
            f.open(null);
            f.finish();
            f.host.during = null;
            var built = f.profile.request(NAV, changed(true), LIMITS);
            f.profile.close();
            try (var child = built.profile().orElseThrow()) {
                var chained =
                    child.request(new NavigationRequest(new Revision(20, 2), Optional.empty(),
                                                        Optional.empty(), OptionalLong.empty()),
                                  changed(true), LIMITS);
                refused(chained);
            }
        }
    }
    private static void resources() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var result = f.profile.request(NAV, changed(true), LIMITS);
            require(result.report().status() == Status.READY, "baseline request");
            long exact = result.requestReport().work(),
                 peak = result.requestReport().inputPeakBytes(),
                 tables = result.requestReport().tablesPeakBytes();
            result.profile().orElseThrow().close();
            var exactWork =
                f.profile.request(NAV, changed(true), limits(exact, BYTES, BYTES, BYTES, 4));
            require(exactWork.report().status() == Status.READY &&
                        exactWork.requestReport().work() == exact,
                    "exact cumulative work");
            exactWork.profile().orElseThrow().close();
            refused(
                f.profile.request(NAV, changed(true), limits(exact - 1, BYTES, BYTES, BYTES, 4)));
            for (var cap :
                 List.of(limits(0, BYTES, BYTES, BYTES, 4), limits(WORK, 0, BYTES, BYTES, 4),
                         limits(WORK, BYTES, 0, BYTES, 4), limits(WORK, BYTES, BYTES, 0, 4),
                         limits(WORK, BYTES, BYTES, BYTES, 0)))
                refused(f.profile.request(NAV, changed(true), cap));
            var precise =
                f.profile.request(NAV, changed(true), limits(WORK, peak, peak, tables, 4));
            require(precise.report().status() == Status.READY,
                    "exact scratch/tables " + precise.report());
            precise.profile().orElseThrow().close();
            refused(
                f.profile.request(NAV, changed(true), limits(WORK, peak - 1, peak - 1, tables, 4)));
            refused(f.profile.request(NAV, changed(true), limits(WORK, peak, peak, tables - 1, 4)));
            System.out.println("Public movement request: work=" + exact +
                               ", conversionPeak=" + peak + ", tablePeak=" + tables);
        }
    }
    private static void consumers() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var built = f.profile.request(NAV, changed(true), LIMITS);
            try (var child = built.profile().orElseThrow()) {
                f.profile.close();
                var phase = child.prepareSteeringPhase(f.request(), f.host);
                require(phase.diagnostics().status() == Status.READY,
                        "revised model executes " + phase);
                f.phase = phase.phase().orElseThrow();
                child.close();
                f.finish();
                require(f.driver.current.time() == 1 &&
                            f.driver.current.state().position().x() == .5,
                        "actual revised physical journey");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI public movement request " + args[1] + ": OK");
    }
}
