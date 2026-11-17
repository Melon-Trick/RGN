// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.movement.BoundModel;
import rgn.internal.jni.navigation.profile.BoundProfile;
import rgn.navigation.profile.NavigationProfile.ModelCaptureLimits;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.internal.jni.movement.catalogue.BoundSelection;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.profile.NativeProfile.Input;
import rgn.internal.jni.navigation.profile.NativeProfile.SetupLimits;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.HostMovementModel;
import rgn.movement.catalogue.MovementCatalogue.Declared;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.Generation;
import rgn.movement.catalogue.MovementCatalogue.Hosted;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.movement.catalogue.MovementCatalogue.Limits;
import rgn.movement.catalogue.MovementCatalogue.SelectionLimits;
import rgn.movement.preparation.PreparedMovement.SamplingLimits;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.profile.ProfileComposition;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.JniModelOwnersContract.description;
import static rgn.JniModelOwnersContract.prepare;

/** Setup-to-profile uses the actual shared native converter and a single grant, no test peer. */
public final class JniProfileSetupContract {
    private static final long BYTES = 65536, WORK = 100000;
    private static final Revision MODEL = new Revision(Long.MIN_VALUE + 3, 9);
    private static final Limits CATALOGUE = new Limits(16, 4096, 64, BYTES, BYTES, WORK, BYTES);
    private static final SelectionLimits SELECT = new SelectionLimits(16, 4096, 64, BYTES);
    private static final NativeSelection.Limits CAPTURE =
        new NativeSelection.Limits(64, 4096, 64, BYTES, BYTES, WORK, BYTES);
    private static final NativeProfile.InspectionLimits READ =
        new NativeProfile.InspectionLimits(4096, 64, 64, WORK);
    private static Input input() { return JniProfileContract.setupInput(Optional.empty()); }
    private static SetupLimits limits(long work, long bytes) {
        return JniProfileContract.setupLimits(work, bytes);
    }
    private static Entry entry(String key, Revision model) {
        return new Entry(key, new Declared(model, description(false)),
                         new Generation(100, List.of(1.0, 2.0)));
    }
    private static BoundCatalogue catalogue() {
        return (BoundCatalogue)BoundCatalogue
            .create(new Revision(90, 1), List.of(entry("base", MODEL)), CATALOGUE)
            .catalogue()
            .orElseThrow();
    }
    private static BoundSelection setup(BoundCatalogue source) {
        return (BoundSelection)source.select(List.of("base"), List.of(), SELECT);
    }
    private static Input captured(Input source, NativeSelection selection) {
        return new Input(source.common(), source.profile(), source.revisions(),
                         Optional.of(selection), source.movementPolicy(), source.internalPolicy(),
                         source.externalPolicy(), source.commonRepair(), source.repair());
    }
    private static NativeProfile.Build create(Input input, BoundSelection setup,
                                              SetupLimits limits) {
        return NativeProfile.create(input, setup, BYTES, limits);
    }
    private static NativeProfile profile(NativeProfile.Build build) {
        require(build.report().status() == Status.READY, "profile " + build.report());
        return build.profile().orElseThrow();
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static void composition() {
        try (var catalogue = catalogue(); var setup = setup(catalogue)) {
            var selection = setup.capture(CAPTURE);
            var whole = create(input(), setup, limits(WORK, BYTES));
            try (var snapshot = selection.selection().orElseThrow();
                 var integrated = profile(whole)) {
                var separate =
                    NativeProfile.create(captured(input(), snapshot), limits(WORK, BYTES));
                try (var baseline = profile(separate)) {
                    require(integrated.read(false, READ)
                                .info()
                                .equals(baseline.read(false, READ).info()),
                            "same native resolved configuration and provenance");
                    long expected = selection.report().statistics().work() +
                                    separate.report().statistics().work();
                    require(whole.report().statistics().work() == expected,
                            "one native grant accounts for both existing phases exactly");
                    require(
                        whole.report().statistics().conversionPeakBytes() ==
                            Math.max(selection.report().statistics().conversionPeakBytes(),
                                     separate.report().statistics().conversionPeakBytes()),
                        "one scratch resource reports the actual peak, no retained conversion copies");
                    try (var shared = profile(integrated.share(BYTES))) {
                        require(shared.read(false, READ)
                                    .info()
                                    .equals(integrated.read(false, READ).info()),
                                "same owner share path");
                    }
                }
            }
        }
    }
    private static void contracts() {
        try (var catalogue = catalogue(); var setup = setup(catalogue);
             var snapshot = setup.capture(CAPTURE).selection().orElseThrow()) {
            expect(IllegalArgumentException.class,
                   () -> create(captured(input(), snapshot), setup, limits(WORK, BYTES)));
            expect(NullPointerException.class, () -> create(null, setup, limits(WORK, BYTES)));
            expect(NullPointerException.class, () -> create(input(), null, limits(WORK, BYTES)));
            expect(IllegalArgumentException.class,
                   () -> NativeProfile.create(input(), setup, -1, limits(WORK, BYTES)));
            try (var unknown =
                     (BoundSelection)catalogue.select(List.of("missing"), List.of(), SELECT)) {
                var refused = create(input(), unknown, limits(WORK, BYTES));
                require(refused.report().status() != Status.READY && refused.profile().isEmpty(),
                        "actual resolver refuses unknown setup without a partial owner");
            }
            require(catalogue.find("base", new InspectionLimits(4096, 64, BYTES)).status() ==
                        Status.READY,
                    "refusals preserve original setup directory");
        }
    }
    private static void ownership() throws Exception {
        var catalogue = catalogue();
        var setup = setup(catalogue);
        catalogue.close();
        try (setup) {
            var failure = new AtomicReference<Throwable>();
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        create(input(), setup, limits(WORK, BYTES));
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException,
                    "actual native catalogue owner enforces source thread");
            try (var result = profile(create(input(), setup, limits(WORK, BYTES)))) {
                setup.close();
                require(result.read(false, READ).info().orElseThrow().movements() == 1,
                        "profile owns captured data after caller setup/directory close");
            }
            expect(IllegalStateException.class, () -> create(input(), setup, limits(WORK, BYTES)));
        }
        try (var base = catalogue(); var selected = setup(base)) {
            var rows = new AbstractList<Entry>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Entry get(int index) {
                    expect(IllegalStateException.class,
                           () -> create(input(), selected, limits(WORK, BYTES)));
                    return entry("other", new Revision(92, 1));
                }
            };
            try (var derived = base.derive(new Revision(90, 2), rows, List.of(), CATALOGUE)
                                   .catalogue()
                                   .orElseThrow()) {
                require(derived.inspect(BYTES).status() == Status.READY,
                        "same Call barrier rejects reentrance before setup capture");
            }
        }
    }
    private static void resources() {
        try (var catalogue = catalogue(); var setup = setup(catalogue)) {
            var whole = create(input(), setup, limits(WORK, BYTES));
            long work = whole.report().statistics().work();
            long scratch = whole.report().statistics().conversionPeakBytes();
            profile(whole).close();
            try (var exact = profile(create(input(), setup, limits(work, scratch)))) {
                require(exact.inspect().status() == Status.READY, "exact cumulative work and peak");
            }
            var shortWork = create(input(), setup, limits(work - 1, BYTES));
            require(shortWork.report().status() == Status.WORK_LIMIT &&
                        shortWork.profile().isEmpty() &&
                        shortWork.report().statistics().work() <= work - 1,
                    "one shared credit short");
            var zero = create(input(), setup, limits(0, BYTES));
            require(zero.report().status() == Status.WORK_LIMIT &&
                        zero.report().statistics().work() == 0 &&
                        zero.report().statistics().conversionPeakBytes() == 0,
                    "zero has no row allocations");
            var shortScratch = create(input(), setup, limits(WORK, scratch - 1));
            require(shortScratch.report().status() == Status.MEMORY_LIMIT &&
                        shortScratch.profile().isEmpty(),
                    "common scratch peak one byte short");
            var zeroSelection = NativeProfile.create(input(), setup, 0, limits(WORK, BYTES));
            require(zeroSelection.report().status() == Status.MEMORY_LIMIT &&
                        zeroSelection.profile().isEmpty(),
                    "explicit selection resident cap zero");
            var root = limits(WORK, BYTES);
            var caps = root.capture();
            var noItems = new SetupLimits(
                root.work(), root.maximumHandleBytes(), root.conversion(),
                new ProfileComposition.CaptureLimits(caps.maximumKeyBytes(), caps.maximumPasses(),
                                                     caps.maximumWeights(), 0,
                                                     caps.maximumDurations(), caps.maximumBytes()),
                root.staging(), root.resolution());
            var denied = create(input(), setup, noItems);
            require(denied.report().status() == Status.MEMORY_LIMIT && denied.profile().isEmpty() &&
                        denied.report().statistics().conversionPeakBytes() == 0,
                    "selection aggregate count refused before conversion arrays");
            var first = setup.capture(CAPTURE);
            try (var snapshot = first.selection().orElseThrow()) {
                long selectionBytes = first.report().statistics().peakBytes();
                try (var exactSelection = profile(NativeProfile.create(
                         input(), setup, selectionBytes, limits(WORK, BYTES)))) {
                    require(exactSelection.inspect().status() == Status.READY,
                            "exact native selection payload cap");
                }
                var shortSelection =
                    NativeProfile.create(input(), setup, selectionBytes - 1, limits(WORK, BYTES));
                require(shortSelection.report().status() == Status.MEMORY_LIMIT &&
                            shortSelection.profile().isEmpty(),
                        "selection payload one byte short");
                var second = NativeProfile.create(captured(input(), snapshot), limits(WORK, BYTES));
                long separateWork = second.report().statistics().work();
                profile(second).close();
                long individualGrant = Math.max(first.report().statistics().work(), separateWork);
                require(individualGrant < work, "both phases consume positive credits");
                var bounded = create(input(), setup, limits(individualGrant, BYTES));
                require(bounded.report().status() == Status.WORK_LIMIT &&
                            bounded.profile().isEmpty(),
                        "cannot reuse one individual grant for both phases");
            }
        }
    }
    private static void consumers() {
        try (var host = BoundModel.hosted(MODEL, false, BYTES, new JniModelOwnersContract.Host(),
                                          HostMovementModel.Capabilities.NONE)) {
            var source = (BoundCatalogue)BoundCatalogue
                             .create(new Revision(90, 1),
                                     List.of(new Entry("base", new Hosted(MODEL, host),
                                                       new Generation(100, List.of(2.0)))),
                                     CATALOGUE)
                             .catalogue()
                             .orElseThrow();
            var setup = setup(source);
            source.close();
            var built = create(input(), setup, limits(WORK, BYTES));
            setup.close();
            try (var owner = profile(built);
                 var model = BoundProfile.adopt(owner)
                                 .modelAt(0, new ModelCaptureLimits(BYTES, BYTES, WORK))
                                 .model()
                                 .orElseThrow();
                 var prepared = prepare(model, new JniModelOwnersContract.World())) {
                expect(PlanningException.class, host::close);
                require(prepared.sample(1, new SamplingLimits(WORK, BYTES, 0)).status() ==
                            Status.READY,
                        "real model preparation survives source/setup retirement");
            }
        }
        var axes = new Axes(Optional.empty(), Optional.empty(), Optional.of("rgn.stop"),
                            Optional.empty(), Optional.empty(), Optional.empty(), false);
        var choice =
            NativeChoice
                .builtinRecipe(axes, new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES))
                .choice()
                .orElseThrow();
        try (var source = catalogue(); var setup = setup(source)) {
            var owner = profile(create(JniProfileContract.setupInput(Optional.of(choice)), setup,
                                       limits(WORK, BYTES)));
            choice.close();
            setup.close();
            try (owner; var sharedChoice = owner.choice(false, BYTES).choice().orElseThrow()) {
                require(owner.read(false, READ)
                            .info()
                            .orElseThrow()
                            .values()
                            .steeringChoice()
                            .isPresent(),
                        "profile retains actual steering choice after original close");
                require(sharedChoice.inspect(new NativeChoice.InspectionLimits(4096, 64, 64, WORK))
                                .status() == Status.READY,
                        "choice capture follows existing owner protocol");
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
        System.out.println("JNI profile setup " + args[1] + ": passed");
    }
}
