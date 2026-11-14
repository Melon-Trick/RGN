// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.profile.NativeProfile.Input;
import rgn.internal.jni.navigation.profile.NativeProfile.Settings;
import rgn.internal.jni.navigation.profile.NativeProfile.SetupLimits;
import rgn.internal.jni.navigation.profile.NativeProfile.Overrides;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairSelection;
import rgn.internal.jni.navigation.profile.NativeProfile.Repair;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairRequest;
import rgn.navigation.configuration.ConfigurationIssue;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.support.Revision;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Status;

/** Deferred builder selections reach the native profile without any Java key catalogue. */
public final class JniProfileAlgorithmContract {
    private static final long BYTES = 65536, WORK = 100000;
    private static final NativeProfile.InspectionLimits READ =
        new NativeProfile.InspectionLimits(BYTES, 64, 64, WORK);
    private static Input input(AlgorithmKey key) {
        var base = JniProfileContract.setupInput(Optional.empty());
        var common = base.common();
        var values =
            new Settings(key, common.search(), common.checks(), common.sequence(),
                         common.execution(), common.maximumPathBytes(), common.incremental(),
                         common.steering(), common.smoothing(), common.following(),
                         common.steeringAvoidance(), common.steeringChoice(), common.domains());
        return new Input(values, base.profile(), base.revisions(), Optional.empty(),
                         Optional.empty(), base.internalPolicy(), base.externalPolicy(),
                         base.commonRepair(), base.repair());
    }
    private static Overrides strategy(AlgorithmKey key) {
        var empty = Overrides.none();
        return new Overrides(Optional.of(key), empty.search(), empty.checks(), empty.sequence(),
                             empty.execution(), empty.maximumPathBytes(), empty.incremental(),
                             empty.steering(), empty.smoothing(), empty.following(),
                             empty.steeringAvoidance(), empty.steeringChoice(), empty.domains());
    }
    private static Input layered() {
        var base = input(AlgorithmKey.of(SearchStrategy.A_STAR));
        return new Input(
            base.common(), strategy(AlgorithmKey.of(SearchStrategy.DIJKSTRA)), base.revisions(),
            base.selection(), base.movementPolicy(), base.internalPolicy(), base.externalPolicy(),
            Optional.of(new RepairSelection(AlgorithmKey.of(IncrementalStrategy.LPA_STAR), BYTES,
                                            32, new Revision(14, 1))),
            Optional.of(new RepairSelection(AlgorithmKey.of(IncrementalStrategy.D_STAR_LITE), BYTES,
                                            64, new Revision(15, 1))));
    }
    private static NativeProfile.Request request(AlgorithmKey search, AlgorithmKey repair) {
        return new NativeProfile.Request(
            strategy(search), new Revision(20, 1),
            Optional.of(
                new RepairRequest(new Revision(21, 1), Optional.of(new Repair(repair, BYTES, 16)))),
            Optional.empty(), false);
    }
    private static NativeProfile.RequestLimits requestLimits(long work, long scratch, long keys) {
        var setup = limits(work, scratch, keys);
        return new NativeProfile.RequestLimits(work, setup.maximumHandleBytes(), setup.conversion(),
                                               setup.resolution());
    }
    private static void layers() {
        try (var root = profile(NativeProfile.create(layered(), limits(WORK, BYTES, BYTES)))) {
            var selected = root.read(false, READ).info().orElseThrow();
            var repair = root.read(true, READ).info().orElseThrow();
            require(
                selected.values().strategy().equals("rgn.dijkstra") &&
                    selected.origins().stream().anyMatch(value
                                                         -> value.section() == Section.STRATEGY &&
                                                                value.origin() == Origin.PROFILE),
                "typed profile search overrides common");
            require(repair.values().strategy().equals("rgn.dstarlite") &&
                        repair.repairOrigin().orElseThrow() == Origin.PROFILE &&
                        repair.repairRevision().orElseThrow().equals(new Revision(15, 1)),
                    "typed profile repair wins with native revision/provenance");
            try (var child =
                     profile(root.request(request(AlgorithmKey.of(SearchStrategy.A_STAR),
                                                  AlgorithmKey.of(IncrementalStrategy.D_STAR)),
                                          requestLimits(WORK, BYTES, BYTES)))) {
                var search = child.read(false, READ).info().orElseThrow();
                var fixed = child.read(true, READ).info().orElseThrow();
                require(
                    search.values().strategy().equals("rgn.astar") &&
                        search.origins().stream().anyMatch(value
                                                           -> value.section() == Section.STRATEGY &&
                                                                  value.origin() == Origin.REQUEST),
                    "typed request search provenance");
                require(fixed.values().strategy().equals("rgn.dstar") &&
                            fixed.repairOrigin().orElseThrow() == Origin.REQUEST &&
                            fixed.repairRevision().orElseThrow().equals(new Revision(21, 1)),
                        "typed request repair provenance");
                require(root.read(true, READ)
                            .info()
                            .orElseThrow()
                            .values()
                            .strategy()
                            .equals("rgn.dstarlite"),
                        "request leaves root immutable");
            }
        }
    }
    private static SetupLimits limits(long work, long scratch, long keys) {
        var base = JniProfileContract.setupLimits(work, scratch);
        return new SetupLimits(work, base.maximumHandleBytes(),
                               new NativeProfile.ConversionLimits(scratch, keys,
                                                                  base.conversion().passes(),
                                                                  base.conversion().weights()),
                               base.capture(), base.staging(), base.resolution());
    }
    private static NativeProfile.Build create(AlgorithmKey key) {
        return NativeProfile.create(input(key), limits(WORK, BYTES, BYTES));
    }
    private static NativeProfile profile(NativeProfile.Build built) {
        require(built.report().status() == Status.READY, "profile " + built.report());
        return built.profile().orElseThrow();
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
    private static void values() {
        layers();
        var literal = "host.custom\u0000\u00e9";
        var selected = AlgorithmKey.of(literal);
        require(selected.literal() == literal && selected.builtin() == null &&
                    selected.minimumRetainedBytes() == literal.length(),
                "deferred immutable literal");
        for (var value : SearchStrategy.values()) {
            var key = AlgorithmKey.of(value);
            require(key.literal() == null && key.builtin() == value &&
                        key.minimumRetainedBytes() == 0,
                    "no key characters retained for builtin");
            var expected = value == SearchStrategy.A_STAR ? "rgn.astar" : "rgn.dijkstra";
            try (var owner = profile(create(key))) {
                require(owner.read(false, READ)
                            .info()
                            .orElseThrow()
                            .values()
                            .strategy()
                            .equals(expected),
                        "canonical key comes from native catalogue");
            }
        }
        for (var value : IncrementalStrategy.values())
            require(AlgorithmKey.of(value).builtin() == value, "incremental descriptor retained");
        for (var value : Strategy.values())
            require(AlgorithmKey.of(value).builtin() == value, "smoothing descriptor retained");
        require(List.of(AlgorithmKey.class.getDeclaredFields())
                    .stream()
                    .noneMatch(field -> field.getType().getName().startsWith("java.lang.foreign")),
                "shared value owns no FFM layout or segment");
        var builtin = create(AlgorithmKey.of(SearchStrategy.A_STAR));
        var named = create(AlgorithmKey.of("rgn.astar"));
        try (var first = profile(builtin); var second = profile(named)) {
            require(first.read(false, READ).info().equals(second.read(false, READ).info()),
                    "typed and literal values resolve identically");
        }
    }
    private static void contracts() {
        var layeredValue = layered();
        var none = new NativeProfile.Policy(false, false, false, false, false, false, false, false,
                                            false, false, false, false);
        var deniedInput = new Input(
            layeredValue.common(), layeredValue.profile(), layeredValue.revisions(),
            layeredValue.selection(), layeredValue.movementPolicy(), layeredValue.internalPolicy(),
            Optional.of(none), layeredValue.commonRepair(), layeredValue.repair());
        try (var root = profile(NativeProfile.create(deniedInput, limits(WORK, BYTES, BYTES)))) {
            var denied = root.request(request(AlgorithmKey.of(IncrementalStrategy.LPA_STAR),
                                              AlgorithmKey.of("bad\ud800")),
                                      requestLimits(WORK, 0, 0));
            require(denied.report().issue() == ConfigurationIssue.FORBIDDEN_OVERRIDE &&
                        denied.profile().isEmpty() &&
                        denied.report().statistics().conversionPeakBytes() == 0,
                    "permission refusal precedes wrong-family/UTF-8 decode under zero input caps");
        }
        var base = input(AlgorithmKey.of(SearchStrategy.A_STAR));
        var wrongProfile = new Input(
            base.common(), strategy(AlgorithmKey.of(IncrementalStrategy.D_STAR)), base.revisions(),
            base.selection(), base.movementPolicy(), base.internalPolicy(), base.externalPolicy(),
            Optional.empty(), Optional.empty());
        var refused = NativeProfile.create(wrongProfile, limits(WORK, BYTES, BYTES));
        require(refused.report().status() == Status.INVALID && refused.profile().isEmpty(),
                "wrong profile strategy family has no partial owner");
        var wrongRepair =
            new Input(base.common(), base.profile(), base.revisions(), base.selection(),
                      base.movementPolicy(), base.internalPolicy(), base.externalPolicy(),
                      Optional.of(new RepairSelection(AlgorithmKey.of(SearchStrategy.A_STAR), BYTES,
                                                      32, new Revision(14, 1))),
                      Optional.empty());
        var repairRefused = NativeProfile.create(wrongRepair, limits(WORK, BYTES, BYTES));
        require(repairRefused.report().status() == Status.INVALID &&
                    repairRefused.profile().isEmpty(),
                "static builtin cannot masquerade as an incremental repair");

        expect(NullPointerException.class, () -> AlgorithmKey.of((String)null));
        expect(NullPointerException.class, () -> AlgorithmKey.of((SearchStrategy)null));
        for (var value : IncrementalStrategy.values()) {
            var result = create(AlgorithmKey.of(value));
            require(result.report().status() == Status.INVALID && result.profile().isEmpty(),
                    "incremental builtin refused in static search role");
        }
        for (var value : Strategy.values()) {
            var result = create(AlgorithmKey.of(value));
            require(result.report().status() == Status.INVALID && result.profile().isEmpty(),
                    "smoothing builtin refused in static search role");
        }
        for (var key : List.of("", "invalid\ud800")) {
            var result = create(AlgorithmKey.of(key));
            require(result.report().status() == Status.INVALID && result.profile().isEmpty(),
                    "literal syntax refusal does not publish a profile");
        }
        var custom = "host.custom\u0000\u00e9";
        try (var owner = profile(create(AlgorithmKey.of(custom)))) {
            require(owner.read(false, READ).info().orElseThrow().values().strategy().equals(custom),
                    "literal extensions are data, not a fake registered algorithm");
        }
    }
    private static void resources() {
        var selected = layered();
        long keys = List.of("rgn.astar", "rgn.dijkstra", "rgn.lpastar", "rgn.dstarlite")
                        .stream()
                        .mapToLong(String::length)
                        .sum();
        var measuredLayers = NativeProfile.create(selected, limits(WORK, BYTES, BYTES));
        long totalWork = measuredLayers.report().statistics().work();
        profile(measuredLayers).close();
        try (var exact = profile(NativeProfile.create(selected, limits(totalWork, 0, keys)))) {
            require(exact.read(true, READ).info().isPresent(), "all four typed keys fit exactly");
        }
        var shortKeys = NativeProfile.create(selected, limits(WORK, BYTES, keys - 1));
        require(shortKeys.report().status() == Status.MEMORY_LIMIT && shortKeys.profile().isEmpty(),
                "aggregate includes superseded common and selected profile repair keys");
        var shortLayers = NativeProfile.create(selected, limits(totalWork - 1, BYTES, BYTES));
        require(shortLayers.report().status() == Status.WORK_LIMIT &&
                    shortLayers.profile().isEmpty(),
                "layer/repair work remains one grant");

        var typed = AlgorithmKey.of(SearchStrategy.A_STAR);
        var measured = create(typed);
        long work = measured.report().statistics().work();
        profile(measured).close();
        try (var exact = profile(NativeProfile.create(input(typed), limits(work, 0, 9)))) {
            require(exact.inspect().statistics().conversionPeakBytes() == 0,
                    "builtin needs no UTF-8 conversion buffer; standard value storage is separate");
        }
        var keyShort = NativeProfile.create(input(typed), limits(WORK, BYTES, 8));
        require(keyShort.report().status() == Status.MEMORY_LIMIT && keyShort.profile().isEmpty(),
                "aggregate native key cap one short");
        var workShort = NativeProfile.create(input(typed), limits(work - 1, BYTES, BYTES));
        require(workShort.report().status() == Status.WORK_LIMIT && workShort.profile().isEmpty(),
                "shared native work cap one short");
        var literal = NativeProfile.create(input(AlgorithmKey.of("rgn.astar")), limits(WORK, 0, 9));
        require(literal.report().status() == Status.MEMORY_LIMIT && literal.profile().isEmpty(),
                "literal still needs its real bounded UTF-8 scratch");
        var zero = NativeProfile.create(input(typed), limits(0, BYTES, BYTES));
        require(zero.report().status() == Status.WORK_LIMIT &&
                    zero.report().statistics().work() == 0,
                "zero grant unchanged");
    }
    private static void ownership() throws Exception {
        var root = profile(NativeProfile.create(layered(), limits(WORK, BYTES, BYTES)));
        var child = profile(root.request(request(AlgorithmKey.of(SearchStrategy.A_STAR),
                                                 AlgorithmKey.of(IncrementalStrategy.D_STAR)),
                                         requestLimits(WORK, BYTES, BYTES)));
        root.close();
        try (child) {
            require(
                child.read(true, READ).info().orElseThrow().values().strategy().equals("rgn.dstar"),
                "typed request snapshot owns its repair after root close");
        }

        var key = AlgorithmKey.of(SearchStrategy.DIJKSTRA);
        var failure = new AtomicReference<Throwable>();
        Thread.ofPlatform()
            .start(() -> {
                try (var owner = profile(create(key))) {
                    require(owner.read(false, READ).info().isPresent(),
                            "value usable on creating thread");
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "immutable selection is not a confined native owner");
        try (var owner = profile(create(key))) {
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        owner.read(false, READ);
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException,
                    "actual profile remains confined");
        }
    }
    private static void consumers(String library) throws Exception {
        // Existing whole public DSL fixture includes typed search, incremental,
        // smoothing, quotas, closure and physical Ground/Volume consumers.
        ProfileCompositionContract.main(new String[] {library});
        JniSessionContract.main(new String[] {library, "consumers"});
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "values" -> values();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers(args[0]);
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI profile algorithms " + args[1] + ": passed");
    }
}
