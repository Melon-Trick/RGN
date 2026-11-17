// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.geometry.Rotation.Axis;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.navigation.context.NativeComposition;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationSourceComposition.Limits;
import rgn.navigation.context.NavigationSourceComposition.Port;
import rgn.navigation.context.NavigationSourceComposition.Transfer;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual composite capture -> per-body acquisition -> shared native search/physical sequence. */
public final class JniCompositionContract {
    private static final long BYTES = 1 << 20, WORK = 10000000, BODY = Long.MIN_VALUE + 42;
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0),
                              TRANSLATION = new Vec3(10, 5, 0);
    private static final String GROUND = "host.surface", VOLUME = "host.space",
                                LINK = "host.link\u0000é";
    private static final Revision WORLD = new Revision(7, 2), REQUEST = new Revision(17, 1),
                                  GROUND_MODEL = new Revision(400, 1),
                                  VOLUME_MODEL = new Revision(401, 1),
                                  LINK_MODEL = new Revision(402, 1);
    private static final NativeContext.Limits CAPTURE =
        new NativeContext.Limits(64, 16, 16, BYTES, BYTES, WORK, BYTES);
    private static final NativePlan.Limits PLAN = new NativePlan.Limits(WORK, BYTES, BYTES);
    private static final Limits LIMITS = new Limits(64, 64, 128, 4096, BYTES, BYTES);
    private static final PlacementRotation CARDINAL = new PlacementRotation(
        new Rotation.Cardinal(Axis.NEGATIVE_Z, Axis.POSITIVE_Y, Axis.POSITIVE_X), 1e-6, 1e-6);
    private static final State START = ground(1, 1), END = volume(2);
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
    private static State ground(double x, double z) {
        return new State(new Vec3(x, 0, z), VELOCITY, OptionalLong.of(1), 8);
    }
    private static State volume(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    private static class Provider implements GroundSampling.Provider {
        int acquisitions;
        long body;
        QueryContext borrowed;
        MemorySegment scratch;
        RuntimeException error;
        Runnable nested;
        Availability outcome = Availability.READY;
        boolean work, memory, allocate, missing, badType;
        @Override
        public GroundSampling.Acquisition acquire(long body, QueryContext context) {
            acquisitions++;
            this.body = body;
            borrowed = context;
            if (error != null)
                throw error;
            if (nested != null)
                nested.run();
            if (work) {
                context.consume(context.remainingWork() + 1);
                return null;
            }
            if (memory) {
                context.allocate(BYTES * 2, 8);
                return new GroundSampling.Acquisition(Availability.READY, Optional.empty());
            }
            if (allocate) {
                scratch = context.allocate(32, 8);
                scratch.set(ValueLayout.JAVA_LONG, 0, body);
            }
            if (outcome != Availability.READY)
                return new GroundSampling.Acquisition(outcome, Optional.empty());
            if (missing)
                return new GroundSampling.Acquisition(Availability.READY, Optional.empty());
            if (badType)
                return polluted();
            var sampler = new JniGroundContract.Sampler();
            sampler.revision = new Revision(body, 1);
            return new GroundSampling.Acquisition(Availability.READY, Optional.of(sampler));
        }
        @SuppressWarnings({"rawtypes", "unchecked"})
        private GroundSampling.Acquisition polluted() {
            return new GroundSampling.Acquisition(Availability.READY,
                                                  (Optional)Optional.of("not a GroundSampling"));
        }
    }
    private static class World implements MovementWorld {
        long body;
        int validates;
        RuntimeException error;
        @Override
        public Metadata metadata() {
            return new Metadata(WORLD, ZERO);
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
            validates++;
            if (error != null)
                throw error;
            require(candidate.body() == body && trajectory.body() == body,
                    "actual per-body model request");
            require(trajectory.sample(trajectory.duration() / 2).status() == Status.READY &&
                        trajectory.bounds(0, trajectory.duration()).status() == Status.READY,
                    "real physical trajectory");
            return new Check(MovementStatus.READY, MovementRefusal.NONE,
                             MovementCoverage.WHOLE_MOVEMENT, WORLD);
        }
    }
    private static MovementCatalogue.Entry entry(String key, Revision model,
                                                 EndpointSupport support, double maximumDistance) {
        var description = new MovementDescription(20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL,
                                                  Contact.ENDPOINT_SUPPORT, support,
                                                  OptionalDouble.empty(), false, Optional.empty());
        return new MovementCatalogue.Entry(
            key, new MovementCatalogue.Declared(model, description),
            new MovementCatalogue.Generation(maximumDistance, List.of(2.0)));
    }
    static NativeProfile profile(NativeProfile.Domains domains, List<String> keys) {
        return profile(domains, keys, Optional.empty());
    }
    static NativeProfile profile(NativeProfile.Domains domains, List<String> keys,
                                 Optional<NativeProfile.RepairSelection> repair) {
        return profile(domains, keys, repair, 100);
    }
    static NativeProfile profile(NativeProfile.Domains domains, List<String> keys,
                                 Optional<NativeProfile.RepairSelection> repair,
                                 double groundDistance) {
        try (var catalogue =
                 NativeCatalogue
                     .create(new Revision(90, 1),
                             List.of(entry(GROUND, GROUND_MODEL, EndpointSupport.REQUIRED,
                                           groundDistance),
                                     entry(VOLUME, VOLUME_MODEL, EndpointSupport.FORBIDDEN, 100),
                                     entry(LINK, LINK_MODEL, EndpointSupport.ANY, 1)),
                             new NativeCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var selection =
                 catalogue
                     .select(keys, List.of(),
                             new NativeSelection.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .selection()
                     .orElseThrow()) {
            var policy = new NativeProfile.Policy(true, true, true, true, true, true, true, true,
                                                  true, true, true, true);
            var settings = new NativeProfile.Settings(
                "rgn.astar", new NavigationRequest.Search(64, 128, BYTES),
                new Checks(BYTES, 1e-6, 1e-6), new Sequence(16, BYTES, BYTES),
                new Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.empty()), BYTES,
                Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
                Optional.empty(), Optional.empty(), domains);
            var result = NativeProfile.create(
                new NativeProfile.Input(settings, NativeProfile.Overrides.none(),
                                        new ProfileComposition.Revisions(new Revision(10, 1),
                                                                         new Revision(11, 1),
                                                                         new Revision(12, 1)),
                                        Optional.of(selection),
                                        Optional.of(new MovementRequest.Policy(true, true, true)),
                                        policy, Optional.of(policy), repair, Optional.empty()),
                new NativeProfile.SetupLimits(
                    WORK, BYTES, new NativeProfile.ConversionLimits(BYTES, 4096, 16, 16),
                    new ProfileComposition.CaptureLimits(4096, 16, 16, 16, 16, BYTES),
                    new ProfileComposition.StagingLimits(4096, 16, BYTES, 16),
                    new NativeProfile.ResolutionLimits(4096, 16, 4096, 16, BYTES, 16, BYTES)));
            require(result.report().status() == Status.READY, "profile " + result.report());
            return result.profile().orElseThrow();
        }
    }
    private static final class Inputs implements AutoCloseable {
        final NativeGroundMesh ground = JniGroundContract.imported();
        final NativeVolume volume;
        Inputs() { this(sparseVolume()); }
        Inputs(NativeVolume volume) { this.volume = volume; }
        private static NativeVolume sparseVolume() {
            return NativeVolume
                .build(WORLD,
                       new VolumeRequest.Domain(
                           ZERO, new Bounds(new Vec3(-4, -4, -4), new Vec3(4, 4, 4)), 2),
                       (bounds, available)
                           -> new Classification(Status.READY, Region.FREE, 0),
                       new NativeVolume.Limits(WORK, BYTES, BYTES, 1000, BYTES))
                .volume()
                .orElseThrow();
        }
        final NativeRegistries registries =
            NativeRegistries.integrated(BYTES).registries().orElseThrow();
        NativeComposition.Input input(Provider provider, PlacementRotation rotation,
                                      List<Port> ports, List<Transfer> transfers, Domain initial,
                                      Domain terminal, Limits limits,
                                      NativeComposition.ProviderLimits controls) {
            return new NativeComposition.Input(
                Optional.of(new NativeComposition.Ground(ground,
                                                         new GroundSource(100, 1, 64, BYTES),
                                                         provider, controls, List.of(GROUND))),
                Optional.of(new NativeComposition.Volume(
                    volume, List.of(new Variant(VELOCITY, 8)), new VolumeSource(BYTES, BYTES, 1000),
                    TRANSLATION, Optional.of(rotation), List.of(VOLUME))),
                ports, transfers, initial, terminal, limits);
        }
        NativeComposition.Input input(Provider provider) {
            return input(provider, CARDINAL, ports(), List.of(new Transfer(0, 1, LINK, 2)),
                         Domain.GROUND, Domain.VOLUME, LIMITS,
                         new NativeComposition.ProviderLimits(BYTES, BYTES));
        }
        NativeContext.Build capture(NativeComposition.Input input, NativeContext.Limits limits) {
            return NativeContext.composition(input, registries, limits);
        }
        @Override
        public void close() {
            ground.close();
            volume.close();
            registries.close();
        }
    }
    private static List<Port> ports() {
        return List.of(new Port(Domain.GROUND, ground(3, 3)), new Port(Domain.VOLUME, volume(0)));
    }
    private static NativeContext captured(Inputs inputs, NativeComposition.Input input) {
        var built = inputs.capture(input, CAPTURE);
        require(built.report().status() == Status.READY, "capture " + built.report());
        return built.context().orElseThrow();
    }
    private static NativePlan.Build open(NativeContext context, NativeProfile profile, long body,
                                         boolean reverse, boolean volumeOnly, World world,
                                         NativePlan.Limits limits) {
        world.body = body;
        try (var request = context.agent(body, BYTES).request().orElseThrow()) {
            request.usingProfile(profile)
                .in(world)
                .from(volumeOnly ? volume(0)
                      : reverse  ? END
                                 : START)
                .goal(reverse ? START : END);
            return request.open(REQUEST, limits);
        }
    }
    private static NativePlan ready(NativePlan.Build value) {
        require(value.report().status() == Status.READY, "open " + value.report());
        return value.plan().orElseThrow();
    }
    private static NativePlan.Report finish(NativePlan plan) {
        var result = plan.advance(1000);
        require(result.status() == Status.READY, "finish " + result);
        return result;
    }
    private static NativePlan.Report refusal(NativePlan.Build built) {
        if (built.plan().isPresent()) {
            try (var plan = built.plan().orElseThrow()) {
                return plan.advance(1000);
            }
        }
        return built.report();
    }
    static void verifyExternalVolume(NativeVolume volume) {
        try (var inputs = new Inputs(volume.share(BYTES).volume().orElseThrow());
             var profile =
                 profile(NativeProfile.Domains.GROUND_AND_VOLUME, List.of(GROUND, VOLUME, LINK));
             var context = captured(inputs, inputs.input(new Provider()))) {
            inputs.close();
            volume.close();
            try (var plan = ready(open(context, profile, BODY, false, false, new World(), PLAN))) {
                finish(plan);
                var sequence = plan.sequence().orElseThrow();
                require(sequence.phases() >= 3 && sequence.initial().equals(START) &&
                            sequence.terminal().position().subtract(new Vec3(10, 5, -2)).length() <
                                1e-6,
                        "external Volume in true Ground/transfer/Volume physical sequence"
                            + ": " + sequence);
                for (long i = 0; i < sequence.phases(); ++i) {
                    var expected = i == 0 ? GROUND_MODEL : i == 1 ? LINK_MODEL : VOLUME_MODEL;
                    require(
                        plan.phase(i).orElseThrow().candidate().phase().model().equals(expected),
                        "external partition keeps the declared physical role of each phase");
                }
            }
        }
    }
    private static void composition() {
        for (var rotation :
             List.of(CARDINAL, new PlacementRotation(new Rotation.Quaternion(1, new Vec3(0, 1, 0)),
                                                     1e-6, 1e-6))) {
            try (var inputs = new Inputs();
                 var profile = profile(NativeProfile.Domains.GROUND_AND_VOLUME,
                                       List.of(GROUND, VOLUME, LINK))) {
                var provider = new Provider();
                var input =
                    inputs.input(provider, rotation, ports(), List.of(new Transfer(0, 1, LINK, 2)),
                                 Domain.GROUND, Domain.VOLUME, LIMITS,
                                 new NativeComposition.ProviderLimits(BYTES, BYTES));
                try (var context = captured(inputs, input)) {
                    require(provider.acquisitions == 0, "no provider query at capture");
                    var world = new World();
                    try (var plan =
                             ready(open(context, profile, BODY, false, false, world, PLAN))) {
                        require(provider.acquisitions == 1 && provider.body == BODY &&
                                    plan.composition().orElseThrow().transfers() == 1,
                                "real body acquisition/join");
                        finish(plan);
                        var sequence = plan.sequence().orElseThrow();
                        require(sequence.phases() == 3 && sequence.initial().equals(START) &&
                                    sequence.terminal()
                                            .position()
                                            .subtract(new Vec3(10, 5, -2))
                                            .length() < 1e-6,
                                "three physical domains/transfer phases");
                        require(plan.phase(0).orElseThrow().candidate().phase().model().equals(
                                    GROUND_MODEL) &&
                                    plan.phase(1).orElseThrow().candidate().phase().model().equals(
                                        LINK_MODEL) &&
                                    plan.phase(2).orElseThrow().candidate().phase().model().equals(
                                        VOLUME_MODEL) &&
                                    world.validates > 0,
                                "real selected models");
                    }
                }
            }
        }
        try (var inputs = new Inputs();
             var profile =
                 profile(NativeProfile.Domains.GROUND_AND_VOLUME, List.of(GROUND, VOLUME, LINK))) {
            var provider = new Provider();
            var input = inputs.input(
                provider, CARDINAL, ports(), List.of(new Transfer(1, 0, LINK, 2)), Domain.VOLUME,
                Domain.GROUND, LIMITS, new NativeComposition.ProviderLimits(BYTES, BYTES));
            try (var context = captured(inputs, input);
                 var plan = ready(open(context, profile, BODY, true, false, new World(), PLAN))) {
                finish(plan);
                require(plan.sequence().orElseThrow().terminal().equals(START),
                        "reverse physical transfer");
            }
        }
    }
    private static void contracts() {
        try (var inputs = new Inputs();
             var profile =
                 profile(NativeProfile.Domains.GROUND_AND_VOLUME, List.of(GROUND, VOLUME, LINK))) {
            var provider = new Provider();
            for (var transfer : List.of(new Transfer(-1, 1, LINK, 2), new Transfer(0, 9, LINK, 2),
                                        new Transfer(0, 0, LINK, 2))) {
                var input = inputs.input(provider, CARDINAL, ports(), List.of(transfer),
                                         Domain.GROUND, Domain.VOLUME, LIMITS,
                                         new NativeComposition.ProviderLimits(BYTES, BYTES));
                require(inputs.capture(input, CAPTURE).context().isEmpty(),
                        "invalid port indices/domain");
            }
            var wrong = inputs.input(
                provider, CARDINAL, ports(), List.of(new Transfer(0, 1, LINK, 3)), Domain.GROUND,
                Domain.VOLUME, LIMITS, new NativeComposition.ProviderLimits(BYTES, BYTES));
            try (var context = captured(inputs, wrong)) {
                require(refusal(open(context, profile, BODY, false, false, new World(), PLAN))
                                .status() != Status.READY,
                        "duration not granted");
            }
            var unknown = inputs.input(provider, CARDINAL, ports(),
                                       List.of(new Transfer(0, 1, "host.unknown", 2)),
                                       Domain.GROUND, Domain.VOLUME, LIMITS,
                                       new NativeComposition.ProviderLimits(BYTES, BYTES));
            try (var context = captured(inputs, unknown)) {
                require(refusal(open(context, profile, BODY, false, false, new World(), PLAN))
                                .status() != Status.READY,
                        "unknown role key");
            }
            try (var restricted =
                     profile(NativeProfile.Domains.GROUND_AND_VOLUME, List.of(GROUND, VOLUME));
                 var context = captured(inputs, inputs.input(provider))) {
                require(refusal(open(context, restricted, BODY, false, false, new World(), PLAN))
                                .status() != Status.READY,
                        "catalogue availability never activates an unselected movement");
            }
            var bomb = new AbstractList<Port>() {
                @Override
                public int size() {
                    return 1000;
                }
                @Override
                public Port get(int i) {
                    throw new AssertionError("cap first");
                }
            };
            var oversized =
                inputs.input(provider, CARDINAL, bomb, List.of(), Domain.GROUND, Domain.VOLUME,
                             LIMITS, new NativeComposition.ProviderLimits(BYTES, BYTES));
            require(inputs.capture(oversized, CAPTURE).report().status() == Status.MEMORY_LIMIT,
                    "ports preflight");
            var badFrame = inputs.input(
                provider, new PlacementRotation(new Rotation.Quaternion(0, ZERO), 1e-6, 1e-6),
                ports(), List.of(new Transfer(0, 1, LINK, 2)), Domain.GROUND, Domain.VOLUME, LIMITS,
                new NativeComposition.ProviderLimits(BYTES, BYTES));
            require(inputs.capture(badFrame, CAPTURE).report().status() == Status.INVALID,
                    "invalid rotation refused natively");
        }
    }
    private static void ownership() throws Exception {
        var inputs = new Inputs();
        var provider = new Provider();
        provider.allocate = true;
        var mutablePorts = new ArrayList<>(ports());
        var mutableTransfers = new ArrayList<>(List.of(new Transfer(0, 1, LINK, 2)));
        var input =
            inputs.input(provider, CARDINAL, mutablePorts, mutableTransfers, Domain.GROUND,
                         Domain.VOLUME, LIMITS, new NativeComposition.ProviderLimits(BYTES, BYTES));
        var context = captured(inputs, input);
        inputs.close();
        mutablePorts.clear();
        mutableTransfers.clear();
        var shared = context.share(BYTES).context().orElseThrow();
        context.close();
        var profile =
            profile(NativeProfile.Domains.GROUND_AND_VOLUME, List.of(GROUND, VOLUME, LINK));
        var opened = open(shared, profile, BODY, false, false, new World(), PLAN);
        shared.close();
        profile.close();
        try (var plan = ready(opened)) {
            finish(plan);
            expect(IllegalStateException.class, () -> provider.borrowed.remainingWork());
            expect(IllegalStateException.class,
                   () -> provider.scratch.get(ValueLayout.JAVA_LONG, 0));
            AtomicReference<Throwable> failure = new AtomicReference<>();
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    plan.composition();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.join();
            require(failure.get() instanceof WrongThreadException, "wrong thread");
        }
        AtomicReference<Throwable> failure = new AtomicReference<>();
        var virtual = Thread.ofVirtual().start(() -> {
            try (var source = new Inputs();
                 var config = profile(NativeProfile.Domains.GROUND_AND_VOLUME,
                                      List.of(GROUND, VOLUME, LINK));
                 var captured = captured(source, source.input(new Provider()))) {
                Thread.sleep(1);
                try (var plan =
                         ready(open(captured, config, BODY, false, false, new World(), PLAN))) {
                    finish(plan);
                }
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        virtual.join();
        require(failure.get() == null, "virtual composite owner " + failure.get());
    }
    private static void resources() {
        try (var inputs = new Inputs()) {
            var provider = new Provider();
            var input = inputs.input(provider);
            var captured = inputs.capture(input, CAPTURE);
            var facts = captured.report();
            try (var context = captured.context().orElseThrow()) {
                var exact = new NativeContext.Limits(
                    facts.statistics().choices(), 0, 1, facts.statistics().peakBytes(),
                    facts.conversionPeakBytes(), facts.work(), facts.handleBytes());
                try (var same = inputs.capture(input, exact).context().orElseThrow()) {
                    require(same.callbackControlBytes() ==
                                NativeComposition.controls().providerBytes(),
                            "actual shared provider control");
                }
                for (var cap : List.of(
                         new NativeContext.Limits(64, 16, 16, BYTES, BYTES, facts.work() - 1,
                                                  BYTES),
                         new NativeContext.Limits(64, 16, 16, facts.statistics().peakBytes() - 1,
                                                  BYTES, WORK, BYTES),
                         new NativeContext.Limits(64, 16, 16, BYTES,
                                                  facts.conversionPeakBytes() - 1, WORK, BYTES),
                         new NativeContext.Limits(64, 16, 16, BYTES, BYTES, WORK,
                                                  facts.handleBytes() - 1)))
                    require(inputs.capture(input, cap).context().isEmpty(), "reduced setup cap");
            }
            try (var profile = profile(NativeProfile.Domains.GROUND_AND_VOLUME,
                                       List.of(GROUND, VOLUME, LINK))) {
                long retained, scratch;
                try (var context = captured(inputs, inputs.input(new Provider()));
                     var plan =
                         ready(open(context, profile, BODY, false, false, new World(), PLAN))) {
                    var stats = plan.composition().orElseThrow();
                    retained = stats.peakRetainedBytes();
                    scratch = stats.peakScratchBytes();
                    finish(plan);
                }
                for (int delta : new int[] {0, 1, 2}) {
                    var bounds = new Limits(2, 1, 3, 4096, retained - (delta == 1 ? 1 : 0),
                                            scratch - (delta == 2 ? 1 : 0));
                    var measured = inputs.input(new Provider(), CARDINAL, ports(),
                                                List.of(new Transfer(0, 1, LINK, 2)), Domain.GROUND,
                                                Domain.VOLUME, bounds,
                                                new NativeComposition.ProviderLimits(BYTES, BYTES));
                    try (var context = captured(inputs, measured)) {
                        var opening = open(context, profile, BODY, false, false, new World(), PLAN);
                        if (delta == 0) {
                            try (var plan = ready(opening)) {
                                finish(plan);
                            }
                        } else {
                            var refused = refusal(opening);
                            require(refused.status() == Status.MEMORY_LIMIT,
                                    "reduced composition retained/scratch " + delta + ": " +
                                        refused);
                        }
                    }
                }
                var many = new ArrayList<Transfer>();
                for (int i = 0; i < 30; ++i)
                    many.add(new Transfer(0, 1, LINK, 2));
                var grown = inputs.input(new Provider(), CARDINAL, ports(), many, Domain.GROUND,
                                         Domain.VOLUME, LIMITS,
                                         new NativeComposition.ProviderLimits(BYTES, BYTES));
                try (var context = captured(inputs, grown);
                     var plan =
                         ready(open(context, profile, BODY, false, false, new World(), PLAN))) {
                    finish(plan);
                    require(plan.composition().orElseThrow().transfers() == 30,
                            "all UTF8 role buffers survive outer table growth");
                }
            }
            var controls = NativeComposition.controls();
            var cap = inputs.input(
                provider, CARDINAL, ports(), List.of(new Transfer(0, 1, LINK, 2)), Domain.GROUND,
                Domain.VOLUME, LIMITS,
                new NativeComposition.ProviderLimits(controls.providerBytes() - 1, BYTES));
            require(inputs.capture(cap, CAPTURE).report().status() == Status.MEMORY_LIMIT &&
                        provider.acquisitions == 0,
                    "provider control preflight");
            var samplerCap =
                inputs.input(provider, CARDINAL, ports(), List.of(new Transfer(0, 1, LINK, 2)),
                             Domain.GROUND, Domain.VOLUME, LIMITS,
                             new NativeComposition.ProviderLimits(controls.providerBytes(),
                                                                  controls.samplerBytes() - 1));
            try (var context = captured(inputs, samplerCap);
                 var profile = profile(NativeProfile.Domains.GROUND_AND_VOLUME,
                                       List.of(GROUND, VOLUME, LINK))) {
                require(refusal(open(context, profile, BODY, false, false, new World(), PLAN))
                                    .status() == Status.MEMORY_LIMIT &&
                            provider.acquisitions == 0,
                        "sampler control before acquisition");
            }
            for (boolean memory : List.of(false, true)) {
                var limited = new Provider();
                limited.work = !memory;
                limited.memory = memory;
                try (var context = captured(inputs, inputs.input(limited));
                     var profile = profile(NativeProfile.Domains.GROUND_AND_VOLUME,
                                           List.of(GROUND, VOLUME, LINK))) {
                    var refused =
                        refusal(open(context, profile, BODY, false, false, new World(), PLAN));
                    require(refused.status() ==
                                    (memory ? Status.MEMORY_LIMIT : Status.WORK_LIMIT) &&
                                refused.failure().isEmpty(),
                            "provider work/scratch refusal");
                    expect(IllegalStateException.class, limited.borrowed::remainingWork);
                }
            }
        }
    }
    private static void consumers() {
        try (var inputs = new Inputs();
             var profile =
                 profile(NativeProfile.Domains.GROUND_AND_VOLUME, List.of(GROUND, VOLUME, LINK))) {
            var provider = new Provider();
            try (var context = captured(inputs, inputs.input(provider))) {
                for (long body : new long[] {BODY, BODY + 1}) {
                    try (var plan =
                             ready(open(context, profile, body, false, false, new World(), PLAN))) {
                        finish(plan);
                        require(provider.body == body, "body-specific acquired sampler");
                    }
                }
                require(provider.acquisitions == 2, "one acquisition per opening");
            }
            var hostMemoryFailure = new OutOfMemoryError("explicit host memory failure");
            var hostMemory = new Provider() {
                @Override
                public GroundSampling.Acquisition acquire(long body, QueryContext context) {
                    throw hostMemoryFailure;
                }
            };
            try (var context = captured(inputs, inputs.input(hostMemory))) {
                var result = refusal(open(context, profile, BODY, false, false, new World(), PLAN));
                require(result.status() == Status.CALLBACK_FAILURE &&
                            result.failure().orElseThrow() == hostMemoryFailure,
                        "real host OOME is not absorbed as a native quota refusal");
            }
            var reentrant = new Provider();
            reentrant.nested = inputs.ground::inspect;
            try (var context = captured(inputs, inputs.input(reentrant))) {
                var failed = refusal(open(context, profile, BODY, false, false, new World(), PLAN));
                require(failed.status() == Status.CALLBACK_FAILURE &&
                            failed.failure().orElseThrow() instanceof IllegalStateException,
                        "provider acquisition rejects owner reentry");
                reentrant.nested = null;
                try (var plan =
                         ready(open(context, profile, BODY, false, false, new World(), PLAN))) {
                    finish(plan);
                }
            }
            for (int kind = 0; kind < 4; ++kind) {
                var refusing = new Provider();
                if (kind == 0)
                    refusing.error = new IllegalArgumentException("original acquisition failure");
                if (kind == 1)
                    refusing.outcome = Availability.MISSING_DATA;
                if (kind == 2)
                    refusing.missing = true;
                if (kind == 3)
                    refusing.badType = true;
                try (var context = captured(inputs, inputs.input(refusing))) {
                    var failure =
                        refusal(open(context, profile, BODY, false, false, new World(), PLAN));
                    require(failure.status() == (kind == 1   ? Status.MISSING_DATA
                                                 : kind == 2 ? Status.INVALID
                                                             : Status.CALLBACK_FAILURE),
                            "provider refusal " + kind + ": " + failure);
                    if (kind == 0)
                        require(failure.failure().orElseThrow() == refusing.error,
                                "first host cause");
                    if (kind == 3)
                        require(failure.failure().orElseThrow() instanceof ClassCastException,
                                "erased sampler type checked");
                }
            }
        }
        try (var inputs = new Inputs();
             var profile = profile(NativeProfile.Domains.VOLUME, List.of(VOLUME))) {
            var provider = new Provider();
            provider.error = new IllegalArgumentException("must not acquire unused Ground");
            var input = inputs.input(
                provider, CARDINAL, ports(), List.of(new Transfer(0, 1, LINK, 2)), Domain.VOLUME,
                Domain.VOLUME, LIMITS, new NativeComposition.ProviderLimits(BYTES, 0));
            try (var context = captured(inputs, input);
                 var plan = ready(open(context, profile, BODY, false, true, new World(), PLAN))) {
                finish(plan);
                require(provider.acquisitions == 0, "disabled Ground never acquired");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown composition category");
        }
        System.out.println("JNI composition " + category + ": passed");
    }
}
