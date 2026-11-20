// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.dsl.VolumeNavigation;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.NamedMove;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession.Departure;
import rgn.navigation.session.NavigationSession.PathStep;
import rgn.navigation.session.NavigationSession.StoppedDeparture;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest.AttemptLimits;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ExecutionDriver.SAMPLE_WORK;
import static rgn.ExecutionDriver.expectRetained;
import static rgn.ExecutionDriver.references;
import static rgn.navigation.search.SearchStrategy.A_STAR;

public final class VolumeContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 VELOCITY = new Vec3(.25, 0, 0);
    private static final State START = new State(new Vec3(2, 4, 4), VELOCITY, OptionalLong.empty(), 11);
    static final State GOAL = new State(new Vec3(14, 4, 4), VELOCITY, OptionalLong.empty(), 11);
    private static final State CENTER = new State(new Vec3(8, 8, 8), ZERO, OptionalLong.empty(), START.hostState());
    private static final Revision MODEL = new Revision(3, 1);
    private static final Revision EXECUTION = new Revision(5, 1);
    private static final double STEP = .125;
    private static final double TOLERANCE = 1e-6;

    private VolumeContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 3) {
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
            var planner = VolumePlanner.load(Path.of(args[0]));
            switch (args[2]) {
            case "profile" -> sharedProfile();
            case "theta" -> anyAngleProfile("rgn.thetastar");
            case "lazy-theta" -> anyAngleProfile("rgn.lazythetastar");
            case "host-smoothing" -> {
                observedArrival(planner, SmoothingCase.HOST_SINGLE);
                observedArrival(planner, SmoothingCase.HOST_CHAIN);
            }
            case "integrated-smoothing" -> {
                invalidSmoothing(planner, fixture(1024, 1 << 20, GOAL), new Host());
                observedArrival(planner, SmoothingCase.NATIVE);
                smoothingAcrossRepair(planner);
            }
            default -> throw new IllegalArgumentException(args[2]);
            }
            return;
        }
        var planner = VolumePlanner.load(Path.of(args[0]));
        journey(planner, false);
        journey(planner, true);
        sharedProfile();
        failures(planner);
        for (var smoothing : SmoothingCase.values()) {
            observedArrival(planner, smoothing);
        }
        stopAfterUnknown(planner);
        staleBeforeEffect(planner);
        for (var strategy : IncrementalStrategy.values()) {
            incremental(planner, strategy, false);
            incremental(planner, strategy, true);
        }
        resumeFromStop(planner, false, false);
        resumeFromStop(planner, true, false);
        resumeFromStop(planner, false, true);
        resumeFromStop(planner, true, true);
        smoothingAcrossRepair(planner);
    }

    private static void anyAngleProfile(String anyAngle) {
        var request = fixture(1024, 1 << 20, GOAL);
        var caps = request.limits();
        var execution = caps.preparation();
        var attempt = new AttemptLimits(execution.work(), execution.inputBytes(),
            caps.volumeTemporaryBytes(), caps.volumeRetainedBytes(), caps.volumeCells(),
            caps.sourceBytes(), caps.sourceScratchBytes(), caps.proposalsPerState());
        var search = new NavigationRequest.Search(caps.searchStates(), caps.queueEntries(), caps.searchBytes());
        var move = request.moves().getFirst();
        var world = new VolumeNavigation.World(request.world(), request.domain(), request.gravity());
        for (var key : List.of("rgn.astar", anyAngle)) {
            var host = new Host();
            host.splitAway = true;
            try (var builder = NavigationProfile.profile(
                                       NavigationContextContract.chainSettings(8192, 65536, 3, 65536))
                                   .routing(A_STAR)
                                   .execution(request.settings().execution())
                                   .limits(new NavigationProfile.Limits(caps.searchStates(), caps.queueEntries(),
                                       caps.searchBytes(), caps.pathBytes(), execution.checkBytes(),
                                       execution.sequencePhases(), execution.sequenceScratchBytes(),
                                       execution.sequenceBytes(), execution.samplingBytes()))
                                   .movements(List.of(new NamedMove("volume", move.movement(),
                                       OptionalDouble.of(move.maximumControlAcceleration()))), List.of("volume"))) {
                builder.routing().search(key, search).end();
                try (var profile = builder.resolve(new Revision(203, 1));
                     var plan = new VolumeNavigation().agent(request.body()).usingProfile(profile)
                         .in(world).variants(request.variants()).from(request.start()).goal(request.goal())
                         .open(request.request(), host, attempt)) {
                    var report = finish(plan);
                    require(report.status() == Status.READY && host.validations > 0 &&
                                (key.equals(anyAngle) ? report.phases() == 1 : report.phases() > 1),
                            "native registry selection changes the physical route");
                    require(plan.phase(0).orElseThrow().initial().equals(request.start()) &&
                                plan.phase(report.phases() - 1).orElseThrow().terminal().equals(request.goal()),
                            "both strategies retain the exact requested endpoints");
                }
            }
        }
        System.out.println("PASS Java Volume " + anyAngle + " through the named profile registry");
    }

    static VolumeRequest fixture(long inputBytes, long volumeCells, State goal) {
        var motion = new CubicMovement(MODEL, 100, 100, 100, 10, 100, 2, 1, 0, 0,
            MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN);
        var settings = new VolumeRequest.Settings(A_STAR,
            new PreparationSettings(1e-6, 1e-6, 1e-6, .125));
        var preparation = new PreparationLimits(4_000_000, inputBytes, 1, 64,
            1 << 18, 1 << 18, 1 << 18, 1 << 16);
        var limits = new VolumeRequest.Limits(preparation, 1 << 20, 1 << 22, volumeCells,
            1 << 20, 1 << 20, 1024, 1024, 2048, 1 << 22, 1 << 20);
        var domain = new VolumeRequest.Domain(new Vec3(1_000_000, -1_000_000, 2_000_000),
            new Bounds(ZERO, new Vec3(16, 16, 16)), 3);
        return new VolumeRequest(new Revision(1, 1), new Revision(2, 1), 42, domain,
            new Vec3(0, -10, 0), START, goal, List.of(new VolumeRequest.Variant(ZERO, 11)),
            List.of(new VolumeRequest.Move(motion, 100)), settings, limits);
    }

    static void requestProfile() {
        requestProfile(false);
    }
    static void movementRequestProfile() {
        requestProfile(true);
    }
    static void sectionRequestProfile(NavigationSections sections, Status expected) {
        requestProfile(false, sections, expected);
    }
    private static void requestProfile(boolean movementOverrides) {
        requestProfile(movementOverrides, null, Status.READY);
    }
    private static void requestProfile(boolean movementOverrides, NavigationSections sections,
                                       Status expected) {
        var request = fixture(1024, 1 << 20, GOAL);
        var caps = request.limits();
        var execution = caps.preparation();
        var move = request.moves().getFirst();
        var updatedModel = new Revision(move.movement().model().identity(),
                                        move.movement().model().revision() + 1);
        var builder =
            NavigationProfile.profile()
                .routing(request.settings().strategy())
                .execution(request.settings().execution())
                .limits(new NavigationProfile.Limits(
                    caps.searchStates(), caps.queueEntries(), caps.searchBytes(), caps.pathBytes(),
                    execution.checkBytes(), execution.sequencePhases(),
                    execution.sequenceScratchBytes(), execution.sequenceBytes(),
                    execution.samplingBytes()))
                .movements(
                    List.of(new NamedMove("volume", move.movement(),
                                          OptionalDouble.of(move.maximumControlAcceleration()))),
                    List.of("volume"));
        if (sections != null)
            builder.requestPolicy(SectionRequestContract.ALL);
        if (movementOverrides)
            builder.movementRequestPolicy(new MovementRequest.Policy(false, true, false));
        boolean resolved = false;
        try (var parent = builder.resolve(new Revision(200, 1), new Revision(201, 1),
                                          new SetupLimits(8192, 4096, 4, 64, 8192, 8192));
             var child = sections != null
                             ? parent.forRequest(SectionRequestContract.navigation(false), sections,
                                                 SectionRequestContract.LIMITS)
                         : movementOverrides
                             ? parent.forRequest(
                                   MovementRequestContract.navigation(false),
                                   MovementRequestContract.costOverride("volume", updatedModel),
                                   MovementRequestContract.LIMITS)
                             : parent.forRequest(
                                   new NavigationRequest(new Revision(203, 1), Optional.empty(),
                                                         Optional.empty(), OptionalLong.empty()),
                                   new NavigationRequest.Limits(8192, 128, 4, 64, 4, 0))) {
            resolved = true;
            parent.close();
            var host = movementOverrides ? new Host(updatedModel) : new Host();
            try (var plan = new VolumeNavigation()
                                .agent(request.body())
                                .usingProfile(child)
                                .in(new VolumeNavigation.World(request.world(), request.domain(),
                                                               request.gravity()))
                                .variants(request.variants())
                                .from(request.start())
                                .goal(request.goal())
                                .open(request.request(), host,
                                      new AttemptLimits(
                                          execution.work(), execution.inputBytes(),
                                          caps.volumeTemporaryBytes(), caps.volumeRetainedBytes(),
                                          caps.volumeCells(), caps.sourceBytes(),
                                          caps.sourceScratchBytes(), caps.proposalsPerState()))) {
                child.close();
                var report = plan.report();
                for (int step = 0; step < 128 && report.status() == Status.PLANNING; ++step)
                    report = plan.advance(64);
                if (expected != Status.READY) {
                    require(report.status() == expected,
                            "typed sequence cap changes preparation: " + report);
                    return;
                }
                require(report.status() == Status.READY && report.phases() > 0,
                        "Volume chain uses shared request snapshot after parent closure");
                if (movementOverrides)
                    require(report.cost() == 0 &&
                                plan.phase(0).orElseThrow().model().equals(updatedModel),
                            "Volume applies native objective after profile closure");
            }
        } catch (PlanningException failure) {
            if (expected == Status.READY)
                throw failure;
            require(resolved && failure.report().status() == expected,
                    "section resolved before preparation refusal: " + failure.report());
        }
    }

    private static void sharedProfile() {
        var request = fixture(1024, 1 << 20, GOAL);
        var configured = request.limits();
        var execution = configured.preparation();
        var limits = new NavigationProfile.Limits(
            configured.searchStates(), configured.queueEntries(), configured.searchBytes(),
            configured.pathBytes(), execution.checkBytes(), execution.sequencePhases(),
            execution.sequenceScratchBytes(), execution.sequenceBytes(), execution.samplingBytes());
        // Keep enough input space to resolve both movement families.
        var setup = new SetupLimits(1024, 8192, 2, 32, 4096, 4096);
        var attempt = new AttemptLimits(
            execution.work(), execution.inputBytes(), configured.volumeTemporaryBytes(),
            configured.volumeRetainedBytes(), configured.volumeCells(), configured.sourceBytes(),
            configured.sourceScratchBytes(), configured.proposalsPerState());
        var noWork = new AttemptLimits(0, attempt.inputBytes(), attempt.volumeTemporaryBytes(),
                                       attempt.volumeRetainedBytes(), attempt.volumeCells(),
                                       attempt.sourceBytes(), attempt.sourceScratchBytes(),
                                       attempt.proposalsPerState());
        var motion = request.moves().getFirst();
        var floor = GroundContract.request(12, 1024, 4_000_000);
        var ground = floor.moves().getFirst();
        var floorMotion = new CubicMovement(
            new Revision(4, 1), ground.speed(), ground.acceleration(), ground.range(),
            ground.maximumDuration(), ground.generationDistance(), ground.duration(),
            ground.costPerSecond(), ground.fixedCost(), ground.priority(), ground.metric(),
            ground.contact(), ground.endpoints());
        var builder =
            NavigationProfile.profile()
                .routing(request.settings().strategy())
                .execution(request.settings().execution())
                .limits(limits)
                .movements(
                    List.of(new NamedMove("volume", motion.movement(),
                                          OptionalDouble.of(motion.maximumControlAcceleration())),
                            new NamedMove("ground", floorMotion, OptionalDouble.empty())),
                    List.of("volume", "ground"));
        var direct = new Host();
        var detour = new Host();
        detour.solid = true;
        var navigation = new VolumeNavigation();
        var world =
            new VolumeNavigation.World(request.world(), request.domain(), request.gravity());
        var next = new VolumeNavigation.World(
            new Revision(request.world().identity(), request.world().revision() + 1),
            request.domain(), request.gravity());
        try (var profile = builder.resolve(new Revision(12, 1), new Revision(11, 1), setup)) {
            require(profile.setupWork() > 0 && profile.setupWork() <= setup.work(),
                    "bounded profile setup");
            var chain = navigation.agent(request.body())
                            .usingProfile(profile)
                            .in(world)
                            .variants(request.variants())
                            .from(request.start())
                            .goal(request.goal());
            try (var ignored = chain.open(request.request(), direct, noWork)) {
                throw new AssertionError("Opened Volume plan with zero work");
            } catch (PlanningException error) {
                require(error.report().status() == Status.WORK_LIMIT && direct.classifications == 0,
                        "zero attempt work refuses before classification");
            }
            var floorLimits = floor.limits();
            var floorAttempt = new GroundRequest.Attempt(
                floor.world(), floor.request(), floor.body(), floor.mesh(), floor.gravity(),
                floor.start(), floor.goal());
            var floorSource = new GroundSource(
                floor.settings().edgeSpacing(), floor.settings().projectionDistance(),
                floorLimits.sourceStates(), floorLimits.sourceBytes());
            var floorHost =
                new GroundContract.Host(.5, floor.body(), floorMotion.model().identity());
            try (var first = chain.open(request.request(), direct, attempt);
                 var second = chain.in(next).open(new Revision(request.request().identity(), 2),
                                                  detour, attempt);
                 var onGround = profile.openGround(floorAttempt, floorSource,
                                                   GroundRequest.AttemptLimits.from(floorLimits),
                                                   floorHost, null)) {
                profile.close();
                var firstReport = finish(first);
                var secondReport = finish(second);
                require(finish(onGround).status() == Status.READY && floorHost.validations() > 0 &&
                            onGround.phase(0).orElseThrow().model().equals(floorMotion.model()),
                        "same profile selects the compatible Ground model");
                require(firstReport.status() == Status.READY && firstReport.phases() == 1 &&
                            secondReport.status() == Status.READY && secondReport.phases() > 1,
                        "resolved profile retains direct and detour plans after closing");
                require(first.phase(0).orElseThrow().model().equals(MODEL) &&
                            second.phase(secondReport.phases() - 1)
                                .orElseThrow()
                                .terminal()
                                .equals(request.goal()) &&
                            direct.classifications > 0 && direct.validations > 0 &&
                            detour.classifications > 0 && detour.validations > 0,
                        "independent hosts and exact phase result");
            }
        }
        var low = new Host();
        try (var constrained = NavigationProfile.profile()
                                   .routing(request.settings().strategy())
                                   .execution(request.settings().execution())
                                   .limits(limits)
                                   .movements(List.of(new NamedMove("volume", motion.movement(),
                                                                    OptionalDouble.of(1))),
                                              List.of("volume"));
             var profile = constrained.resolve(new Revision(12, 2), new Revision(11, 2), setup);
             var plan = navigation.agent(request.body())
                            .usingProfile(profile)
                            .in(world)
                            .variants(request.variants())
                            .from(request.start())
                            .goal(request.goal())
                            .open(request.request(), low, attempt)) {
            require(finish(plan).status() == Status.NO_PATH && low.classifications > 0 &&
                        low.validations == 0,
                    "control acceleration remains enforced by the resolved model");
        }
    }

    private static void journey(VolumePlanner planner, boolean detour) throws InterruptedException {
        var host = new Host();
        host.solid = detour;
        var plan = planner.open(fixture(1024, 1 << 20, GOAL), host);
        var classified = host.classifications;
        Report report;
        long validated;
        try (plan) {
            report = finish(plan);
            require(report.status() == Status.READY && report.work() <= 4_000_000, "bounded ready report");
            require(detour ? report.phases() > 1 : report.phases() == 1, "direct or multi-phase detour");
            require(classified > 0 && host.classifications == classified && host.validations > 0,
                "classifier ends at open and validator stays alive");
            var previous = START;
            for (long index = 0; index < report.phases(); index++) {
                var phase = plan.phase(index).orElseThrow();
                require(previous.equals(phase.initial()), "exact continuous phases");
                require(phase.model().equals(MODEL) && phase.duration() == 2 && phase.cost() == 2,
                    "phase preserves the declared model, cost and duration");
                previous = phase.terminal();
            }
            require(previous.equals(GOAL) && plan.phase(report.phases()).isEmpty(), "exact goal");
            var failure = new AtomicReference<Throwable>();
            var otherThread = new Thread(() -> {
                try {
                    plan.close();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            otherThread.start();
            otherThread.join();
            require(failure.get() instanceof WrongThreadException, "owner thread");
            validated = host.validations;
        }
        require(host.validations == validated && host.classifications == classified, "close without calls");
        try {
            plan.advance(1);
            throw new AssertionError("Closed Volume plan advanced");
        } catch (IllegalStateException expected) {
            require(host.validations == validated && host.classifications == classified, "closed without calls");
        }
        System.out.printf("volume detour=%d phases=%d cost=%.0f duration=%.0f work=%d%n",
            detour ? 1 : 0, report.phases(), report.cost(), report.duration(), report.work());
    }

    private static void failures(VolumePlanner planner) {
        var host = new Host();
        var input = fixture(1024, 1 << 20, GOAL);
        reject(planner, fixture(1, 1 << 20, GOAL), host, Status.MEMORY_LIMIT, null);
        var supported = new State(GOAL.position(), GOAL.velocity(), OptionalLong.of(1), GOAL.hostState());
        reject(planner, fixture(1024, 1 << 20, supported), host, Status.INVALID, null);
        require(host.classifications == 0, "quota and invalid anchor refused before querying host");
        invalidSmoothing(planner, input, host);
        long exactInput = input.variants().size() * NativeContext.controls().variantBytes() +
                          input.moves().size() * NativeContext.choiceBytes();
        reject(planner, fixture(exactInput - 1, 1 << 20, GOAL), host, Status.MEMORY_LIMIT, null);
        require(host.classifications == 0, "combined Volume input refused before classification");
        try (var plan = planner.open(fixture(exactInput, 1 << 20, GOAL), new Host())) {
            require(finish(plan).status() == Status.READY, "exact combined Volume input");
        }

        host.solid = true;
        reject(planner, fixture(1024, 1, GOAL), host, Status.MEMORY_LIMIT, null);
        host.solid = false;
        host.unknown = true;
        reject(planner, input, host, Status.MISSING_DATA, null);
        host.unknown = false;
        host.classifyStatus = Status.STALE;
        reject(planner, input, host, Status.STALE, null);
        host.classifyStatus = Status.READY;
        host.overspend = true;
        reject(planner, input, host, Status.WORK_LIMIT, null);
        host.overspend = false;

        var marker = new IllegalStateException("classification failed");
        host.classifyFailure = marker;
        reject(planner, input, host, Status.CALLBACK_FAILURE, marker);
        host.classifyFailure = null;
        host.validateStatus = Status.STALE;
        reject(planner, input, host, Status.STALE, null);
        host.validateStatus = Status.READY;
        host.validateFailure = marker;
        reject(planner, input, host, Status.CALLBACK_FAILURE, marker);
    }

    private static void invalidSmoothing(VolumePlanner planner, VolumeRequest input, Host host) {
        var badSmoothing = new PlanSmoothing.Settings(
            List.of(PlanSmoothing.Strategy.GRADIENT_DESCENT),
            new PlanSmoothing.Limits(1, 1024, 8, 4, 1, 0, 1 << 18, 1 << 18), Optional.empty());
        try (var unexpected = planner.openWithSmoothing(input, host, badSmoothing)) {
            throw new AssertionError("Accepted incomplete smoothing " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == Status.INVALID && host.classifications == 0 &&
                        host.validations == 0,
                    "invalid options refused before consulting the physical host");
        }
    }

    private static NavigationPlan prepareDetour(VolumePlanner planner, VolumeRequest request, Host world) {
        world.solid = true;
        var plan = planner.open(request, world);
        try {
            var prepared = finish(plan);
            require(prepared.status() == Status.READY && prepared.phases() > 1, "prepared Volume detour");
            return plan;
        } catch (RuntimeException | Error error) {
            plan.close();
            throw error;
        }
    }

    private static NavigationPlan prepareSmoothed(VolumePlanner planner, VolumeRequest request, Host host) {
        host.solid = true;
        var limits = new PlanSmoothing.Limits(2, 1024, 64, 8, 1, 1, 1 << 18, 1 << 18);
        var settings = new PlanSmoothing.Settings(List.of(PlanSmoothing.Strategy.GREEDY_SHORTCUT,
            PlanSmoothing.Strategy.CATMULL_ROM), limits, Optional.empty());
        var plan = planner.openWithSmoothing(request, host, settings);
        boolean prepared = false;
        try {
            var original = finish(plan);
            require(original.status() == Status.READY && original.phases() > 1, "configured detour ready");
            var sequence = plan.smoothingRevision().orElseThrow();
            var output = new Revision(sequence.identity(), sequence.revision() + 1);
            var permissions = new Revision(8, 1);
            var protectedState = plan.phase(0).orElseThrow().terminal();
            var noWork = new PlanSmoothing.Input(sequence, permissions, output, List.of(0L),
                List.of(1L), true, 0, 1024);
            require(plan.smooth(noWork).status() == Status.WORK_LIMIT && plan.report().equals(original),
                "the failed smoothing grant leaves the original report");
            var input = new PlanSmoothing.Input(sequence, permissions, output, List.of(0L),
                List.of(1L), true, 1 << 20, 1024);
            var noMemory = new PlanSmoothing.Input(sequence, permissions, output, List.of(0L),
                List.of(1L), true, input.work(), 2 * Long.BYTES);
            require(plan.smooth(noMemory).status() == Status.MEMORY_LIMIT && plan.report().equals(original),
                "wire ordinals fit but the native model conversion does not");
            host.validateStatus = Status.COLLISION;
            var refused = plan.smooth(input);
            require(refused.status() == Status.REFUSED && !refused.committed() && plan.report().equals(original),
                "the native host refuses the rebuilt sequence and the original stays ready");
            host.validateStatus = Status.READY;
            var smoothed = plan.smooth(input);
            require(smoothed.status() == Status.READY && smoothed.committed() && smoothed.changed()
                && smoothed.completedPasses() == 2 && plan.report().phases() < original.phases()
                && smoothed.work() <= input.work() && plan.smoothingRevision().orElseThrow().equals(output)
                && plan.phase(0).orElseThrow().terminal().equals(protectedState),
                "the ordered chain publishes one version and preserves the protected junction");
            var stale = plan.smooth(input);
            require(stale.status() == Status.STALE && !stale.committed() && stale.work() == 0 &&
                        plan.smoothingRevision().orElseThrow().equals(output),
                    "old ordinal permissions are stale");
            prepared = true;
            return plan;
        } finally {
            if (!prepared) {
                plan.close();
            }
        }
    }

    private enum SmoothingCase { NONE, NATIVE, HOST_SINGLE, HOST_CHAIN }

    private static SmoothingPass.Result runHostPass(Host host, SmoothingPass pass) {
        host.lastPass = pass;
        boolean reshaped = false;
        for (;;) {
            var info = pass.inspect();
            require(info.status() == Status.READY, "read the borrowed cursor");
            if (info.position() == info.phases()) {
                return new SmoothingPass.Result(Status.READY, 1);
            }
            if (info.windowEnd() > info.position() + 1) {
                if (!reshaped) {
                    var phase = pass.phase(info.position()).value().orElseThrow();
                    var state = phase.phase().terminal();
                    var knot =
                        new SmoothingPass.Knot(state.position(), state.velocity(), phase.end());
                    var unchanged = pass.reshape(List.of(knot));
                    require(unchanged.status() == Status.READY && !unchanged.accepted(),
                            "unchanged knot leaves the input");
                    var constraints = new SmoothingPass.CurveConstraints(1e-6, true);
                    var constrained = pass.reshape(List.of(knot), constraints);
                    require(constrained.status() == Status.READY && !constrained.accepted(),
                            "constrained unchanged trial preserves the input");
                    var alteredVelocity = new Vec3(state.velocity().x() + STEP,
                                                   state.velocity().y(), state.velocity().z());
                    var altered =
                        new SmoothingPass.Knot(state.position(), alteredVelocity, phase.end());
                    var rejected = pass.reshape(List.of(altered), constraints);
                    require(rejected.status() == Status.READY && !rejected.accepted() &&
                                pass.inspect().position() == info.position(),
                            "the realized non-natural trial leaves the cursor in place");
                    try {
                        pass.reshape(List.of(knot), null);
                        throw new AssertionError("A constrained pass requires constraints");
                    } catch (NullPointerException expected) {
                        require(pass.inspect().position() == info.position(),
                                "null leaves the cursor in place");
                    }
                    reshaped = true;
                }
                host.trialPass = pass;
                var rejected = pass.shortcut(info.position() + 2);
                host.trialPass = null;
                require(rejected.status() == Status.READY && !rejected.accepted(), "physical refusal preserves the cursor");
            }
            require(pass.keep() == Status.READY, "cover the input after a refused trial");
        }
    }

    private static NavigationPlan prepareHostSmoothed(VolumePlanner planner, VolumeRequest request,
                                                      Host host, boolean chain) {
        host.solid = true;
        var strategies =
            chain ? List.of(PlanSmoothing.Strategy.HOST, PlanSmoothing.Strategy.GREEDY_SHORTCUT)
                  : List.of(PlanSmoothing.Strategy.HOST);
        var settings = new PlanSmoothing.Settings(
            strategies, new PlanSmoothing.Limits(2, 1024, 64, 8, 1, 0, 1 << 18, 1 << 18),
            Optional.empty());
        var plan = planner.openWithSmoothing(request, host, settings);
        boolean prepared = false;
        try {
            var original = finish(plan);
            require(original.status() == Status.READY && original.phases() > 1, "host chain detour is ready");
            var sequence = plan.smoothingRevision().orElseThrow();
            var input = sessionSmoothingInput(sequence, 1 << 20);
            require(plan.smooth(input).status() == Status.UNSUPPORTED && plan.report().equals(original),
                "configured host slot requires an explicit callback");
            var fault = new IllegalArgumentException("host pass failed");
            try {
                plan.smooth(input, (pass, available) -> {
                    host.lastPass = pass;
                    throw fault;
                });
                throw new AssertionError("callback failure was lost");
            } catch (IllegalStateException error) {
                if (error.getCause() != fault)
                    throw new AssertionError("The original callback cause must be observable",
                                             error);
                require(plan.report().equals(original),
                        "Callback failure must preserve the original report");
                require(host.lastPass.inspect().status() == Status.STALE,
                        "The callback pass must expire");
            }
            var excessive = plan.smooth(input, (pass, available) -> new SmoothingPass.Result(Status.READY, available + 1));
            require(excessive.status() == Status.WORK_LIMIT && !excessive.committed() && plan.report().equals(original),
                "host work shares the smoothing grant");
            var refused = plan.smooth(input, (pass, available) -> {
                require(pass.configuration(new SmoothingPass.InspectionLimits(0, 0, 0)).status() ==
                            Status.MEMORY_LIMIT,
                        "direct HOST inspection exceeds its cap");
                return null;
            });
            require(refused.status() == Status.MEMORY_LIMIT && !refused.committed() &&
                        plan.smoothingRevision().orElseThrow().equals(sequence),
                    "direct HOST reports its native refusal and preserves the sequence");
            var result = plan.smooth(input, (pass, available) -> runHostPass(host, pass));
            require(result.status() == Status.READY && result.changed() == chain &&
                        result.committed() && result.completedPasses() == strategies.size() &&
                        result.work() <= input.work() && host.physicalRefusals > 0 &&
                        host.lastPass.keep() == Status.STALE,
                    "host pass and native shortcut compose with physical validation");
            prepared = true;
            return plan;
        } finally {
            if (!prepared) {
                plan.close();
            }
        }
    }

    private static void observedArrival(VolumePlanner planner, SmoothingCase smoothing) {
        var request = fixture(1024, 1 << 20, GOAL);
        var world = new Host();
        try (var plan = switch (smoothing) {
            case NONE -> prepareDetour(planner, request, world);
            case NATIVE -> prepareSmoothed(planner, request, world);
            case HOST_SINGLE, HOST_CHAIN ->
                prepareHostSmoothed(planner, request, world, smoothing == SmoothingCase.HOST_CHAIN);
        }) {
            var prepared = plan.report();
            var validated = world.validations;
            var classified = world.classifications;
            var host = new ExecutionDriver(request.body(), request.world(), request.start());
            var execution = plan.admit(EXECUTION);
            long transitions = 0;
            long tickLimit = (long) (prepared.duration() / STEP) + prepared.phases() + 1;
            for (long tick = 0; tick < tickLimit && execution.report().phase() != MovementExecution.Phase.COMPLETED;
                 ++tick) {
                var proposal = execution.propose(host.current, STEP);
                require(proposal.report().arrival().isEmpty() && proposal.report().authority() == Authority.UNKNOWN,
                    "publication does not confirm arrival");
                var command = proposal.command().orElseThrow();
                if (command.kind() == CommandKind.TRANSITION) {
                    require(near(host.current.state().position(), command.phase().initial().position())
                        && near(host.current.state().velocity(), command.phase().initial().velocity()),
                        "host observes the physical junction");
                    ++transitions;
                }
                var reference = references(execution, command);
                var receipt = host.apply(command, reference);
                if (reference != null) {
                    require(near(host.current.state().position(), reference.end().position())
                        && near(host.current.state().velocity(), reference.end().velocity()),
                        "integrated body agrees with reference");
                }
                var report = execution.acknowledge(receipt);
                require(report.phase() == MovementExecution.Phase.ACTIVE
                    || report.phase() == MovementExecution.Phase.COMPLETED, "observed Volume progress");
            }
            var report = execution.report();
            var arrival = report.arrival().orElseThrow();
            require(report.phase() == MovementExecution.Phase.COMPLETED && report.authority() == Authority.FREE
                && arrival.equals(host.current) && arrival.owner().isEmpty() && arrival.time() == prepared.duration()
                && near(arrival.state().position(), GOAL.position()) && near(arrival.state().velocity(), GOAL.velocity())
                && arrival.state().support().isEmpty() && transitions == prepared.phases() - 1,
                "arrival is the host's released observation after every junction");
            require(world.validations > validated && world.classifications == classified,
                "execution revalidates phases without rebuilding geometry");
            System.out.printf("volume observed phases=%d transitions=%d effects=%d%n",
                prepared.phases(), transitions, host.effects);
        }
    }

    private static void stopAfterUnknown(VolumePlanner planner) {
        var request = fixture(1024, 1 << 20, GOAL);
        try (var plan = prepareDetour(planner, request, new Host())) {
            var host = new ExecutionDriver(request.body(), request.world(), request.start());
            var execution = plan.admit(EXECUTION);
            var begin = execution.propose(host.current, STEP).command().orElseThrow();
            require(begin.kind() == CommandKind.BEGIN, "begin Volume effect");
            require(execution.acknowledge(host.apply(begin, null)).authority() == Authority.OWNED,
                "Volume authority engaged");
            expectRetained(plan);

            var advance = execution.propose(host.current, STEP).command().orElseThrow();
            require(advance.kind() == CommandKind.ADVANCE, "advance awaits receipt");
            var deferred = execution.propose(host.current, STEP);
            require(deferred.command().isEmpty() && deferred.report().pendingSequence() == advance.sequence(),
                "deferred receipt does not republish a command");
            var denied = execution.samplePending(advance.sequence(), host.current.source(), 0);
            require(denied.status() == Status.WORK_LIMIT && denied.work() == 0 && denied.references().isEmpty(),
                "zero reference work refuses without output");
            var partial = execution.samplePending(advance.sequence(), host.current.source(), 1);
            require(partial.status() == Status.WORK_LIMIT && partial.work() == 1 && partial.references().isEmpty(),
                "one sample cannot expose an incomplete reference pair");
            var revised = new Revision(request.world().identity(), request.world().revision() + 1);
            var stale = execution.samplePending(advance.sequence(), revised, SAMPLE_WORK);
            require(stale.status() == Status.STALE && stale.work() == 0 && stale.references().isEmpty(),
                "changed revision refuses references without work");

            var applied = host.apply(advance, references(execution, advance));
            var unknown = new Receipt(advance.execution(), advance.sequence(), Disposition.UNKNOWN,
                Issue.NONE, Status.READY, Optional.empty());
            var waiting = execution.acknowledge(unknown);
            require(waiting.authority() == Authority.UNKNOWN && waiting.pendingSequence() == advance.sequence(),
                "unknown result pins authority");
            expectRetained(plan);
            require(execution.propose(host.current, STEP).command().isEmpty(), "unknown effect not replayed");
            var wrong = new Receipt(applied.execution(), applied.sequence() + 1, applied.disposition(),
                applied.issue(), applied.movement(), applied.observation());
            require(execution.acknowledge(wrong).event() == Event.IGNORED, "another effect key cannot reconcile");
            require(execution.requestInterruption().interruptionRequested(), "stop requested while receipt pending");
            require(execution.acknowledge(applied).authority() == Authority.OWNED && host.effects == 2,
                "known receipt reconciles without repeating the effect");

            host.revise();
            var beforeStop = host.current;
            var stop = execution.propose(beforeStop, STEP).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT, "stop under revised world");
            var report = execution.acknowledge(host.apply(stop, null));
            require(report.phase() == MovementExecution.Phase.INTERRUPTED && report.authority() == Authority.FREE
                && report.arrival().isEmpty() && host.current.owner().isEmpty()
                && host.current.time() > beforeStop.time()
                && !near(host.current.state().position(), beforeStop.state().position())
                && host.current.state().velocity().equals(ZERO) && host.effects == 3,
                "host braking observation releases ownership without claiming arrival");
        }
    }

    private static void staleBeforeEffect(VolumePlanner planner) {
        var request = fixture(1024, 1 << 20, GOAL);
        try (var plan = prepareDetour(planner, request, new Host())) {
            var host = new ExecutionDriver(request.body(), request.world(), request.start());
            host.revise();
            var proposal = plan.admit(EXECUTION).propose(host.current, STEP);
            require(proposal.command().isEmpty() && proposal.report().movement() == Status.STALE
                && proposal.report().authority() == Authority.FREE && host.effects == 0,
                "stale initial observation publishes no effect");
        }
    }

    private static boolean near(Vec3 left, Vec3 right) {
        return Math.abs(left.x() - right.x()) <= TOLERANCE
            && Math.abs(left.y() - right.y()) <= TOLERANCE
            && Math.abs(left.z() - right.z()) <= TOLERANCE;
    }

    private static void incremental(VolumePlanner planner, IncrementalStrategy strategy, boolean resolved) {
        var request = fixture(1024, 1 << 20, GOAL);
        var source = new Revision(30, 1);
        var graph = new Revision(40, 1);
        var initial = new Host();
        var live = new Host();
        var blocked = new Host();
        blocked.solid = true;
        var reopened = new Host();
        var input = new VolumePlanner.SessionInput(request, source, graph, 1 << 20, 3);
        // The fixed source is the two anchors and one variant of the free root.
        long[] ids = {0, 1, 2};
        try (var session = resolved ? openResolved(input, strategy, initial, live::validate)
            : planner.openSession(input, strategy, initial, live::validate)) {
            var before = finish(session, Status.READY);
            require(session.canonicalRange().isEmpty(), "Volume does not advertise a dense canonical range");
            sessionAnchors(session, before);
            long classified = initial.classifications, validated = initial.validations;
            var graph2 = new Revision(40, 2);
            var world2 = new Revision(1, 2);
            var request2 = new Revision(2, 2);
            var change = new Change(source, graph, graph2, request2, world2, 4_000_000, 1 << 20);
            var replaced = new Change(new Revision(30, 2), graph, graph2, request2, world2, 4_000_000, 1 << 20);
            var restart = session.repair(replaced, ids, blocked::validate);
            require(restart.status() == Status.UNSUPPORTED
                && restart.disposition() == NavigationSession.Disposition.RESTART_REQUIRED
                && !restart.committed() && restart.session().equals(before), "new tree requires restart");
            var stale = new Change(source, graph2, new Revision(40, 3), request2, world2, 4_000_000, 1 << 20);
            var rejected = new Host();
            var old = session.repair(stale, 2, ids, rejected::validate);
            require(old.status() == Status.STALE && !old.committed() && old.session().equals(before),
                "wrong base graph rejected");
            var budget = session.repair(change, new long[]{0, 1, 2, 3}, blocked::validate);
            require(budget.status() == Status.MEMORY_LIMIT && !budget.committed() && budget.session().equals(before)
                && blocked.validations == 0, "transfer quota preserves session");
            var emptyGrant = new Change(source, graph, graph2, request2, world2, 0, 1 << 20);
            var limited = session.repair(emptyGrant, 2, ids, rejected::validate);
            require(limited.status() == Status.WORK_LIMIT && !limited.committed() && limited.session().equals(before),
                "short grant leaves the whole episode unchanged");
            var missing = session.repair(change, -1, ids, rejected::validate);
            require(missing.status() != Status.READY && !missing.committed() && missing.session().equals(before),
                "missing canonical ID leaves the whole episode unchanged");
            boolean fixed = strategy == IncrementalStrategy.LPA_STAR;
            if (fixed) {
                var immobile = session.repair(change, 2, ids, rejected::validate);
                require(immobile.status() == Status.UNSUPPORTED && !immobile.committed()
                    && immobile.disposition() == NavigationSession.Disposition.RESTART_REQUIRED
                    && immobile.session().equals(before), "fixed strategy rejects a moved departure");
            }
            long rejectedValidations = rejected.validations;

            var host = new ExecutionDriver(request.body(), request.world(), request.start());
            require(session.admit(EXECUTION, 4_000_000).committed(), "admit incremental Volume");
            var begin = session.propose(host.current, STEP).command().orElseThrow();
            session.acknowledge(host.apply(begin, null));
            var proposal = session.propose(host.current, STEP);
            var command = proposal.command().orElseThrow();
            var samples = session.samplePending(command.sequence(), host.current.source(), SAMPLE_WORK);
            require(samples.status() == Status.READY && samples.work() > 0, "sample pending Volume advance");
            var applied = host.apply(command, samples.references().orElseThrow());
            var repair = session.repair(change, fixed ? 0 : 2, ids, blocked::validate);
            require(repair.status() == Status.READY && repair.committed()
                && repair.session().episode() == before.episode() + 1
                && repair.session().graph().equals(graph2) && repair.session().request().equals(request2)
                && repair.session().snapshotWorld().equals(world2)
                && repair.session().liveWorld().equals(request.world()), "adopt only the planning snapshot");
            live.solid = true;
            require(session.publishWorld(world2) == Status.READY, "publish the observed Volume world");
            finish(session, Status.NO_PATH);
            require(blocked.validations > 0 && session.phase(0).isEmpty(), "blocked Volume route");
            host.revise();
            var pending = session.propose(host.current, STEP);
            require(pending.command().isEmpty() && pending.report().pendingSequence() == command.sequence()
                && pending.report().work() == proposal.report().work(), "repair preserves pending Volume effect");
            var unknown = new Receipt(command.execution(), command.sequence(), Disposition.UNKNOWN,
                Issue.NONE, Status.READY, Optional.empty());
            require(session.acknowledge(unknown).authority() == Authority.UNKNOWN, "effect remains uncertain");
            try {
                session.close();
                throw new AssertionError("Closed with an unresolved Volume receipt");
            } catch (PlanningException error) {
                require(error.report().status() == Status.AUTHORITY_UNRESOLVED, "authority retains Volume plan");
            }
            require(session.requestInterruption().interruptionRequested()
                && session.acknowledge(applied).authority() == Authority.OWNED, "settle the old physical receipt");
            var stop = session.propose(host.current, STEP).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT, "Volume stop under revised world");
            var stopped = session.acknowledge(host.apply(stop, null));
            require(stopped.phase() == MovementExecution.Phase.INTERRUPTED && stopped.authority() == Authority.FREE
                && host.current.state().velocity().equals(ZERO) && host.effects == 3, "observed Volume stop");

            var world3 = new Revision(1, 3);
            var graph3 = new Revision(40, 3);
            live.solid = false;
            require(session.publishWorld(world3) == Status.READY
                && session.repair(new Change(source, graph2, graph3, new Revision(2, 3), world3,
                    4_000_000, 1 << 20), ids, reopened::validate).committed(), "reopen on the original tree");
            var restored = finish(session, Status.READY);
            require(restored.graph().equals(graph3) && reopened.validations > 0
                && initial.classifications == classified && initial.validations == validated
                && rejected.validations == rejectedValidations,
                "repair retains canonical tree and retires original and refused callbacks");
            host.revise();
            if (fixed) {
                sessionAnchors(session, restored);
            } else {
                combinedDeparture(session, host, restored, strategy == IncrementalStrategy.D_STAR_LITE);
            }
            mobile(session, strategy, host, restored);
        }
        System.out.println("PASS Java Volume " + strategy + " repair, pending receipt and canonical departure");
    }

    private static NavigationSession openResolved(VolumePlanner.SessionInput input, IncrementalStrategy strategy,
                                                  VolumeHost snapshot, MovementValidator live) {
        var request = input.volume();
        var limits = request.limits();
        var execution = limits.preparation();
        var motion = request.moves().getFirst();
        try (var profile = NavigationProfile.profile().routing(request.settings().strategy())
            .execution(request.settings().execution())
            .limits(new NavigationProfile.Limits(limits.searchStates(), limits.queueEntries(), limits.searchBytes(),
                limits.pathBytes(), execution.checkBytes(), execution.sequencePhases(), execution.sequenceScratchBytes(),
                execution.sequenceBytes(), execution.samplingBytes()))
            .movements(List.of(new NamedMove("volume", motion.movement(),
                OptionalDouble.of(motion.maximumControlAcceleration()))), List.of("volume"))
            .repair(new RepairSettings(new Revision(12, 2), strategy, input.searchScratchBytes(), input.changedStates()))
            .resolve(new Revision(12, 1), new Revision(11, 1), new SetupLimits(4096, 4096, 1, 32, 8192, 8192))) {
            return new VolumeNavigation().agent(request.body()).usingProfile(profile)
                .in(new VolumeNavigation.World(request.world(), request.domain(), request.gravity()))
                .from(request.start()).goal(request.goal()).variants(request.variants())
                .openSession(request.request(), new SessionRevisions(input.source(), input.graph()), snapshot, live,
                    new AttemptLimits(execution.work(), execution.inputBytes(), limits.volumeTemporaryBytes(),
                        limits.volumeRetainedBytes(), limits.volumeCells(), limits.sourceBytes(),
                        limits.sourceScratchBytes(), limits.proposalsPerState()));
        }
    }

    private static void combinedDeparture(NavigationSession session, ExecutionDriver host,
                                          NavigationSession.Report restored, boolean wrong) {
        require(session.phase(0).orElseThrow().initial().equals(CENTER)
            && session.phase(restored.plan().phases() - 1).orElseThrow().terminal().equals(GOAL),
            "ordinary reopening preserves the combined physical departure");
        require(session.admit(new Revision(5, 2), 4_000_000).committed(), "admit combined plan");
        if (wrong) {
            var refused = session.propose(host.current, STEP);
            require(refused.command().isEmpty() && refused.report().authority() == Authority.FREE,
                "wrong physical state cannot engage combined plan");
            return;
        }
        // The host independently observes the released body at the canonical point.
        var old = host.current;
        host.current = new Observation(old.body(), old.source(), old.version() + 1, old.time(), CENTER, old.owner());
        var begin = session.propose(host.current, STEP).command().orElseThrow();
        require(begin.kind() == CommandKind.BEGIN && begin.before().state().equals(CENTER),
            "exact observation starts the combined plan");
        session.acknowledge(host.apply(begin, null));
        session.requestInterruption();
        var stop = session.propose(host.current, STEP).command().orElseThrow();
        var interrupted = session.acknowledge(host.apply(stop, null));
        require(interrupted.phase() == MovementExecution.Phase.INTERRUPTED && interrupted.authority() == Authority.FREE,
            "combined plan releases on its own receipt");
    }

    private static void mobile(NavigationSession session, IncrementalStrategy strategy, ExecutionDriver host,
                               NavigationSession.Report settled) {
        long[] shortOutput = {-1};
        var required = session.copyPath(shortOutput, 1 << 20);
        require(required.status() == Status.MEMORY_LIMIT && required.states() == 2 && shortOutput[0] == -1,
            "short path output is unchanged");
        long[] ids = {-1, -1, -1};
        require(session.copyPath(ids, 0).status() == Status.MEMORY_LIMIT && ids[0] == -1,
            "path byte cap leaves output untouched");
        var path = session.copyPath(ids, 1 << 20);
        boolean fixed = strategy == IncrementalStrategy.LPA_STAR;
        require(path.status() == Status.READY && path.states() == 2 && ids[0] == (fixed ? 0 : 2)
            && ids[1] == 1 && ids[2] == -1
            && path.source().equals(settled.source()) && path.graph().equals(settled.graph())
            && path.request().equals(settled.request()), "canonical path IDs and provenance");
        var next = new Revision(2, 4);
        var stale = new Departure(path.source(), new Revision(40, 2), path.request(), next, 2, 4_000_000);
        require(session.reanchor(stale).status() == Status.STALE, "stale departure provenance");
        var departure = new Departure(path.source(), path.graph(), path.request(), next, fixed ? 2 : 0, 4_000_000);
        if (fixed) {
            var refusal = session.reanchor(departure);
            require(refusal.status() == Status.UNSUPPORTED && !refusal.committed()
                && refusal.disposition() == NavigationSession.Disposition.RESTART_REQUIRED,
                "fixed strategy requires restart");
            return;
        }
        var missing = session.reanchor(new Departure(path.source(), path.graph(), path.request(), next,
            -1, 4_000_000));
        require(missing.status() != Status.READY && !missing.committed(), "missing canonical state rejected");
        var limited = session.reanchor(new Departure(path.source(), path.graph(), path.request(), next, 0, 0));
        require(limited.status() == Status.WORK_LIMIT && !limited.committed(), "mobile grant required");
        var moved = session.reanchor(departure);
        require(moved.status() == Status.READY && moved.committed() && moved.work() > 0
            && moved.session().graph().equals(settled.graph()), "reanchor uses same graph and new grant");
        var prepared = finish(session, Status.READY);
        require(session.copyPath(ids, 1 << 20).status() == Status.READY && ids[0] == 0,
            "new path starts at the requested canonical ID");
        require(session.phase(0).orElseThrow().initial().equals(START)
            && session.phase(prepared.plan().phases() - 1).orElseThrow().terminal().equals(GOAL),
            "reanchor preserves exact physical state");
        require(session.admit(new Revision(5, 3), 4_000_000).committed(), "admit repaired mobile route");
        var proposal = session.propose(host.current, STEP);
        require(proposal.command().isEmpty() && proposal.report().authority() == Authority.FREE
            && proposal.report().arrival().isEmpty(), "noncanonical observation cannot begin mobile route");
    }

    private static void resumeFromStop(VolumePlanner planner, boolean connector, boolean resolved) {
        var base = fixture(1024, 1 << 20, GOAL);
        var start = new State(START.position(), ZERO, START.support(), START.hostState());
        var request = new VolumeRequest(base.world(), base.request(), base.body(), base.domain(), base.gravity(),
            start, base.goal(), base.variants(), base.moves(), base.settings(), base.limits());
        var input = new VolumePlanner.SessionInput(request, new Revision(30, 1), new Revision(40, 1), 1 << 20, 3);
        var world = new Host();
        long work = 4_000_000;
        try (var session = resolved ? openResolved(input, IncrementalStrategy.D_STAR_LITE, world, world::validate)
            : planner.openSession(input, IncrementalStrategy.D_STAR_LITE, world, world::validate)) {
            var planned = finish(session, Status.READY);
            var shortOutput = new PathStep[1];
            var required = session.copyPathSteps(shortOutput, 1 << 20);
            require(required.status() == Status.MEMORY_LIMIT && required.states() == 2 && shortOutput[0] == null,
                "short path step output is unchanged");
            var steps = new PathStep[2];
            var path = session.copyPathSteps(steps, 1 << 20);
            require(path.status() == Status.READY && path.states() == 2
                && path.source().equals(planned.source()) && path.graph().equals(planned.graph())
                && path.request().equals(planned.request()) && steps[0].state() == 0 && steps[0].action().isEmpty()
                && steps[1].state() == 1 && steps[1].action().isPresent(), "complete path with action provenance");

            var host = new ExecutionDriver(request.body(), request.world(), start);
            require(session.admit(EXECUTION, work).committed(), "admit original route");
            var begin = session.propose(host.current, STEP).command().orElseThrow();
            session.acknowledge(host.apply(begin, null));
            if (connector) {
                advanceObserved(session, host);
            }
            session.requestInterruption();
            var stop = session.propose(host.current, STEP).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT, "issue physical stop");
            var applied = host.apply(stop, null);
            var stopped = host.current;
            require(stopped.state().equals(start) != connector, "stop at requested canonical or off-graph state");
            var next = new Revision(2, 2);
            var departure = new Departure(path.source(), path.graph(), path.request(), next, steps[0].state(), work);
            var noConnector = new StoppedDeparture(departure, stopped, OptionalLong.empty());
            var unknown = new Receipt(stop.execution(), stop.sequence(), Disposition.UNKNOWN,
                Issue.NONE, Status.READY, Optional.empty());
            require(session.acknowledge(unknown).authority() == Authority.UNKNOWN, "stop authority is uncertain");
            var busy = session.reanchorFromStop(noConnector);
            require(busy.status() == Status.REFUSED && !busy.committed()
                && busy.disposition() == NavigationSession.Disposition.BUSY, "uncertain stop retains authority");
            var confirmed = session.acknowledge(applied);
            require(confirmed.phase() == MovementExecution.Phase.INTERRUPTED && confirmed.authority() == Authority.FREE,
                "receipt confirms release");
            var stale = new Observation(stopped.body(), stopped.source(), stopped.version() - 1, stopped.time(),
                stopped.state(), stopped.owner());
            require(session.reanchorFromStop(new StoppedDeparture(departure, stale, OptionalLong.empty())).status()
                == Status.STALE, "older observation cannot confirm the stop");

            var action = connector ? steps[1].action() : OptionalLong.empty();
            if (connector) {
                var missing = session.reanchorFromStop(noConnector);
                require(missing.status() == Status.UNSUPPORTED && !missing.committed()
                    && missing.disposition() == NavigationSession.Disposition.RESTART_REQUIRED,
                    "off-graph stop requires a connector");
                var incompatible = session.reanchorFromStop(new StoppedDeparture(departure, stopped,
                    OptionalLong.of(-1)));
                require(incompatible.status() != Status.READY && !incompatible.committed(),
                    "unknown action cannot change the departure");
            }
            var emptyGrant = new Departure(path.source(), path.graph(), path.request(), next, steps[0].state(), 0);
            var limited = session.reanchorFromStop(new StoppedDeparture(emptyGrant, stopped, action));
            require(limited.status() == Status.WORK_LIMIT && !limited.committed(), "resumption requires explicit work");
            var moved = session.reanchorFromStop(new StoppedDeparture(departure, stopped, action));
            require(moved.status() == Status.READY && moved.committed() && moved.work() > 0
                && moved.session().graph().equals(path.graph()), "adopt same-graph resumption");
            var resumed = finish(session, Status.READY);
            var first = session.phase(0).orElseThrow();
            require(resumed.plan().phases() == (connector ? 2 : 1) && first.initial().equals(stopped.state())
                && first.terminal().equals(connector ? start : GOAL), "resumption exposes its exact physical prefix");
            observedResumption(session, host, resumed, work, connector);
        }
        System.out.println("PASS Java Volume observed stop with connector=" + connector);
    }

    private static MovementExecution.Report advanceObserved(NavigationSession session, ExecutionDriver host) {
        var command = session.propose(host.current, STEP).command().orElseThrow();
        if (command.kind() == CommandKind.TRANSITION) {
            require(near(host.current.state().position(), command.phase().initial().position())
                && near(host.current.state().velocity(), command.phase().initial().velocity()),
                "body observes resumption junction");
        }
        MovementExecution.References references = null;
        if (command.kind() == CommandKind.ADVANCE) {
            var sample = session.samplePending(command.sequence(), command.before().source(), SAMPLE_WORK);
            require(sample.status() == Status.READY && sample.work() > 0 && sample.work() <= SAMPLE_WORK,
                "bounded sampling through resumed authority");
            references = sample.references().orElseThrow();
        }
        return session.acknowledge(host.apply(command, references));
    }

    private static PlanSmoothing.Input sessionSmoothingInput(Revision sequence, long work) {
        return new PlanSmoothing.Input(sequence, new Revision(8, 1),
            new Revision(sequence.identity(), sequence.revision() + 1),
            List.of(0L), List.of(), true, work, 1024);
    }

    private static void smoothingAcrossRepair(VolumePlanner planner) {
        var base = fixture(1024, 1 << 20, GOAL);
        var start = new State(START.position(), ZERO, START.support(), START.hostState());
        var request = new VolumeRequest(base.world(), base.request(), base.body(), base.domain(), base.gravity(),
            start, base.goal(), base.variants(), base.moves(), base.settings(), base.limits());
        var input = new VolumePlanner.SessionInput(request, new Revision(30, 1), new Revision(40, 1), 1 << 20, 3);
        var settings = new PlanSmoothing.Settings(List.of(PlanSmoothing.Strategy.GREEDY_SHORTCUT,
            PlanSmoothing.Strategy.CATMULL_ROM), new PlanSmoothing.Limits(2, 1024, 64, 8, 1, 1, 1 << 18, 1 << 18),
            Optional.empty());
        var world = new Host();
        long work = 4_000_000;
        try (var session = planner.openSessionWithSmoothing(input, IncrementalStrategy.D_STAR_LITE, world, world::validate,
            settings)) {
            finish(session, Status.READY);
            var original = session.smoothingRevision().orElseThrow();
            require(session.smooth(original.episode(), sessionSmoothingInput(original.sequence(), work)).committed(),
                "publish initial lissage before transferring");
            var old = session.smoothingRevision().orElseThrow();
            var host = new ExecutionDriver(request.body(), request.world(), start);
            require(session.admit(EXECUTION, work).committed(), "admit the old proposal");
            require(advanceObserved(session, host).authority() == Authority.OWNED, "engage the old authority");
            var pending = session.propose(host.current, STEP);
            var advance = pending.command().orElseThrow();
            require(advance.kind() == CommandKind.ADVANCE, "physical advance remains pending during repair");
            var samples = session.samplePending(advance.sequence(), host.current.source(), SAMPLE_WORK);
            var applied = host.apply(advance, samples.references().orElseThrow());
            var pendingReport = session.execution().report();

            var world2 = new Revision(request.world().identity(), request.world().revision() + 1);
            var change = new Change(input.source(), input.graph(), new Revision(40, 2), old.sequence(),
                world2, work, 1 << 20);
            require(session.repair(change, new long[]{0, 1, 2}, world::validate).committed()
                && session.publishWorld(world2) == Status.READY, "repair under the old pending effect");
            var repaired = finish(session, Status.READY);
            var current = session.smoothingRevision().orElseThrow();
            require(current.sequence().equals(old.sequence()) && current.episode() != old.episode(),
                "a prepared revision can repeat across episodes");
            var requestSmoothing = sessionSmoothingInput(current.sequence(), work);
            var stale = session.smooth(old.episode(), requestSmoothing);
            require(stale.status() == Status.STALE && stale.work() == 0 && !stale.committed(),
                "old permissions are stale even for an equal sequence revision");
            var refused = session.smooth(current.episode(), sessionSmoothingInput(current.sequence(), 0));
            require(refused.status() == Status.WORK_LIMIT && !refused.committed()
                && session.report().equals(repaired), "empty smoothing grant preserves planning work");
            var result = session.smooth(current.episode(), requestSmoothing);
            require(result.committed() && result.completedPasses() == 2 && result.work() <= work
                && session.report().equals(repaired), "future proposal uses a separate grant");
            require(session.execution().report().equals(pendingReport), "smoothing leaves the old authority unchanged");
            var waiting = session.propose(host.current, STEP);
            require(waiting.command().isEmpty() && waiting.report().pendingSequence() == advance.sequence()
                && waiting.report().work() == pendingReport.work(),
                "smoothing leaves the old command and its work unchanged");

            require(session.acknowledge(applied).authority() == Authority.OWNED, "reconcile the exact old receipt");
            host.revise();
            require(session.requestInterruption().interruptionRequested(), "settle the old moving owner");
            var stopped = advanceObserved(session, host);
            require(stopped.phase() == MovementExecution.Phase.INTERRUPTED && stopped.authority() == Authority.FREE
                && !host.current.state().equals(start), "observe a stop outside the canonical start");
            var oldDeparture = session.smoothingRevision().orElseThrow();
            var steps = new PathStep[2];
            require(session.copyPathSteps(steps, 1 << 20).status() == Status.READY && steps[1].action().isPresent(),
                "read the existing connector action");
            var departure = new Departure(repaired.source(), repaired.graph(), repaired.request(),
                oldDeparture.sequence(), steps[0].state(), work);
            require(session.reanchorFromStop(new StoppedDeparture(departure, host.current, steps[1].action()))
                .committed(), "explicit new departure from the settled owner");
            var resumed = finish(session, Status.READY);
            var latest = session.smoothingRevision().orElseThrow();
            require(latest.sequence().equals(oldDeparture.sequence()) && latest.episode() != oldDeparture.episode(),
                "the new departure also changes the permission episode");
            var sequence = latest.sequence();
            var next = new PlanSmoothing.Input(sequence, new Revision(8, 1),
                new Revision(sequence.identity(), sequence.revision() + 1), List.of(0L), List.of(1L), true, work, 1024);
            require(session.smooth(oldDeparture.episode(), next).status() == Status.STALE
                && session.smooth(latest.episode(), next).committed(), "only current departure can publish");
            observedResumption(session, host, resumed, work, true);
        }
        System.out.println("PASS Java Volume smoothing preserves the old receipt through repair and resumption");
    }

    private static void observedResumption(NavigationSession session, ExecutionDriver host,
                                           NavigationSession.Report resumed, long work, boolean connector) {
        var admission = session.admit(new Revision(5, 2), work);
        require(admission.committed(), "explicit replacement authority");
        var active = admission.execution().orElseThrow();
        long tickLimit = (long) (resumed.plan().duration() / STEP) + resumed.plan().phases() + 1;
        for (long tick = 0; tick < tickLimit && active.phase() != MovementExecution.Phase.COMPLETED; ++tick) {
            active = advanceObserved(session, host);
        }
        var arrival = active.arrival().orElseThrow();
        require(active.phase() == MovementExecution.Phase.COMPLETED && active.authority() == Authority.FREE
            && arrival.equals(host.current) && arrival.owner().isEmpty()
            && near(arrival.state().position(), GOAL.position()) && near(arrival.state().velocity(), GOAL.velocity()),
            "resumption confirms the actual released arrival with connector=" + connector);
    }

    private static NavigationSession.Report finish(NavigationSession session, Status expected) {
        var report = session.report();
        for (int step = 0; step < 128 && report.plan().status() == Status.PLANNING; step++) {
            report = session.advance(32);
        }
        require(report.plan().status() == expected, "expected Volume session " + expected + " got " + report);
        return report;
    }

    private static void sessionAnchors(NavigationSession session, NavigationSession.Report report) {
        require(session.phase(0).orElseThrow().initial().equals(START)
            && session.phase(report.plan().phases() - 1).orElseThrow().terminal().equals(GOAL),
            "exact local anchors after repair");
    }

    private static void reject(VolumePlanner planner, VolumeRequest request, Host host,
                               Status status, Throwable cause) {
        try (var plan = planner.open(request, host)) {
            var report = finish(plan);
            require(cause == null && report.status() == status, "expected advance rejection " + status);
        } catch (PlanningException error) {
            require(error.report().status() == status && error.getCause() == cause,
                "expected rejection " + status + ", got " + error.report().status());
        }
    }

    private static Report finish(NavigationPlan plan) {
        var report = plan.report();
        for (int tick = 0; report.status() == Status.PLANNING && tick < 128; tick++) {
            report = plan.advance(32);
        }
        return report;
    }

    private static boolean intersects(Bounds bounds, double margin) {
        return bounds.minimum().x() <= 9 + margin && bounds.maximum().x() >= 7 - margin
            && bounds.minimum().y() <= 12 + margin && bounds.maximum().y() >= -margin
            && bounds.minimum().z() <= 12 + margin && bounds.maximum().z() >= -margin;
    }

    private static void require(boolean condition, String description) {
        if (!condition) {
            throw new AssertionError(description);
        }
    }

    static final class Host implements VolumeHost {
        private final Revision model;
        Host() {
            this(MODEL);
        }
        Host(Revision model) {
            this.model = model;
        }

        boolean solid;
        private boolean splitAway;
        private boolean unknown;
        private boolean overspend;
        private long classifications;
        private long validations;
        private Status classifyStatus = Status.READY;
        Status validateStatus = Status.READY;
        private RuntimeException classifyFailure;
        private RuntimeException validateFailure;
        private SmoothingPass trialPass;
        private SmoothingPass lastPass;
        private int physicalRefusals;

        long classifications() {
            return classifications;
        }

        long validations() {
            return validations;
        }

        @Override
        public Classification classify(Bounds bounds, long availableWork) {
            classifications++;
            require(bounds.minimum().x() >= 0 && bounds.maximum().x() <= 16, "local classification");
            if (classifyFailure != null) {
                throw classifyFailure;
            }
            if (classifyStatus != Status.READY) {
                return new Classification(classifyStatus, null, 1);
            }
            Region region;
            if (unknown) {
                region = Region.UNKNOWN;
            } else if (splitAway && bounds.minimum().z() < 15 && bounds.maximum().z() > 13
                && bounds.minimum().y() < 2 && bounds.minimum().x() < 9 && bounds.maximum().x() > 7) {
                region = Region.MIXED;
            } else if (!solid || !intersects(bounds, 0)) {
                region = Region.FREE;
            } else if (bounds.minimum().x() >= 7 && bounds.maximum().x() <= 9
                && bounds.maximum().y() <= 12 && bounds.maximum().z() <= 12) {
                region = Region.BLOCKED;
            } else {
                region = Region.MIXED;
            }
            return new Classification(Status.READY, region, overspend ? availableWork + 1 : 1);
        }

        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long availableWork) {
            validations++;
            require(body == 42 && phase.model().equals(model),
                    "validator gets actual body and model");
            require(phase.initial().support().isEmpty() && phase.terminal().support().isEmpty()
                && phase.initial().position().x() >= 0 && phase.terminal().position().x() <= 16,
                "validator sees free-space local states");
            if (trialPass != null && phase.duration() > 2) {
                require(trialPass.inspect().status() == Status.REENTRANT,
                    "a physical callback cannot enter the running trial");
                physicalRefusals++;
                return new Validation(Status.COLLISION, 1);
            }
            if (validateFailure != null) {
                throw validateFailure;
            }
            if (availableWork == 0) {
                return new Validation(Status.WORK_LIMIT, 0);
            }
            if (validateStatus != Status.READY) {
                return new Validation(validateStatus, 1);
            }
            return new Validation(solid && intersects(bounds, .1) ? Status.COLLISION : Status.READY, 1);
        }
    }
}
