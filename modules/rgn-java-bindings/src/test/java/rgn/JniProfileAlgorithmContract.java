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
