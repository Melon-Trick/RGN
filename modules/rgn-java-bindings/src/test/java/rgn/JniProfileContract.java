// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.profile.BoundProfile;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.profile.NativeProfile.Policy;
import rgn.internal.jni.navigation.profile.NativeProfile.ConversionLimits;
import rgn.internal.jni.navigation.profile.NativeProfile.ResolutionLimits;
import rgn.internal.jni.navigation.profile.NativeProfile.SetupLimits;
import rgn.internal.jni.navigation.profile.NativeProfile.InspectionLimits;
import rgn.internal.jni.navigation.profile.NativeProfile.RequestLimits;
import rgn.internal.jni.navigation.profile.NativeProfile.Request;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairRequest;
import rgn.internal.jni.navigation.profile.NativeProfile.Settings;
import rgn.internal.jni.navigation.profile.NativeProfile.Overrides;
import rgn.internal.jni.navigation.profile.NativeProfile.Domains;
import rgn.internal.jni.navigation.profile.NativeProfile.Input;
import rgn.internal.jni.navigation.profile.NativeProfile.Info;
import rgn.internal.jni.navigation.profile.NativeProfile.SectionOrigin;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.NativePrepared;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.movement.State;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparedMovement;
import rgn.navigation.configuration.ConfigurationIssue;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.profile.NavigationProfile.MovementRead;
import rgn.navigation.profile.NavigationProfile.ModelCaptureLimits;
import rgn.navigation.profile.NavigationProfile.MovementView;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairSelection;
import rgn.support.Revision;
import rgn.support.QueryContext;
import rgn.support.Status;
import static rgn.JniModelOwnersContract.description;
import static rgn.JniModelOwnersContract.prepare;

