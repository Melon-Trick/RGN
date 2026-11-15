// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.Set;
import java.util.concurrent.atomic.AtomicReference;

import rgn.internal.jni.motion.steering.BoundChoices;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringProgram;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;

/** Real native composition terminals, not an alternate configuration resolver. */
public final class JniProfileBuilderContract {
    private static final long WORK = 10000000, BYTES = 1048576;
    private static final Revision PROFILE = new Revision(200, 1), CATALOGUE = new Revision(201, 1);
    private static final NavigationProfile.SetupLimits SETUP =
        new NavigationProfile.SetupLimits(WORK, BYTES, 16, 4096, BYTES, BYTES);
    private static final NavigationProfile.Limits LIMITS =
        new NavigationProfile.Limits(256, 512, BYTES, BYTES, BYTES, 64, BYTES, BYTES, BYTES);
    private static final PreparationSettings PHYSICS =
        new PreparationSettings(1e-6, 1e-6, 1e-6, .25);
    private static final CubicMovement GROUND = new CubicMovement(
        new Revision(13, 1), 20, 100, 100, 10, 10, 1, 2, 1, 3, MovementMetric.SPATIAL,
        Contact.ENDPOINT_SUPPORT, EndpointSupport.REQUIRED);
    private static final PlanSmoothing.Parameters SMOOTHING =
        new PlanSmoothing.Parameters(new PlanSmoothing.Limits(4, BYTES, 32, 8, 8, 16, BYTES, BYTES),
                                     Optional.empty(), Optional.empty());
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static ProfileComposition.Settings settings(long work, long input, long wire) {
        return new ProfileComposition.Settings(
            new ProfileComposition.Revisions(new Revision(190, 1), PROFILE, new Revision(202, 1)),
            new NavigationProfile.SetupLimits(work, input, 16, 4096, BYTES, BYTES),
            new ProfileComposition.CaptureLimits(16384, 32, 64, 32, 64, BYTES),
            new ProfileComposition.StagingLimits(8192, 16, BYTES, 64), 4096, wire, 64, BYTES);
    }
    private static NavigationProfile.Builder base(NavigationProfile.Builder builder) {
        return builder.routing(SearchStrategy.A_STAR).execution(PHYSICS).limits(LIMITS);
    }
    private static NavigationProfile.Builder builder(ProfileComposition.Settings settings) {
        return base(NativeProfile.builder(settings))
            .movements(List.of(new NavigationProfile.NamedMove("host.surface\u0000é", GROUND,
                                                               OptionalDouble.empty())),
                       List.of("host.surface\u0000é"));
    }
    private static NavigationProfile.Builder builder() {
        return builder(settings(WORK, BYTES, BYTES));
    }
    private static List<Double> offeredWeights() {
        return new AbstractList<>() {
            @Override
            public int size() {
                return 2;
            }
            @Override
            public Double get(int index) {
                if (index < 0 || index >= 2)
                    throw new IndexOutOfBoundsException(index);
                return index == 0 ? 1. : 0.;
            }
            @Override
            public Object[] toArray() {
                throw new AssertionError("Unbounded host toArray");
            }
            @Override
            public <T> T[] toArray(T[] array) {
                throw new AssertionError("Unbounded host toArray");
            }
        };
    }
    private static NavigationSections.SteeringSettings steering() {
        return new NavigationSections.SteeringSettings(
            new Steering.Settings(1, 100, 0, 2, OptionalDouble.empty(), null, null,
                                  OptionalDouble.empty(), null),
            16, BYTES,
            new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()),
            Optional.empty());
    }
    private static void ready(NavigationProfile profile) {
        var host = new JniProfileFacadeContract.Host();
        try (var plan = profile.openGround(JniProfileFacadeContract.groundAttempt(),
                                           new NavigationProfile.GroundSource(100, 1, 128, BYTES),
                                           JniProfileFacadeContract.groundLimits(WORK, BYTES), host,
                                           null)) {
            require(JniProfileFacadeContract.finish(plan).status() == Status.READY,
                    "actual Ground consumer");
            require(host.samples > 0 && host.validations > 0, "actual geometry and physical proof");
        }
    }
    private static void refused(Status expected, Runnable operation) {
        try {
            operation.run();
        } catch (PlanningException error) {
            require(error.report().status() == expected,
                    "expected " + expected + ", got " + error.report());
            return;
        }
        throw new AssertionError("Expected " + expected);
    }
    private static void composition() {
        for (boolean literal : List.of(false, true)) {
            try (var builder = builder()) {
                if (literal) {
                    builder
                        .commonRepair(new NavigationProfile.RepairSelection(
                            "rgn.lpastar", BYTES, 64, new Revision(203, 1)))
                        .repair(new NavigationProfile.RepairSettings(
                            new Revision(204, 1), IncrementalStrategy.D_STAR_LITE, BYTES, 64));
                } else {
                    builder
                        .commonRepair(new NavigationProfile.RepairSettings(
                            new Revision(203, 1), IncrementalStrategy.LPA_STAR, BYTES, 64))
                        .repair(new NavigationProfile.RepairSelection("rgn.dstarlite", BYTES, 64,
                                                                      new Revision(204, 1)));
                }
                try (var profile = builder.resolve(CATALOGUE)) {
                    require(profile.repairChoice().orElseThrow().origin() ==
                                    NavigationRequest.Origin.PROFILE &&
                                profile.repairChoice().orElseThrow().revision().equals(
                                    new Revision(204, 1)),
                            "typed and literal repair declarations preserve native precedence");
                }
            }
        }
        try (var builder =
                 builder().common(NavigationSections.builder()
                                      .incremental(new NavigationSections.Incremental(
                                          IncrementalStrategy.LPA_STAR, BYTES, 64))
                                      .build(),
                                  new NavigationProfile.ConfigurationLimits(4096, 64, BYTES));
             var profile = builder.resolve(CATALOGUE)) {
            require(NativeProfile.nativeValue(profile)
                        .read(false, new NativeProfile.InspectionLimits(4096, 32, 64, WORK))
                        .info()
                        .orElseThrow()
                        .values()
                        .strategy()
                        .equals("rgn.lpastar"),
                    "legacy incremental declaration maps through its native family");
        }
        try (var builder = base(NativeProfile.builder())
                               .movements(List.of(new NavigationProfile.NamedMove(
                                              "host.surface", GROUND, OptionalDouble.empty())),
                                          List.of("host.surface"));
             var profile = builder.resolve(
                 PROFILE, CATALOGUE,
                 new NavigationProfile.SetupLimits(WORK, 4096, 16, 4096, BYTES, BYTES))) {
            require(profile.compositionReport().isEmpty(),
                    "legacy terminal accepts its historical input budget");
            ready(profile);
        }
        try (var builder =
                 builder()
                     .routing()
                     .domains(Domain.GROUND)
                     .search(SearchStrategy.DIJKSTRA, new NavigationRequest.Search(256, 512, BYTES))
                     .repair(new NavigationProfile.RepairSettings(
                         new Revision(203, 1), IncrementalStrategy.D_STAR_LITE, BYTES, 64))
                     .end()
                     .smoothing(SMOOTHING)
                     .then(PlanSmoothing.Strategy.GREEDY_SHORTCUT)
                     .end()
                     .execution(new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .25, BYTES))
                     .recovery(new NavigationRecovery(
                         Optional.empty(), NavigationRecovery.Continuation.STOP,
                         NavigationRecovery.Continuation.WAIT_FOR_OBSERVATION, false))
                     .end();
             var profile = builder.resolve(CATALOGUE)) {
            var report = profile.compositionReport().orElseThrow();
            require(report.status() == Status.READY && report.work() > 0 && report.wireBytes() > 0,
                    "actual complete composition report");
            require(report.staging().passes() == 1, "native smoothing subchain used");
            require(profile.repairChoice().orElseThrow().revision().equals(new Revision(203, 1)),
                    "native repair selection");
            require(profile.routingDomains().equals(Set.of(Domain.GROUND)),
                    "native domain subchain used");
            ready(profile);
        }
    }
    private static void contracts() {
        try (var builder = builder().repair(new NavigationProfile.RepairSelection(
                 "rgn.dstarlite", BYTES, 64, new Revision(203, 1)));
             var profile = builder.resolve(CATALOGUE)) {
            var host = new JniProfileFacadeContract.Host();
            try (var session = profile.openGroundSession(
                     JniProfileFacadeContract.groundAttempt(),
                     new NavigationProfile.GroundSource(100, 1, 128, BYTES),
                     JniProfileFacadeContract.groundLimits(WORK, BYTES),
                     new NavigationProfile.SessionRevisions(new Revision(22, 1),
                                                            new Revision(900, 1)),
                     host, host)) {
                require(JniProfileFacadeContract.finish(session).plan().status() == Status.READY,
                        "fresh initial session");
                var before = session.report();
                var repair =
                    session.repair(new NavigationSession.Change(
                                       before.source(), before.graph(), new Revision(900, 2),
                                       new Revision(17, 2), new Revision(7, 3), WORK, BYTES),
                                   new long[0], host);
                require(repair.committed() &&
                            JniProfileFacadeContract.finish(session).plan().status() ==
                                Status.STALE,
                        "unpublished live observation never becomes compatible implicitly");
            }
        }
        try (var builder = builder()
                               .commonRoutingDomains(Domain.GROUND)
                               .routing()
                               .domains(Domain.VOLUME)
                               .end()) {
            refused(Status.REFUSED, () -> builder.resolve(CATALOGUE));
        }
        try (var builder =
                 builder()
                     .configuration(NavigationSections.builder()
                                        .execution(new NavigationSections.Execution(
                                            1e-6, 1e-6, 1e-6, .25, BYTES))
                                        .build(),
                                    new NavigationProfile.ConfigurationLimits(4096, 64, BYTES))
                     .execution(new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .25, BYTES))
                     .end()) {
            refused(Status.INVALID, () -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(); var profile = builder.resolve(CATALOGUE)) {
            refused(Status.REFUSED,
                    ()
                        -> profile.forRequest(
                            new NavigationRequest(
                                new Revision(300, 1), Optional.empty(),
                                Optional.of(new NavigationRequest.Search(128, 256, BYTES)),
                                OptionalLong.empty()),
                            new NavigationRequest.Limits(WORK, 4096, 32, 4096, 64, 64)));
        }
        try (var builder = builder()) {
            refused(
                Status.INVALID,
                () -> builder.routing().search("\uD800", new NavigationRequest.Search(1, 2, 4096)));
            try {
                builder.resolve(CATALOGUE);
                throw new AssertionError("failed builder reused");
            } catch (IllegalStateException expected) {
            }
        }
        try (var builder = base(NativeProfile.builder(settings(WORK, BYTES, BYTES)));
             var profile = builder.resolveForSource()) {
            require(profile.compositionReport().orElseThrow().status() == Status.READY,
                    "source managed native terminal");
        }
        try (var builder = builder().requestPolicy(
                 NavigationSections.Policy.allow(NavigationSections.Section.SEARCH));
             var profile = builder.resolve(CATALOGUE);
             var request = profile.forRequest(
                 new NavigationRequest(new Revision(300, 1), Optional.empty(),
                                       Optional.of(new NavigationRequest.Search(128, 256, BYTES)),
                                       OptionalLong.empty()),
                 new NavigationRequest.Limits(WORK, 4096, 32, 4096, 64, 64))) {
            require(request.requestReport().orElseThrow().configuration().search().states() == 128,
                    "public section rights reach the native request resolver");
        }
    }
    private static void ownership() throws Exception {
        try (var catalogue =
                 BoundCatalogue
                     .create(CATALOGUE,
                             List.of(new MovementCatalogue.Entry(
                                 "host.surface",
                                 new MovementCatalogue.Declared(
                                     GROUND.model(),
                                     new MovementDescription(
                                         20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL,
                                         Contact.ENDPOINT_SUPPORT, EndpointSupport.REQUIRED,
                                         OptionalDouble.empty(), false, Optional.empty())),
                                 new MovementCatalogue.Generation(10, List.of(1.)))),
                             new MovementCatalogue.Limits(16, 4096, 64, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var selection = catalogue.select(
                 new MovementCatalogue.SelectionLimits(16, 4096, 1, BYTES), "host.surface");
             var builder =
                 base(NativeProfile.builder(settings(WORK, BYTES, BYTES))).movements(selection);
             var legacy = base(NativeProfile.builder()).movements(selection);
             var stale =
                 base(NativeProfile.builder(settings(WORK, BYTES, BYTES))).movements(selection)) {
            selection.close();
            catalogue.close();
            try (var profile = builder.resolve(CATALOGUE)) {
                ready(profile);
            }
            try (var profile = legacy.resolve(PROFILE, CATALOGUE, SETUP)) {
                ready(profile);
            }
            refused(Status.STALE, () -> stale.resolve(new Revision(333, 1)));
        }
        for (int role = 0; role < 3; ++role) {
            var publicChoice = BoundChoices
                                   .adopt(JniPublicProfileContract.program(0),
                                          new NativeChoice.InspectionLimits(4096, 64, 16, WORK))
                                   .choice()
                                   .orElseThrow();
            try (var builder = builder()) {
                var sections = NavigationSections.builder()
                                   .steering(steering())
                                   .steeringChoice(publicChoice)
                                   .build();
                var caps = new NavigationProfile.ConfigurationLimits(4096, 64, BYTES);
                if (role == 0)
                    builder.common(sections, caps);
                else if (role == 1)
                    builder.configuration(sections, caps);
                else if (publicChoice instanceof SteeringProgram program)
                    builder.steering(steering()).program(program).end();
                else
                    throw new AssertionError("program fixture");
                publicChoice.close();
                try (var profile = builder.resolve(CATALOGUE);
                     var captured = NativeProfile.nativeValue(profile)
                                        .choice(false, BYTES)
                                        .choice()
                                        .orElseThrow()) {
                    require(captured.inspect(new NativeChoice.InspectionLimits(4096, 64, 16, WORK))
                                    .snapshot()
                                    .orElseThrow()
                                    .kind() == NativeChoice.Kind.PROGRAM,
                            "actual shared program in role " + role);
                    ready(profile);
                }
            } finally {
                publicChoice.close();
            }
        }
        try (var builder = builder()) {
            var error = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    builder.limits(LIMITS);
                } catch (Throwable caught) {
                    error.set(caught);
                }
            });
            thread.start();
            thread.join();
            require(error.get() instanceof IllegalStateException, "builder owner thread");
            try (var profile = builder.resolve(CATALOGUE)) {
                ready(profile);
            }
        }
        try (var builder = builder()) {
            var selected = new AbstractList<String>() {
                public int size() {
                    builder.routing().domains(Domain.GROUND);
                    return 1;
                }
                public String get(int index) { return "host.surface"; }
            };
            try {
                builder.movements(List.of(new NavigationProfile.NamedMove("host.surface", GROUND,
                                                                          OptionalDouble.empty())),
                                  selected);
                throw new AssertionError("reentrant list accepted");
            } catch (IllegalStateException expected) {
            }
            try {
                builder.routing();
                throw new AssertionError("fault did not seal setup");
            } catch (IllegalStateException expected) {
            }
        }
    }
    private static void resources() {
        var parameters = new ProfileFollowing.Parameters(
            0, 100, new ProfileFollowing.Limits(8, 8, 8, 8, 4096, BYTES, BYTES), Optional.empty());
        try (var builder = builder()
                               .common(NavigationSections.builder().steering(steering()).build(),
                                       new NavigationProfile.ConfigurationLimits(4096, 64, BYTES))
                               .following(parameters)
                               .linear("rgn.seek")
                               .weights(offeredWeights())
                               .end();
             var profile = builder.resolve(CATALOGUE)) {
            ready(profile);
        }
        try (var builder = builder().common(
                 NavigationSections.builder().strategy(SearchStrategy.DIJKSTRA).build(),
                 new NavigationProfile.ConfigurationLimits(0, 64, BYTES))) {
            refused(Status.MEMORY_LIMIT, () -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder().configuration(
                 NavigationSections.builder().strategy(SearchStrategy.DIJKSTRA).build(),
                 new NavigationProfile.ConfigurationLimits(0, 64, BYTES))) {
            refused(Status.MEMORY_LIMIT, () -> builder.resolve(CATALOGUE));
        }
        try (var builder =
                 builder().common(NavigationSections.builder()
                                      .checks(new NavigationSections.Checks(BYTES, 1e-6, 1e-6))
                                      .build(),
                                  new NavigationProfile.ConfigurationLimits(0, 0, 0));
             var profile = builder.resolve(CATALOGUE)) {
            ready(profile);
        }
        long exact, wire;
        try (var builder = builder(); var profile = builder.resolve(CATALOGUE)) {
            var report = profile.compositionReport().orElseThrow();
            exact = report.work();
            wire = report.wireBytes();
        }
        try (var builder = builder(settings(exact, BYTES, wire));
             var profile = builder.resolve(CATALOGUE)) {
            require(profile.setupWork() == exact, "exact original grant includes catalogue");
        }
        try (var builder = builder(settings(exact - 1, BYTES, wire))) {
            refused(Status.WORK_LIMIT, () -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(settings(WORK, BYTES, wire - 1))) {
            refused(Status.MEMORY_LIMIT, () -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(settings(WORK, 0, BYTES))) {
            refused(Status.MEMORY_LIMIT, () -> builder.resolve(CATALOGUE));
        }
    }
    private static void consumers() {
        try (var model =
                 NativeModel
                     .declared(
                         GROUND.model(),
                         new MovementDescription(20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL,
                                                 Contact.ENDPOINT_SUPPORT, EndpointSupport.REQUIRED,
                                                 OptionalDouble.empty(), false, Optional.empty()),
                         null, new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
                     .model()
                     .orElseThrow();
             var builder = builder().movements(
                 List.of(new NavigationProfile.HostedMove("host.external", model, 10, 1)),
                 List.of("host.external"));
             var profile = builder.resolve(CATALOGUE)) {
            model.close();
            ready(profile);
        }
        var following = new PathFollowing.Settings(
            "rgn.seek", 0, 100, offeredWeights(),
            new PathFollowing.VelocityLimits(1, 100, 0, 2, OptionalDouble.empty(), 16, BYTES),
            new PathFollowing.Limits(8, 8, 8, 8, 4096, BYTES, 0, BYTES, BYTES, BYTES));
        try (var builder =
                 base(NativeProfile.builder())
                     .movements(List.of(new NavigationProfile.NamedMove("host.surface", GROUND,
                                                                        OptionalDouble.empty())),
                                List.of("host.surface"))
                     .following(following)
                     .smoothing(new PlanSmoothing.Settings(
                         List.of(PlanSmoothing.Strategy.GREEDY_SHORTCUT), SMOOTHING.limits(),
                         Optional.empty(), Optional.empty()))
                     .configuration(NavigationSections.builder()
                                        .checks(new NavigationSections.Checks(BYTES, 1e-6, 1e-6))
                                        .build(),
                                    new NavigationProfile.ConfigurationLimits(0, 0, 0))
                     .movementRequestPolicy(new MovementRequest.Policy(true, false, false))
                     .requestPolicy(new NavigationRequest.Policy(true, false));
             var profile = builder.resolve(PROFILE, CATALOGUE, SETUP);
             var request = profile.forRequest(
                 new NavigationRequest(new Revision(300, 1), Optional.empty(), Optional.empty(),
                                       OptionalLong.empty()),
                 new MovementRequest(Optional.of(List.of("host.surface")), List.of()),
                 new MovementRequest.Limits(
                     new NavigationRequest.Limits(WORK, 4096, 32, 4096, 64, 64), BYTES, BYTES,
                     BYTES))) {
            require(profile.compositionReport().isEmpty() &&
                        request.movementRequestReport().isPresent(),
                    "legacy settings and movement rights use the same native resolver");
            ready(request);
        }
        var axes = new OrientedFollowing.Axes(
            null, null, "rgn.face-target", OrientedFollowing.FacingTarget.INDEPENDENT, null, null,
            null, null, null, OptionalDouble.empty(), new Steering.FacingSettings(1, 4, 100));
        try (var builder = builder().orientedFollowing(new OrientedFollowing.Policy(
                 new PathFollowing.Settings(
                     null, 0, 100, List.of(), following.velocity(),
                     new PathFollowing.Limits(0, 8, 8, 8, 4096, BYTES, 0, BYTES, BYTES, BYTES)),
                 axes, new Revision(99, 1), null));
             var profile = builder.resolve(CATALOGUE)) {
            require(NativeProfile.nativeValue(profile)
                        .read(false, new NativeProfile.InspectionLimits(4096, 32, 64, WORK))
                        .info()
                        .orElseThrow()
                        .values()
                        .following()
                        .orElseThrow()
                        .axes()
                        .isPresent(),
                    "oriented legacy following preserved");
        }
        var air = new CubicMovement(new Revision(15, 1), 20, 100, 100, 10, 10, 1, 2, 1, 3,
                                    MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                    EndpointSupport.FORBIDDEN);
        try (var builder = builder().movements(List.of(new NavigationProfile.NamedMove(
                                                   "host.space", air, OptionalDouble.empty())),
                                               List.of("host.space"));
             var profile = builder.resolve(CATALOGUE)) {
            var host = new JniProfileFacadeContract.Host();
            try (var plan =
                     profile.openVolume(JniProfileFacadeContract.volumeAttempt(WORK), host)) {
                profile.close();
                require(JniProfileFacadeContract.finish(plan).status() == Status.READY &&
                            host.classifications > 0,
                        "composed builder actual Volume path after profile close");
            }
        }
        var parameters = new ProfileFollowing.Parameters(
            0, 100, new ProfileFollowing.Limits(8, 8, 8, 8, 4096, BYTES, BYTES), Optional.empty());
        try (var builder = builder()
                               .common(NavigationSections.builder().steering(steering()).build(),
                                       new NavigationProfile.ConfigurationLimits(4096, 64, BYTES))
                               .following(parameters)
                               .linear("rgn.seek")
                               .weights(List.of(1., 0.))
                               .guideRecovery(0)
                               .end();
             var profile = builder.resolve(CATALOGUE)) {
            var host = new JniProfileFacadeContract.Host();
            try (var plan = profile.openGround(
                     JniProfileFacadeContract.groundAttempt(),
                     new NavigationProfile.GroundSource(100, 1, 128, BYTES),
                     JniProfileFacadeContract.groundLimits(WORK, BYTES), host, null)) {
                require(JniProfileFacadeContract.finish(plan).status() == Status.READY,
                        "following plan ready");
                var guide = plan.followingGuide().orElseThrow();
                var admitted = plan.follow(new PathFollowing.Request(
                    new PathFollowing.Permissions(guide, new Revision(700, 1), List.of(0L),
                                                  List.of()),
                    new Revision(701, 1), new Revision(500, 1), BYTES, BYTES, WORK));
                require(admitted.committed(), "composed following actual authority");
                JniPublicPlanContract.journey(
                    admitted.execution().orElseThrow(),
                    new ExecutionDriver(JniProfileFacadeContract.groundAttempt().body(),
                                        JniProfileFacadeContract.groundAttempt().world(),
                                        JniProfileFacadeContract.groundAttempt().initial()));
            }
        }
        try (var builder = builder().repair(new NavigationProfile.RepairSelection(
                 "rgn.dstarlite", BYTES, 64, new Revision(203, 1)));
             var profile = builder.resolve(CATALOGUE)) {
            var host = new JniProfileFacadeContract.Host();
            try (var session = profile.openGroundSession(
                     JniProfileFacadeContract.groundAttempt(),
                     new NavigationProfile.GroundSource(100, 1, 128, BYTES),
                     JniProfileFacadeContract.groundLimits(WORK, BYTES),
                     new NavigationProfile.SessionRevisions(new Revision(22, 1),
                                                            new Revision(900, 1)),
                     host, host)) {
                profile.close();
                require(JniProfileFacadeContract.finish(session).plan().status() == Status.READY,
                        "builder result owns a real independent D* Lite session");
                var before = session.report();
                var repaired =
                    session.repair(new NavigationSession.Change(
                                       before.source(), before.graph(), new Revision(900, 2),
                                       new Revision(17, 2), new Revision(7, 3), WORK, BYTES),
                                   new long[0], host);
                require(session.publishWorld(new Revision(7, 3)) == Status.READY,
                        "host explicitly publishes the corresponding live observation");
                var after = JniProfileFacadeContract.finish(session);
                require(repaired.committed() && repaired.status() == Status.READY &&
                            after.plan().status() == Status.READY,
                        "actual repair using builder configuration and retained worlds: " +
                            repaired + " -> " + after);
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
        System.out.println("JNI profile builder " + args[1] + ": OK");
    }
}
