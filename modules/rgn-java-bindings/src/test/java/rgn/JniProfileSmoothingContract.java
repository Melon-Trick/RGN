// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.nio.file.Path;
import java.nio.charset.StandardCharsets;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.profile.NativeProfile.Input;
import rgn.internal.jni.navigation.profile.NativeProfile.Settings;
import rgn.internal.jni.navigation.profile.NativeProfile.Overrides;
import rgn.internal.jni.navigation.profile.NativeProfile.SetupLimits;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.navigation.configuration.ConfigurationIssue;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Input declarations share parameters and deferred keys; diagnostics stay output-only. */
public final class JniProfileSmoothingContract {
    private static final long BYTES = 65536, WORK = 100000;
    private static final NativeProfile.InspectionLimits READ =
        new NativeProfile.InspectionLimits(BYTES, 64, 64, WORK);
    private static final PlanSmoothing.Gradient GRADIENT =
        new PlanSmoothing.Gradient(2, .1, 1, .001, 8);
    private static final PlanSmoothing.Natural NATURAL = new PlanSmoothing.Natural(1, .1);
    private static SmoothingSelection selection(List<AlgorithmKey> keys, long bytes) {
        return new SmoothingSelection(
            new PlanSmoothing.Parameters(
                new PlanSmoothing.Limits(16, bytes, 32, 16, 8, 16, BYTES, BYTES),
                Optional.of(GRADIENT), Optional.of(NATURAL)),
            keys);
    }
    private static SmoothingSelection builtin(Strategy... keys) {
        return SmoothingSelection.builtin(new PlanSmoothing.Settings(
            List.of(keys), new PlanSmoothing.Limits(16, BYTES, 32, 16, 8, 16, BYTES, BYTES),
            Optional.of(GRADIENT), Optional.of(NATURAL)));
    }
    private static Input input(SmoothingSelection smoothing) {
        var base = JniProfileContract.setupInput(Optional.empty());
        var common = base.common();
        var values = new Settings(
            AlgorithmKey.of(SearchStrategy.A_STAR), common.search(), common.checks(),
            common.sequence(), common.execution(), common.maximumPathBytes(), common.incremental(),
            common.steering(), Optional.of(smoothing), common.following(),
            common.steeringAvoidance(), common.steeringChoice(), common.domains());
        return new Input(values, base.profile(), base.revisions(), Optional.empty(),
                         Optional.empty(), base.internalPolicy(), base.externalPolicy(),
                         base.commonRepair(), base.repair());
    }
    private static Overrides patch(SmoothingSelection smoothing) {
        var base = Overrides.none();
        return new Overrides(base.strategy(), base.search(), base.checks(), base.sequence(),
                             base.execution(), base.maximumPathBytes(), base.incremental(),
                             base.steering(), Optional.of(smoothing), base.following(),
                             base.steeringAvoidance(), base.steeringChoice(), base.domains());
    }
    private static Input layered(SmoothingSelection common, SmoothingSelection profile) {
        var base = input(common);
        return new Input(base.common(), patch(profile), base.revisions(), base.selection(),
                         base.movementPolicy(), base.internalPolicy(), base.externalPolicy(),
                         base.commonRepair(), base.repair());
    }
    private static SetupLimits limits(long work, long scratch, long keys, long passes) {
        var base = JniProfileContract.setupLimits(work, scratch);
        return new SetupLimits(
            work, base.maximumHandleBytes(),
            new NativeProfile.ConversionLimits(scratch, keys, passes, base.conversion().weights()),
            base.capture(), base.staging(), base.resolution());
    }
    private static NativeProfile profile(NativeProfile.Build value) {
        require(value.report().status() == Status.READY, "profile " + value.report());
        return value.profile().orElseThrow();
    }
    private static NativeProfile create(Input value) {
        return profile(NativeProfile.create(value, limits(WORK, BYTES, BYTES, 64)));
    }
    private static PlanSmoothing.Configuration read(NativeProfile value) {
        return value.read(false, READ).info().orElseThrow().values().smoothing().orElseThrow();
    }
    private static NativeProfile.Request request(SmoothingSelection value) {
        return new NativeProfile.Request(patch(value), new Revision(20, 1), Optional.empty(),
                                         Optional.empty(), false);
    }
    private static NativeProfile.RequestLimits requestLimits(long scratch, long keys, long passes) {
        var setup = limits(WORK, scratch, keys, passes);
        return new NativeProfile.RequestLimits(WORK, setup.maximumHandleBytes(), setup.conversion(),
                                               setup.resolution());
    }
    private static void require(boolean accepted, String message) {
        if (!accepted)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static void composition() {
        var keys = List.of("rgn.greedy-shortcut", "rgn.catmull-rom", "rgn.gradient-descent",
                           "rgn.binding-host", "rgn.natural-cubic", "rgn.cubic-b-spline",
                           "rgn.auto-optimal", "rgn.auto-comfort", "rgn.auto-balanced",
                           "rgn.ground-funnel");
        try (var owner = create(input(builtin(Strategy.values())))) {
            var value = read(owner);
            require(value.strategies().equals(keys), "canonical native keys for all builtins");
            require(value.gradient().orElseThrow().equals(GRADIENT) &&
                        value.natural().orElseThrow().equals(NATURAL) &&
                        value.maximumPasses() == 16 && value.maximumAttempts() == 32 &&
                        value.maximumSpan() == 16 && value.maximumModels() == 8 &&
                        value.maximumFixedJunctions() == 16 && value.scratchBytes() == BYTES &&
                        value.outputBytes() == BYTES,
                    "all input parameters copied");
        }
        var selected =
            selection(List.of(AlgorithmKey.of(Strategy.CATMULL_ROM), AlgorithmKey.of("host.custom"),
                              AlgorithmKey.of(Strategy.CATMULL_ROM)),
                      BYTES);
        try (var root = create(layered(builtin(Strategy.NATURAL_CUBIC), selected))) {
            require(read(root).strategies().equals(
                        List.of("rgn.catmull-rom", "host.custom", "rgn.catmull-rom")),
                    "ordered mixed keys and duplicates preserved");
            require(root.read(false, READ)
                        .info()
                        .orElseThrow()
                        .origins()
                        .stream()
                        .anyMatch(value
                                  -> value.section() == Section.SMOOTHING &&
                                         value.origin() == Origin.PROFILE),
                    "native profile precedence");
            try (var child = profile(root.request(request(builtin(Strategy.GREEDY_SHORTCUT)),
                                                  requestLimits(BYTES, BYTES, 64)))) {
                require(read(child).strategies().equals(List.of("rgn.greedy-shortcut")),
                        "request replaces ordered passes");
                require(child.read(false, READ)
                            .info()
                            .orElseThrow()
                            .origins()
                            .stream()
                            .anyMatch(value
                                      -> value.section() == Section.SMOOTHING &&
                                             value.origin() == Origin.REQUEST),
                        "native request provenance");
                require(read(root).strategies().equals(
                            List.of("rgn.catmull-rom", "host.custom", "rgn.catmull-rom")),
                        "root remains unchanged");
            }
        }
    }
    private static void contracts() {
        var wrong = selection(List.of(AlgorithmKey.of(SearchStrategy.A_STAR)), BYTES);
        var refused = NativeProfile.create(input(wrong), limits(WORK, BYTES, BYTES, 64));
        require(refused.report().status() == Status.INVALID && refused.profile().isEmpty(),
                "wrong builtin family refused");
        var malformed = selection(List.of(AlgorithmKey.of("bad" + (char)0xd800)), BYTES);
        var invalid = NativeProfile.create(input(malformed), limits(WORK, BYTES, BYTES, 64));
        require(invalid.report().status() == Status.INVALID && invalid.profile().isEmpty(),
                "malformed literal refused");
        var base = input(builtin(Strategy.NATURAL_CUBIC));
        var none = new NativeProfile.Policy(false, false, false, false, false, false, false, false,
                                            false, false, false, false);
        var denied = new Input(base.common(), base.profile(), base.revisions(), base.selection(),
                               base.movementPolicy(), base.internalPolicy(), Optional.of(none),
                               base.commonRepair(), base.repair());
        try (var root = create(denied)) {
            for (var value : List.of(wrong, malformed)) {
                var result = root.request(request(value), requestLimits(0, 0, 0));
                require(result.report().issue() == ConfigurationIssue.FORBIDDEN_OVERRIDE &&
                            result.profile().isEmpty() &&
                            result.report().statistics().conversionPeakBytes() == 0,
                        "permission precedes parsing and caps");
            }
        }
        var oversized = new AbstractList<AlgorithmKey>() {
            public int size() { return 17; }
            public AlgorithmKey get(int index) {
                throw new AssertionError("read before count admission");
            }
        };
        expect(IllegalArgumentException.class, () -> selection(oversized, BYTES));
        expect(NullPointerException.class, () -> new SmoothingSelection(null, List.of()));
    }
    private static void resources() {
        var control = NativeProfile.controls();
        require(control.peerBytes() > 0 && control.smoothingKeyBytes() > 0,
                "generated actual C++ shapes");
        long keyBytes = "rgn.natural-cubic".length();
        long local = control.smoothingKeyBytes() + keyBytes;
        var exact = selection(List.of(AlgorithmKey.of(Strategy.NATURAL_CUBIC)), local);
        var measured = NativeProfile.create(input(exact), limits(WORK, 0, 9 + keyBytes, 1));
        long work = measured.report().statistics().work();
        profile(measured).close();
        try (var owner =
                 profile(NativeProfile.create(input(exact), limits(work, 0, 9 + keyBytes, 1)))) {
            require(owner.inspect().statistics().conversionPeakBytes() == 0 &&
                        read(owner).strategies().size() == 1,
                    "exact payload/work/count caps with no builtin UTF-8 buffer");
        }
        for (long cap : new long[] {0, control.smoothingKeyBytes() - 1, local - 1}) {
            var result = NativeProfile.create(input(selection(exact.strategies(), cap)),
                                              limits(WORK, BYTES, BYTES, 64));
            require(result.report().status() == Status.MEMORY_LIMIT && result.profile().isEmpty(),
                    "local input cap enforced");
        }
        var shortWork = NativeProfile.create(input(exact), limits(work - 1, BYTES, BYTES, 64));
        require(shortWork.report().status() == Status.WORK_LIMIT && shortWork.profile().isEmpty(),
                "no work renewal");
        String custom = "host." + (char)0 + "é" + Character.toString(0x1f680);
        long utf8 = custom.getBytes(StandardCharsets.UTF_8).length;
        long inputBytes = control.smoothingKeyBytes() + utf8;
        try (var owner = create(input(selection(List.of(AlgorithmKey.of(custom)), inputBytes)))) {
            require(read(owner).strategies().equals(List.of(custom)),
                    "UTF-8 includes NUL, accent and supplementary codepoint");
        }
        var utf8Short =
            NativeProfile.create(input(selection(List.of(AlgorithmKey.of(custom)), inputBytes - 1)),
                                 limits(WORK, BYTES, BYTES, 64));
        require(utf8Short.report().status() == Status.MEMORY_LIMIT && utf8Short.profile().isEmpty(),
                "local key cap counts UTF-8 bytes rather than UTF-16 units");
        var layers = layered(exact, exact);
        try (var owner =
                 profile(NativeProfile.create(layers, limits(WORK, 0, 9 + 2 * keyBytes, 2)))) {
            require(read(owner).strategies().size() == 1,
                    "shared caps debit both layers even if superseded");
        }
        for (var caps :
             List.of(limits(WORK, BYTES, 9 + 2 * keyBytes - 1, 2), limits(WORK, BYTES, BYTES, 1))) {
            var result = NativeProfile.create(layers, caps);
            require(result.report().status() == Status.MEMORY_LIMIT && result.profile().isEmpty(),
                    "aggregate key/pass refusal");
        }
    }
    private static void ownership() throws Exception {
        var source = new ArrayList<>(List.of(AlgorithmKey.of(Strategy.NATURAL_CUBIC)));
        var selected = selection(source, BYTES);
        source.clear();
        require(selected.strategies().size() == 1, "input owns its snapshot");
        expect(UnsupportedOperationException.class, () -> selected.strategies().clear());
        var custom = new AbstractList<AlgorithmKey>() {
            public int size() { return 1; }
            public AlgorithmKey get(int index) { return AlgorithmKey.of(Strategy.CATMULL_ROM); }
            public Object[] toArray() { throw new AssertionError("untrusted toArray"); }
        };
        require(selection(custom, BYTES).strategies().size() == 1, "bounded get capture");
        var failure = new AtomicReference<Throwable>();
        Thread.ofPlatform()
            .start(() -> {
                try (var owner = create(input(selected))) {
                    require(read(owner).strategies().size() == 1, "pure shared input");
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "declaration is not a confined peer");
        var root = create(input(selected));
        var child = profile(
            root.request(request(builtin(Strategy.CATMULL_ROM)), requestLimits(BYTES, BYTES, 64)));
        root.close();
        try (child) {
            require(read(child).strategies().equals(List.of("rgn.catmull-rom")),
                    "child retains native settings after root close");
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        child.inspect();
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException,
                    "actual native owner remains confined");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> {
            JniSmoothingContract.main(new String[] {args[0], "consumers"});
            ProfileCompositionContract.main(new String[] {args[0]});
        }
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI profile smoothing " + args[1] + " passed");
    }
}