/** Main native owners and physical consumers, without C DTOs or a native test factory. */
public final class JniProfileContract {
    private static final long BYTES = 65536, WORK = 100000;
    private static final Revision MODEL = new Revision(Long.MIN_VALUE + 3, 9);
    private static final Policy ALL =
        new Policy(true, true, true, true, true, true, true, true, true, true, true, true);
    private static final Policy NONE = new Policy(false, false, false, false, false, false, false,
                                                  false, false, false, false, false);
    private static final ConversionLimits CONVERSION = new ConversionLimits(BYTES, BYTES, 64, 64);
    private static final ResolutionLimits RESOLUTION =
        new ResolutionLimits(256, 32, 4096, 32, BYTES, 32, BYTES);
    private static final SetupLimits SETUP = new SetupLimits(
        WORK, BYTES, CONVERSION, new ProfileComposition.CaptureLimits(4096, 64, 64, 64, 64, BYTES),
        new ProfileComposition.StagingLimits(4096, 64, BYTES, 64), RESOLUTION);
    private static final InspectionLimits READ = new InspectionLimits(BYTES, 64, 64, WORK);
    private static final ModelCaptureLimits MODEL_LIMITS =
        new ModelCaptureLimits(BYTES, BYTES, WORK);
    private static final NativeSelection.Limits SELECTION =
        new NativeSelection.Limits(32, 4096, 32, BYTES, BYTES, WORK, BYTES);
    static MovementRead movementAt(NativeProfile owner, long index, long keyBytes, long durations,
                                   long work) {
        return BoundProfile.adopt(owner).movementAt(
            index, work, new MovementCatalogue.InspectionLimits(keyBytes, durations, BYTES));
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> kind, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (kind.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + kind.getSimpleName());
    }
    private static NativeCatalogue catalogue() {
        return NativeCatalogue
            .create(new Revision(90, 1),
                    List.of(new MovementCatalogue.Entry(
                        "base", new MovementCatalogue.Declared(MODEL, description(false)),
                        new MovementCatalogue.Generation(100, List.of(1.0, 2.0)))),
                    new NativeCatalogue.Limits(32, 4096, 32, BYTES, BYTES, WORK, BYTES))
            .catalogue()
            .orElseThrow();
    }
    private static NativeSelection select(NativeCatalogue source, List<String> keys,
                                          List<MovementCatalogue.Patch> patches) {
        var built = source.select(keys, patches, SELECTION);
        require(built.report().status() == Status.READY, "selection " + built.report());
        return built.selection().orElseThrow();
    }
    private static NativeChoice choice() {
        return NativeChoice
            .builtinRecipe(new Axes(Optional.empty(), Optional.empty(), Optional.of("rgn.stop"),
                                    Optional.empty(), Optional.empty(), Optional.empty(), false),
                           new NativeChoice.RecipeLimits(256, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    private static PlanSmoothing.Configuration diagnostic(SmoothingSelection selection) {
        var values = selection.parameters();
        var caps = values.limits();
        // This fixture deliberately uses literals only. Output diagnostics do not
        // reconstruct the input-only configuration byte cap.
        return new PlanSmoothing.Configuration(
            selection.strategies().stream().map(AlgorithmKey::literal).toList(),
            caps.maximumPasses(), caps.maximumAttempts(), caps.maximumSpan(), caps.maximumModels(),
            caps.maximumFixedJunctions(), caps.maximumScratchBytes(), caps.maximumOutputBytes(),
            values.gradient(), values.natural());
    }
    private static Settings settings(Optional<NativeChoice> choice, boolean extras) {
        var recovery =
            new NavigationRecovery(Optional.of(new NavigationRecovery.DeviationLimits(2, 3)),
                                   NavigationRecovery.Continuation.REPLAN,
                                   NavigationRecovery.Continuation.WAIT_FOR_OBSERVATION, true);
        var avoiding =
            new Avoidance(new Revision(71, 3), new OrientedFollowing.Avoidance(.1, 16, 4));
        var steering = new SteeringSettings(
            new Steering.Settings(20, 100, 0, 2, OptionalDouble.of(10),
                                  new Steering.PredictionSettings(2, OptionalDouble.of(10)),
                                  new Steering.RangeSettings(1, 2, 3, 1), OptionalDouble.of(.5),
                                  new Steering.FacingSettings(1, 2, 3)),
            8, BYTES, new Steering.CompositionSettings(OptionalDouble.of(1), OptionalDouble.of(2)),
            Optional.of(new Steering.SpringSettings(4, 2, .1, OptionalDouble.of(1))));
        var smoothing = new SmoothingSelection(
            new PlanSmoothing.Parameters(
                new PlanSmoothing.Limits(8, BYTES, 32, 16, 8, 16, BYTES, BYTES),
                Optional.of(new PlanSmoothing.Gradient(2, .1, 1, .001, 8)),
                Optional.of(new PlanSmoothing.Natural(1, .1))),
            List.of("rgn.greedy-shortcut", "rgn.catmull-rom", "rgn.gradient-descent",
                    "rgn.natural-cubic", "host.pass\u0000é")
                .stream()
                .map(AlgorithmKey::of)
                .toList());
        var following =
            new Following(Optional.of("rgn.seek"), List.of(.75, .25), 2, 100, 4, 4, 8, 4, 256,
                          BYTES, BYTES, 0, Optional.empty(), Optional.of(avoiding));
        return new Settings("rgn.astar", new NavigationRequest.Search(32, 64, BYTES),
                            new Checks(BYTES, 1e-6, 1e-6), new Sequence(8, BYTES, BYTES),
                            new Execution(1e-6, 1e-6, 1e-6, .25, BYTES,
                                          extras ? Optional.of(recovery) : Optional.empty()),
                            BYTES, Optional.empty(),
                            extras || choice.isPresent() ? Optional.of(steering) : Optional.empty(),
                            extras ? Optional.of(smoothing) : Optional.empty(),
                            extras ? Optional.of(following) : Optional.empty(),
                            extras ? Optional.of(avoiding) : Optional.empty(), choice,
                            Domains.GROUND_AND_VOLUME);
    }
    private static Overrides override(Optional<String> strategy,
                                      Optional<NavigationRequest.Search> search, OptionalLong path,
                                      Optional<Following> following, Optional<Domains> domains) {
        return new Overrides(strategy.map(AlgorithmKey::of), search, Optional.empty(),
                             Optional.empty(), Optional.empty(), path, Optional.empty(),
                             Optional.empty(), Optional.empty(), following, Optional.empty(),
                             Optional.empty(), domains);
    }
    private static Input input(Settings settings, Overrides changes,
                               Optional<NativeSelection> selection, Policy external,
                               boolean repair) {
        return new Input(
            settings, changes,
            new ProfileComposition.Revisions(new Revision(10, 1), new Revision(11, 1),
                                             new Revision(12, 1)),
            selection,
            selection.isPresent() ? Optional.of(new MovementRequest.Policy(true, true, true))
                                  : Optional.empty(),
            ALL, Optional.of(external),
            repair ? Optional.of(new RepairSelection("rgn.lpastar", BYTES, 32, new Revision(14, 1)))
                   : Optional.empty(),
            Optional.empty());
    }
    static Input setupInput(Optional<NativeChoice> choice) {
        var base = input(settings(choice, false), Overrides.none(), Optional.empty(), ALL, false);
        return new Input(base.common(), base.profile(), base.revisions(), Optional.empty(),
                         Optional.of(new MovementRequest.Policy(true, true, true)),
                         base.internalPolicy(), base.externalPolicy(), base.commonRepair(),
                         base.repair());
    }
    static SetupLimits setupLimits(long work, long conversion) {
        return new SetupLimits(work, SETUP.maximumHandleBytes(),
                               new ConversionLimits(conversion, CONVERSION.keyBytes(),
                                                    CONVERSION.passes(), CONVERSION.weights()),
                               SETUP.capture(), SETUP.staging(), SETUP.resolution());
    }
    static NativeProfile.Build profileFromSelection(NativeSelection selection, long work) {
        var limits = new SetupLimits(work, SETUP.maximumHandleBytes(), SETUP.conversion(),
                                     SETUP.capture(), SETUP.staging(), SETUP.resolution());
        return NativeProfile.create(input(settings(Optional.empty(), false), Overrides.none(),
                                          Optional.of(selection), ALL, false),
                                    limits);
    }
    private static NativeProfile create(Input input) {
        var built = NativeProfile.create(input, SETUP);
        require(built.report().status() == Status.READY, "profile " + built.report());
        return built.profile().orElseThrow();
    }
    private static Request request(Overrides overrides, boolean repair,
                                   Optional<NativeSelection> changes, boolean replace) {
        return new Request(
            overrides, new Revision(20, 1),
            repair ? Optional.of(new RepairRequest(new Revision(21, 1), Optional.empty()))
                   : Optional.empty(),
            changes, replace);
    }
    private static RequestLimits requestLimits(long work) {
        return new RequestLimits(work, BYTES, CONVERSION, RESOLUTION);
    }
    private static Info info(NativeProfile source, boolean repair) {
        var read = source.read(repair, READ);
        require(read.status() == Status.READY, "read " + read);
        return read.info().orElseThrow();
    }
    private static void composition() {
        orientedAndProgram();
        fullLayers();
        try (var catalogue = catalogue();
             var selection = select(catalogue, List.of("base"), List.of()); var choice = choice()) {
            var common = settings(Optional.of(choice), true);
            var patch = override(Optional.of("host.search\u0000é"),
                                 Optional.of(new NavigationRequest.Search(19, 40, 32768)),
                                 OptionalLong.of(0), Optional.empty(), Optional.of(Domains.GROUND));
            try (var profile = create(input(common, patch, Optional.of(selection), ALL, true))) {
                var data = info(profile, false);
                var values = data.values();
                require(values.strategy().equals("host.search\u0000é") &&
                            values.search().states() == 19 && values.maximumPathBytes() == 0 &&
                            values.domains() == Domains.GROUND,
                        "profile scalar overrides and explicit zero/domain");
                require(values.checks().equals(common.checks()) &&
                            values.sequence().equals(common.sequence()) &&
                            values.execution().equals(common.execution()),
                        "all checks/sequence/recovery fields copied");
                require(values.steering().equals(common.steering()) &&
                            values.smoothing().equals(
                                common.smoothing().map(JniProfileContract::diagnostic)) &&
                            values.following().equals(common.following()) &&
                            values.steeringAvoidance().equals(common.steeringAvoidance()),
                        "full optional sections roundtrip");
                require(values.steeringChoice().orElseThrow() == NativeChoice.Kind.RECIPE &&
                            data.movements() == 1 && data.hasMovements(),
                        "choice metadata and real movement selection");
                require(data.lineage().common().equals(new Revision(10, 1)) &&
                            data.lineage().profile().orElseThrow().equals(new Revision(11, 1)) &&
                            data.lineage().effective().equals(new Revision(12, 1)),
                        "native revision lineage");
                require(
                    data.origins().contains(new SectionOrigin(Section.SEARCH, Origin.PROFILE)) &&
                        data.origins().contains(new SectionOrigin(Section.CHECKS, Origin.COMMON)),
                    "per-section origins");
                require(data.movementPolicy().orElseThrow().objective() &&
                            data.movementConfiguration().orElseThrow().catalogue().equals(
                                new Revision(90, 1)) &&
                            data.followingStatistics().candidates() == 2,
                        "movement policy/lineage and following diagnostics");
                var guide = new Following(Optional.of("rgn.seek"), List.of(1.0), 3, 99, 5, 4, 8, 4,
                                          256, BYTES, BYTES, 3, Optional.empty(), Optional.empty());
                var guideChanges =
                    override(Optional.empty(), Optional.empty(), OptionalLong.empty(),
                             Optional.of(guide), Optional.empty());
                try (var child = profile
                                     .request(request(guideChanges, true, Optional.empty(), false),
                                              requestLimits(WORK))
                                     .profile()
                                     .orElseThrow()) {
                    require(info(child, false).values().following().orElseThrow().equals(guide),
                            "nonzero guide recovery in a compatible section");
                }
                var incremental = info(profile, true);
                require(incremental.values().strategy().equals("rgn.lpastar") &&
                            incremental.values().incremental().orElseThrow().changedStates() ==
                                32 &&
                            incremental.repairOrigin().orElseThrow() == Origin.COMMON,
                        "common repair and external provenance");
                expect(UnsupportedOperationException.class, () -> data.origins().clear());
                expect(UnsupportedOperationException.class,
                       () -> values.smoothing().orElseThrow().strategies().clear());
                var movement = movementAt(profile, 0, 4, 2, 7);
                require(movement.status() == Status.READY && movement.work() == 7,
                        "bounded movement inspection");
                var entry = movement.movement().orElseThrow().entry();
                require(entry.model().equals(MODEL) &&
                            entry.generation().durations().equals(List.of(1.0, 2.0)),
                        "effective movement metadata");
            }
        }
        try (var source = create(input(settings(Optional.empty(), false), Overrides.none(),
                                       Optional.empty(), ALL, false))) {
            require(!info(source, false).hasMovements() &&
                        info(source, false).movementPolicy().isEmpty(),
                    "source-managed profile has no phantom selection/policy");
            require(source.read(true, READ).status() == Status.ABSENT &&
                        source.choice(false, BYTES).report().status() == Status.ABSENT,
                    "optional repair/choice absence");
        }
    }
    private static void fullLayers() {
        try (var catalogue = catalogue(); var empty = select(catalogue, List.of(), List.of());
             var profile = create(input(settings(Optional.empty(), false), Overrides.none(),
                                        Optional.of(empty), ALL, false))) {
            require(info(profile, false).hasMovements() && info(profile, false).movements() == 0 &&
                        info(profile, false).movementPolicy().isPresent(),
                    "explicit empty selection is distinct from a source-managed profile");
        }
        try (var recipe = choice();
             var program = NativeChoice
                               .program(List.of(), recipe,
                                        new NativeChoice.ProgramLimits(4, 4, 4, BYTES, 4, BYTES,
                                                                       BYTES, WORK, BYTES))
                               .choice()
                               .orElseThrow()) {
            var details = settings(Optional.of(program), true);
            var overrides = new Overrides(
                Optional.of(AlgorithmKey.of("host.profile-search")),
                Optional.of(new NavigationRequest.Search(17, 37, 32768)),
                Optional.of(new Checks(32768, 2e-6, 3e-6)),
                Optional.of(new Sequence(7, 32768, 32768)), Optional.of(details.execution()),
                OptionalLong.of(2048),
                Optional.of(new NavigationSections.IncrementalResources(0, 3)), details.steering(),
                details.smoothing(), details.following(), details.steeringAvoidance(),
                Optional.of(program), Optional.of(Domains.VOLUME));
            var base =
                input(settings(Optional.of(recipe), true), overrides, Optional.empty(), ALL, true);
            var repairOnly = new Policy(false, false, false, false, false, false, true, false,
                                        false, false, false, false);
            var selected = new Input(
                base.common(), base.profile(), base.revisions(), base.selection(),
                base.movementPolicy(), base.internalPolicy(), Optional.of(repairOnly),
                base.commonRepair(),
                Optional.of(new RepairSelection("host.profile-repair", 0, 3, new Revision(15, 1))));
            try (var profile = create(selected)) {
                var data = info(profile, false);
                // This fixture leaves both optional route policies unset. They must not
                // acquire a synthetic origin just because the section catalogue grows.
                var configured =
                    List.of(Section.STRATEGY, Section.SEARCH, Section.CHECKS, Section.SEQUENCE,
                            Section.EXECUTION, Section.PATH, Section.INCREMENTAL, Section.STEERING,
                            Section.SMOOTHING, Section.FOLLOWING, Section.STEERING_AVOIDANCE,
                            Section.STEERING_CHOICE);
                require(data.origins().size() == configured.size() &&
                            data.values().routePreference().isEmpty() &&
                            data.values().partialRoute().isEmpty(),
                        "only configured sections have origins");
                for (var section : configured)
                    require(data.origins().contains(new SectionOrigin(section, Origin.PROFILE)),
                            "profile section origin: " + section);
                require(data.values().checks().equals(overrides.checks().orElseThrow()) &&
                            data.values().sequence().equals(overrides.sequence().orElseThrow()) &&
                            data.values().steering().equals(overrides.steering()) &&
                            data.values().smoothing().equals(
                                overrides.smoothing().map(JniProfileContract::diagnostic)) &&
                            data.values().steeringChoice().orElseThrow() ==
                                NativeChoice.Kind.PROGRAM &&
                            data.values().incremental().orElseThrow().equals(
                                new NavigationSections.IncrementalResources(0, 3)),
                        "full typed profile overrides");
                var inherited = info(profile, true);
                require(inherited.values().strategy().equals("host.profile-repair") &&
                            inherited.repairOrigin().orElseThrow() == Origin.PROFILE &&
                            inherited.repairRevision().orElseThrow().equals(new Revision(15, 1)),
                        "profile repair overrides common declaration without losing lineage");
                var request = new Request(
                    Overrides.none(), new Revision(20, 1),
                    Optional.of(new RepairRequest(
                        new Revision(21, 1),
                        Optional.of(new NativeProfile.Repair("host.request-repair", 0, 1)))),
                    Optional.empty(), false);
                var built = profile.request(request, requestLimits(WORK));
                require(built.report().status() == Status.READY,
                        "repair replacement " + built.report());
                try (var child = built.profile().orElseThrow()) {
                    var replaced = info(child, true);
                    require(
                        replaced.values().strategy().equals("host.request-repair") &&
                            replaced.values().incremental().orElseThrow().changedStates() == 1 &&
                            replaced.repairOrigin().orElseThrow() == Origin.REQUEST &&
                            replaced.repairRevision().orElseThrow().equals(new Revision(21, 1)) &&
                            info(child, false).values().strategy().equals("host.profile-search"),
                        "request repair choice needs incremental grant, not static strategy grant");
                }
                require(info(profile, true).values().strategy().equals("host.profile-repair"),
                        "request leaves parent repair unchanged");
            }
        }
    }

    private static void orientedAndProgram() {
        try (var catalogue = catalogue();
             var selection = select(catalogue, List.of("base"), List.of()); var recipe = choice()) {
            var guard = SteeringGuard.test(
                new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.of(5)));
            try (var program = NativeChoice
                                   .program(List.of(new NativeChoice.Branch(guard, recipe)), recipe,
                                            new NativeChoice.ProgramLimits(
                                                8, 16, 16, BYTES, 8, BYTES, BYTES, WORK, BYTES))
                                   .choice()
                                   .orElseThrow()) {
                var axes = new NavigationSections.Axes(
                    Optional.of("rgn.maintain-range"), Optional.of("rgn.strafe"), "rgn.face-target",
                    OrientedFollowing.FacingTarget.INDEPENDENT, Optional.of(new Vec3(0, 1, 0)),
                    Optional.of(new Vec3(0, 0, 1)), Optional.of(new Vec3(1, 0, 0)));
                var following = new Following(Optional.empty(), List.of(), 0, 100, 0, 4, 8, 4, 256,
                                              BYTES, BYTES, 0, Optional.of(axes), Optional.empty());
                var changes = override(Optional.empty(), Optional.empty(), OptionalLong.empty(),
                                       Optional.of(following), Optional.of(Domains.VOLUME));
                try (var profile = create(input(settings(Optional.of(program), true), changes,
                                                Optional.of(selection), ALL, false))) {
                    require(
                        info(profile, false).values().following().orElseThrow().equals(following),
                        "all oriented axes copied through resolver");
                    require(info(profile, false).values().steeringChoice().orElseThrow() ==
                                NativeChoice.Kind.PROGRAM,
                            "program variant retained");
                    try (var captured = profile.choice(false, BYTES).choice().orElseThrow()) {
                        var selected =
                            captured.select(new State(new Vec3(0, 0, 0), new Vec3(0, 0, 0),
                                                      OptionalLong.empty(), 8),
                                            WORK);
                        require(selected.status() == Status.READY &&
                                    selected.branch().orElseThrow() == 1,
                                "actual guard selection on profile-captured program");
                    }
                }
            }
        }
    }

    @SuppressWarnings({"rawtypes", "unchecked"})
    private static <T> List<T> wrongItems(Object value) {
        // Deliberately violate generics to exercise the native type precondition.
        return (List)List.of(value);
    }
    private static void contracts() {
        var wrongFollowing =
            new Following(Optional.of("rgn.seek"), wrongItems("not a double"), 0, 100, 0, 4, 8, 4,
                          256, BYTES, BYTES, 0, Optional.empty(), Optional.empty());
        var wrongWeights = override(Optional.empty(), Optional.empty(), OptionalLong.empty(),
                                    Optional.of(wrongFollowing), Optional.empty());
        expect(ClassCastException.class,
               ()
                   -> NativeProfile.create(input(settings(Optional.empty(), true), wrongWeights,
                                                 Optional.empty(), ALL, false),
                                           SETUP));
        var wrongPasses =
            new SmoothingSelection(new PlanSmoothing.Parameters(
                                       new PlanSmoothing.Limits(4, BYTES, 4, 4, 4, 4, BYTES, BYTES),
                                       Optional.empty(), Optional.empty()),
                                   wrongItems(1.0));
        var wrongKeys =
            new Overrides(Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
                          Optional.empty(), OptionalLong.empty(), Optional.empty(),
                          Optional.empty(), Optional.of(wrongPasses), Optional.empty(),
                          Optional.empty(), Optional.empty(), Optional.empty());
        expect(ClassCastException.class,
               ()
                   -> NativeProfile.create(input(settings(Optional.empty(), false), wrongKeys,
                                                 Optional.empty(), ALL, false),
                                           SETUP));

        var malformed = override(Optional.of("bad\ud800"), Optional.empty(), OptionalLong.empty(),
                                 Optional.empty(), Optional.empty());
        var malformedResult = NativeProfile.create(
            input(settings(Optional.empty(), false), malformed, Optional.empty(), ALL, false),
            SETUP);
        require(malformedResult.report().status() == Status.INVALID &&
                    malformedResult.profile().isEmpty() &&
                    malformedResult.report().statistics().capture().isEmpty(),
                "invalid UTF-16 refuses before native input capture");
        try (var catalogue = catalogue()) {
            var closed = select(catalogue, List.of("base"), List.of());
            closed.close();
            expect(IllegalStateException.class,
                   ()
                       -> NativeProfile.create(input(settings(Optional.empty(), false),
                                                     Overrides.none(), Optional.of(closed), ALL,
                                                     false),
                                               SETUP));
        }
        try (var catalogue = catalogue();
             var selection = select(catalogue, List.of("base"), List.of());
             var profile = create(input(settings(Optional.empty(), false), Overrides.none(),
                                        Optional.of(selection), NONE, true))) {
            var denied = override(Optional.of("bad\ud800"), Optional.empty(), OptionalLong.empty(),
                                  Optional.empty(), Optional.empty());
            var refused =
                profile.request(request(denied, true, Optional.empty(), false), requestLimits(0));
            require(refused.report().status() == Status.REFUSED && refused.profile().isEmpty() &&
                        refused.report().statistics().work() == 0,
                    "permission before decoding a malformed key or consuming work");
            try (var child = profile
                                 .request(request(Overrides.none(), true, Optional.empty(), false),
                                          requestLimits(WORK))
                                 .profile()
                                 .orElseThrow()) {
                require(info(child, true).values().strategy().equals("rgn.lpastar") &&
                            !info(child, false).externalPolicy().orElseThrow().strategy(),
                        "unchanged repair inherits without external modification grant");
                require(child.request(request(Overrides.none(), true, Optional.empty(), false),
                                      requestLimits(WORK))
                                .report()
                                .status() == Status.INVALID,
                        "requests cannot become request bases");
            }
            var repair =
                new Request(Overrides.none(), new Revision(20, 1),
                            Optional.of(new RepairRequest(
                                new Revision(21, 1),
                                Optional.of(new NativeProfile.Repair("host.repair", 0, 3)))),
                            Optional.empty(), false);
            require(profile.request(repair, requestLimits(0)).report().status() == Status.REFUSED,
                    "internal repair rights never leak externally");
            require(BoundProfile.adopt(profile).modelAt(-1, MODEL_LIMITS).status() ==
                            Status.ABSENT &&
                        movementAt(profile, 99, 10, 10, WORK).status() == Status.ABSENT,
                    "out of range is absent without phantom owners");
        }
        try (var catalogue = catalogue();
             var unknown = select(catalogue, List.of("missing"), List.of())) {
            var refused =
                NativeProfile.create(input(settings(Optional.empty(), false), Overrides.none(),
                                           Optional.of(unknown), ALL, false),
                                     SETUP);
            require(refused.report().status() == Status.INVALID &&
                        refused.report().movementIssue() == MovementRequest.Issue.UNKNOWN_KEY &&
                        refused.profile().isEmpty(),
                    "native availability resolver refuses unknown selections");
        }
        try (var catalogue = catalogue();
             var selection = select(catalogue, List.of("base"), List.of());
             var profile = create(input(settings(Optional.empty(), false), Overrides.none(),
                                        Optional.of(selection), ALL, false))) {
            var patch = new MovementCatalogue.Patch(
                new MovementRequest.Patch("base", Optional.empty(), Optional.empty()),
                Optional.of(
                    new MovementCatalogue.Declared(new Revision(51, 1), description(false))));
            try (var changes = select(catalogue, List.of("base"), List.of(patch))) {
                var refused =
                    profile.request(request(Overrides.none(), false, Optional.of(changes), false),
                                    requestLimits(WORK));
                require(refused.report().status() == Status.REFUSED && refused.profile().isEmpty(),
                        "requests cannot add physical definitions");
            }
            var extended = new MovementCatalogue.Patch(
                new MovementRequest.Patch(
                    "base", Optional.empty(),
                    Optional.of(new MovementRequest.Generation(50, List.of(4.0)))),
                Optional.empty());
            try (var changes = select(catalogue, List.of("base"), List.of(extended))) {
                var refused =
                    profile.request(request(Overrides.none(), false, Optional.of(changes), false),
                                    requestLimits(WORK));
                require(refused.report().status() == Status.REFUSED && refused.profile().isEmpty(),
                        "requests cannot invent a duration outside the profile generation");
            }
            var objective = new MovementCatalogue.Patch(
                new MovementRequest.Patch(
                    "base",
                    Optional.of(new MovementRequest.Objective(new Revision(51, 2), 3, 7, 2)),
                    Optional.empty()),
                Optional.empty());
            try (var changes = select(catalogue, List.of("base"), List.of(objective))) {
                var resolved =
                    profile.request(request(Overrides.none(), false, Optional.of(changes), false),
                                    requestLimits(WORK));
                require(resolved.report().status() == Status.READY,
                        "objective request " + resolved.report());
                try (var child = resolved.profile().orElseThrow();
                     var model =
                         BoundProfile.adopt(child).modelAt(0, MODEL_LIMITS).model().orElseThrow()) {
                    var data = movementAt(child, 0, 4, 2, 7).movement().orElseThrow();
                    require(
                        data.entry().model().equals(new Revision(51, 2)) &&
                            data.objectiveOrigin() == Origin.REQUEST &&
                            data.entry().description().orElseThrow().costPerSecond() == 3 &&
                            data.entry().description().orElseThrow().maximumSpeed() == 20 &&
                            model.info().model().equals(new Revision(51, 2)),
                        "objective resolution owns a real revised model without changing physics");
                }
            }
            var changed = override(Optional.of("rgn.dijkstra"),
                                   Optional.of(new NavigationRequest.Search(7, 15, 32768)),
                                   OptionalLong.of(0), Optional.empty(), Optional.empty());
            try (var derived = profile
                                   .request(request(changed, false, Optional.empty(), false),
                                            requestLimits(WORK))
                                   .profile()
                                   .orElseThrow()) {
                var data = info(derived, false);
                require(data.values().strategy().equals("rgn.dijkstra") &&
                            data.values().search().states() == 7 &&
                            data.values().maximumPathBytes() == 0 &&
                            data.lineage().request().orElseThrow().equals(new Revision(20, 1)),
                        "request delegates full typed overrides and provenance");
            }
        }
    }
    private static void ownership() throws Exception {
        var catalogue = catalogue();
        var selection = select(catalogue, List.of("base"), List.of());
        var sourceChoice = choice();
        var source = create(input(settings(Optional.of(sourceChoice), false), Overrides.none(),
                                  Optional.of(selection), ALL, false));
        catalogue.close();
        selection.close();
        sourceChoice.close();
        var shared = source.share(BYTES).profile().orElseThrow();
        source.close();
        require(info(shared, false).movements() == 1,
                "independent profile share after source destruction");
        try (var captured = shared.choice(false, BYTES).choice().orElseThrow()) {
            require(captured.inspect(new NativeChoice.InspectionLimits(256, 16, 16, WORK))
                        .snapshot()
                        .orElseThrow()
                        .choices()
                        .getFirst()
                        .linear()
                        .orElseThrow()
                        .equals("rgn.stop"),
                    "real shared choice after source closure");
        }
        var failure = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try {
                shared.inspect();
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        thread.start();
        thread.join();
        require(failure.get() instanceof WrongThreadException, "Java thread ownership");
        shared.close();
        expect(IllegalStateException.class, shared::inspect);
        var virtualFailure = new AtomicReference<Throwable>();
        var virtual = Thread.ofVirtual().start(() -> {
            try (var profile = create(input(settings(Optional.empty(), false), Overrides.none(),
                                            Optional.empty(), ALL, false))) {
                try {
                    Thread.sleep(1);
                } catch (InterruptedException error) {
                    throw new AssertionError(error);
                }
                require(info(profile, false).values().strategy().equals("rgn.astar"),
                        "virtual Thread after suspension");
            } catch (Throwable error) {
                virtualFailure.set(error);
            }
        });
        virtual.join();
        if (virtualFailure.get() != null)
            throw new AssertionError(virtualFailure.get());
    }
    private static SetupLimits quotas(long work, long handle, long conversion, long capture,
                                      long staging) {
        return new SetupLimits(work, handle, new ConversionLimits(conversion, 4096, 64, 64),
                               new ProfileComposition.CaptureLimits(4096, 64, 64, 64, 64, capture),
                               new ProfileComposition.StagingLimits(4096, 64, staging, 64),
                               RESOLUTION);
    }
    private static void resources() {
        try (var catalogue = catalogue();
             var selection = select(catalogue, List.of("base"), List.of())) {
            var input = input(settings(Optional.empty(), false), Overrides.none(),
                              Optional.of(selection), ALL, true);
            var result = NativeProfile.create(input, SETUP);
            require(result.report().status() == Status.READY, "resource baseline");
            var stats = result.report().statistics();
            var owner = result.profile().orElseThrow();
            require(owner.inspect().statistics().equals(stats) &&
                        stats.handleBytes() == NativeProfile.controls().peerBytes(),
                    "inspection copies every phase and actual peer shape without new planning");
            var shared = owner.share(BYTES);
            try (var copy = shared.profile().orElseThrow()) {
                owner.close();
                require(shared.report().statistics().equals(stats) &&
                            copy.inspect().statistics().equals(stats),
                        "all copied phase values survive source close and share unchanged");
            }
            require(stats.capture().isPresent() && stats.staging().isPresent() &&
                        stats.tables().isPresent() && stats.work() > 0 &&
                        stats.conversionPeakBytes() > 0,
                    "real separated phase metrics");
            var capture = stats.capture().orElseThrow().peakBytes();
            var staging = stats.staging().orElseThrow().peakBytes();
            require(capture > 0 && staging > 0, "nonempty captured/staged owner payloads");
            try (var exact =
                     NativeProfile
                         .create(input, quotas(stats.work(), stats.handleBytes(),
                                               stats.conversionPeakBytes(), capture, staging))
                         .profile()
                         .orElseThrow()) {
                require(info(exact, false).movements() == 1, "measured exact limits");
            }
            for (var limits :
                 List.of(quotas(WORK, stats.handleBytes() - 1, BYTES, BYTES, BYTES),
                         quotas(WORK, BYTES, stats.conversionPeakBytes() - 1, BYTES, BYTES),
                         quotas(WORK, BYTES, BYTES, capture - 1, BYTES),
                         quotas(WORK, BYTES, BYTES, BYTES, staging - 1))) {
                var refused = NativeProfile.create(input, limits);
                require(refused.report().status() == Status.MEMORY_LIMIT &&
                            refused.profile().isEmpty(),
                        "one-less native/conversion/peer cap " + refused.report());
            }
            var exhausted =
                NativeProfile.create(input, quotas(stats.work() - 1, BYTES, BYTES, BYTES, BYTES));
            require(exhausted.report().status() == Status.WORK_LIMIT &&
                        exhausted.profile().isEmpty(),
                    "one-less total grant");
            var poisoned =
                new Input(input.common(), input.profile(), input.revisions(), input.selection(),
                          input.movementPolicy(), input.internalPolicy(), input.externalPolicy(),
                          Optional.of(new RepairSelection("bad\ud800", 0, 0, new Revision(14, 1))),
                          Optional.empty());
            var first = NativeProfile.create(poisoned, quotas(WORK, BYTES, BYTES, BYTES, 0));
            require(first.report().status() == Status.MEMORY_LIMIT && first.profile().isEmpty(),
                    "latched setup refusal precedes decoding later repair data");
            var zero = NativeProfile.create(input, quotas(0, BYTES, BYTES, BYTES, BYTES));
            require(zero.report().status() == Status.WORK_LIMIT &&
                        zero.report().statistics().work() == 0 &&
                        zero.report().statistics().capture().isEmpty() &&
                        zero.report().statistics().staging().isEmpty() &&
                        zero.report().statistics().tables().isEmpty(),
                    "zero grant and unreported phase remain distinct");
            try (var profile = create(input(settings(Optional.empty(), false), Overrides.none(),
                                            Optional.of(selection), ALL, false))) {
                require(profile.read(false, new InspectionLimits(9, 0, 0, 21)).status() ==
                            Status.READY,
                        "exact copied key/work quota");
                require(profile.read(false, new InspectionLimits(8, 0, 0, WORK)).status() ==
                                Status.MEMORY_LIMIT &&
                            profile.read(false, new InspectionLimits(9, 0, 0, 20)).status() ==
                                Status.WORK_LIMIT,
                        "read refuses before result graph");
                require(movementAt(profile, 0, 3, 2, WORK).status() == Status.MEMORY_LIMIT &&
                            movementAt(profile, 0, 4, 1, WORK).status() == Status.MEMORY_LIMIT &&
                            movementAt(profile, 0, 4, 2, 6).status() == Status.WORK_LIMIT,
                        "movement key/duration/work caps");
                require(BoundProfile.adopt(profile)
                                .modelAt(0, new ModelCaptureLimits(BYTES, BYTES, 0))
                                .status() == Status.WORK_LIMIT,
                        "explicit model capture grant");
                require(profile.share(0).report().status() == Status.MEMORY_LIMIT,
                        "shared owner cap");
            }
        }
    }
    private static void consumers() {
        var probeReference = new AtomicReference<NativeProfile>();
        var reentered = new boolean[1];
        var hostCallbacks = new JniModelOwnersContract.Host() {
            @Override
            public HostMovementModel.Result<HostMovementModel.Program> predict(
                MovementModel.Request request, Vec3 gravity, QueryContext context) {
                var probe = probeReference.get();
                if (probe != null) {
                    expect(IllegalStateException.class, probe::inspect);
                    reentered[0] = true;
                }
                return super.predict(request, gravity, context);
            }
        };
        for (boolean hosted : List.of(false, true)) {
            var host = hosted ? NativeModel.hosted(MODEL, false, BYTES, hostCallbacks,
                                                   HostMovementModel.Capabilities.NONE)
                              : null;
            var definition = hosted ? new MovementCatalogue.Hosted(MODEL, host)
                                    : new MovementCatalogue.Declared(MODEL, description(false));
            var catalogue =
                NativeCatalogue
                    .create(new Revision(90, 1),
                            List.of(new MovementCatalogue.Entry(
                                "base", definition,
                                new MovementCatalogue.Generation(100, List.of(1.0, 2.0)))),
                            new NativeCatalogue.Limits(16, 256, 16, BYTES, BYTES, WORK, BYTES))
                    .catalogue()
                    .orElseThrow();
            var selection = select(catalogue, List.of("base"), List.of());
            var root = create(input(settings(Optional.empty(), false), Overrides.none(),
                                    Optional.of(selection), ALL, true));
            var change = new MovementCatalogue.Patch(
                new MovementRequest.Patch(
                    "base", Optional.empty(),
                    Optional.of(new MovementRequest.Generation(50, List.of(2.0)))),
                Optional.empty());
            var changes = select(catalogue, List.of("base"), List.of(change));
            var resolved = root.request(
                request(Overrides.none(), true, Optional.of(changes), false), requestLimits(WORK));
            require(resolved.report().status() == Status.READY,
                    "consumer request " + resolved.report());
            var child = resolved.profile().orElseThrow();
            changes.close();
            root.close();
            selection.close();
            catalogue.close();
            if (host != null)
                host.close();
            require(movementAt(child, 0, 4, 2, 7)
                        .movement()
                        .orElseThrow()
                        .entry()
                        .generation()
                        .durations()
                        .equals(List.of(2.0)),
                    "native request generation capture");
            var model = BoundProfile.adopt(child)
                            .modelAt(0, MovementView.REPAIR, MODEL_LIMITS)
                            .model()
                            .orElseThrow();
            child.close();
            try (model; var probe = create(input(settings(Optional.empty(), false),
                                                 Overrides.none(), Optional.empty(), ALL, false))) {
                probeReference.set(probe);
                try (var prepared = prepare(model, new JniModelOwnersContract.World())) {
                    require(prepared.sample(1, new PreparedMovement.SamplingLimits(WORK, BYTES, 0))
                                    .sample()
                                    .orElseThrow()
                                    .state()
                                    .position()
                                    .x() == 1,
                            "resolved model physically sampled after every source closes");
                }
                if (hosted) {
                    var error = new IllegalArgumentException("profile-captured host failure");
                    hostCallbacks.error = error;
                    var failed =
                        NativePrepared.prepare(model, JniModelOwnersContract.request(),
                                               new PreparedMovement.Checks(1e-8, 1e-8),
                                               new NativePrepared.Limits(BYTES, BYTES, WORK),
                                               new JniModelOwnersContract.World());
                    require(failed.report().status() == Status.CALLBACK_FAILURE &&
                                failed.prepared().isEmpty() &&
                                failed.cause().orElseThrow() == error,
                            "profile-captured model preserves the original callback cause");
                    hostCallbacks.error = null;
                    require(probe.inspect().status() == Status.READY,
                            "denied owner reentry leaves the owner usable");
                }
                probeReference.set(null);
            }
        }
        require(hostCallbacks.samples > 0 && reentered[0],
                "host adapter retained, invoked and barred from owner reentry");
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
        System.out.println("PASS JNI profile " + args[1]);
    }
}
