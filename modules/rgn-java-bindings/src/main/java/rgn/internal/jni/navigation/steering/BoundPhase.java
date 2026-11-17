// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.steering;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.function.Supplier;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.BoundSteeringRegistry;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.movement.MovementDescription;
import rgn.movement.MovementRefusal;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Revision;
import rgn.support.Status;

/** Public phase policy over the existing native slot/configuration/grant and scoped host. */
public final class BoundPhase implements SteeringPhase {
    private final NativeSteeringExecution peer;
    private final PhaseWorld world;
    private final BoundExecution execution;
    private final Steering.Limits local;
    private final ProfileLimits profile;
    private final long modelBytes;

    private BoundPhase(NativeSteeringExecution peer, PhaseWorld world, Steering.Limits local,
                       ProfileLimits profile, long modelBytes) {
        this.peer = peer;
        this.world = world;
        this.local = local;
        this.profile = profile;
        this.modelBytes = modelBytes;
        execution = BoundExecution.view(peer);
    }
    /** Profile factories adopt the already captured native configuration, not an inspected clone. */
    public static BoundPhase adoptProfile(NativeSteeringExecution peer, PhaseWorld world,
                                          ProfileLimits limits) {
        Objects.requireNonNull(peer).checkOpen();
        Objects.requireNonNull(limits);
        return new BoundPhase(peer, Objects.requireNonNull(world), null, limits, 0);
    }
    private static <T> T call(Supplier<T> operation) {
        if (NativeRawQuery.ownerCallActive())
            throw new ExecutionException(Status.REENTRANT, null);
        try {
            return operation.get();
        } catch (WrongThreadException failure) {
            throw new ExecutionException(Status.WRONG_THREAD, failure);
        }
    }
    private static NativeInputs.Request input(Intent value, SteeringRecipe recipe) {
        Objects.requireNonNull(value);
        if (recipe != null) {
            if (!(value instanceof Direct direct))
                throw new IllegalArgumentException("A recipe requires direct observations");
            return new NativeInputs.BoundComposition(NativeChoice.nativeValue(recipe),
                                                     direct.value());
        }
        return switch (value) {
            case Direct d -> new NativeInputs.Composition(d.value());
            case Selected s -> new NativeInputs.Selected(s.value());
            case Guarded g -> new NativeInputs.Guarded(g.value());
            case Acquired a -> new NativeInputs.Acquired(a.source(), a.guardTarget());
        };
    }
    private static NativeInputs.Model model(Model value, long maximumBytes) {
        Objects.requireNonNull(value);
        return switch (value) {
            case CubicModel c -> {
                var move = Objects.requireNonNull(c.move());
                // Pure parameter projection. Request.duration owns this phase;
                // graph generation distance/duration do not define a local execution.
                var description = new MovementDescription(
                    move.speed(), move.acceleration(), move.range(), move.maximumDuration(),
                    move.costPerSecond(), move.fixedCost(), move.priority(), move.metric(),
                    move.contact(), move.endpoints(), c.maximumControlAcceleration(), false,
                    Optional.empty());
                yield new NativeInputs.DeclaredModel(move.model(), description, maximumBytes);
            }
            case SampledModel s -> new NativeInputs.SampledModel(s.move(), maximumBytes);
        };
    }
    private NativeInputs.Limits inputs(boolean opening, Intent intent, ResponseSettings responses) {
        if (profile != null)
            return profileInputs(profile);
        return limits(local, opening && !(intent instanceof Acquired), responses);
    }
    private static NativeInputs.Limits profileInputs(ProfileLimits limits) {
        return new NativeInputs.Limits(Long.MAX_VALUE, limits.maximumKeyBytes(),
                                       limits.maximumConversionBytes(), limits.maximumWireBytes(),
                                       limits.maximumWireBytes());
    }
    private static NativeAvoidance.Independent avoidance(LocalAvoidance value) {
        if (value == null)
            return null;
        return new NativeAvoidance.Independent(
            NativePopulation.nativeValue(value.snapshot()), value.selfIndex(),
            value.selfHullCoversPhase(),
            Optional.ofNullable(value.velocityPlane())
                .map(v
                     -> new NativeAvoidance.VelocityPlane(v.normal(), v.offset(),
                                                          v.maximumResidual())));
    }
    private static NativeInputs.Limits limits(Steering.Limits limits, boolean derive,
                                              ResponseSettings responses) {
        return new NativeInputs.Limits(
            Long.MAX_VALUE, limits.maximumKeyBytes(), limits.maximumConversionBytes(),
            limits.maximumWireBytes(), limits.maximumWireBytes(), derive,
            responses != null && responses.planeResponseTime().isPresent(),
            responses != null && responses.rendezvousResponseTime().isPresent());
    }
    private static Optional<NativeRegistry> registry(Optional<SteeringRegistry> registry) {
        return registry.map(BoundSteeringRegistry::nativeValue);
    }
    private static Optional<Revision> permit(Boundary boundary) {
        return Optional.ofNullable(boundary).map(Boundary::permit);
    }
    private static Steering.ExtendedReport preference(NativeRegistry.Preference value,
                                                      NativeSteeringExecution.Report report) {
        var stats = value.statistics();
        return new Steering.ExtendedReport(
            new Steering.Report(value.status(), value.issue(), value.velocity(),
                                value.angularVelocity(), value.configuration(), value.epoch(),
                                stats.map(NativeRegistry.Statistics::work).orElse(0L),
                                report.inputBytes(), report.conversionPeakBytes(),
                                stats.map(NativeRegistry.Statistics::peakBytes).orElse(0L)),
            value.passiveTranslation(), value.terminalSpeedLimit());
    }
    private static Diagnostics diagnostics(NativeSteeringExecution.Report value) {
        if (value.failure().isPresent())
            throw new ExecutionException(Status.CALLBACK_FAILURE, value.failure().orElseThrow());
        var preparation = value.preparation();
        var status = value.status();
        if (status == Status.REFUSED &&
            preparation.map(NativeSteeringExecution.Preparation::refusal)
                    .orElse(MovementRefusal.NONE) == MovementRefusal.COLLISION)
            status = Status.COLLISION;
        return new Diagnostics(
            status,
            preparation.flatMap(NativeSteeringExecution.Preparation::preference)
                .map(v -> preference(v, value)),
            value.totalWork(),
            preparation.map(NativeSteeringExecution.Preparation::work).orElse(0L),
            preparation.map(NativeSteeringExecution.Preparation::peakBytes).orElse(0L),
            value.branch());
    }
    public static Preparation refusedPreparation(Status status) {
        return new Preparation(new Diagnostics(status, Optional.empty(), 0, 0, 0),
                               Optional.empty());
    }
    public static Preparation prepare(Request request, Host host, Boundary boundary,
                                      SteeringChoice choice) {
        if (NativeRawQuery.ownerCallActive())
            return refusedPreparation(Status.REENTRANT);
        Objects.requireNonNull(request);
        Objects.requireNonNull(host);
        return call(() -> {
            boolean program = choice instanceof SteeringProgram;
            if (program != (request.intent() instanceof Acquired))
                throw new IllegalArgumentException(
                    "A standalone program requires an acquired intent and native program");
            if (choice instanceof SteeringRecipe && !(request.intent() instanceof Direct))
                throw new IllegalArgumentException("A recipe requires direct observations");
            var controls = request.physical();
            var responses = request.responses();
            if (!program && responses != null &&
                (responses.planeResponseTime().isPresent() ||
                 responses.rendezvousResponseTime().isPresent()))
                throw new IllegalArgumentException(
                    "Fixed response overrides require a program opening");
            var steering = new NavigationSections.SteeringSettings(
                request.steering(), request.limits().maximumTerms(),
                request.limits().maximumScratchBytes(),
                new Steering.CompositionSettings(
                    responses == null ? OptionalDouble.empty() : responses.planeResponseTime(),
                    responses == null ? OptionalDouble.empty()
                                      : responses.rendezvousResponseTime()),
                Optional.ofNullable(request.spring()));
            var configuration = new SteeringConfiguration(
                request.configuration(),
                new NavigationSections.Checks(controls.checkBytes(), controls.positionError(),
                                              controls.velocityError()),
                new NavigationSections.Execution(controls.positionError(), controls.velocityError(),
                                                 controls.timeError(), controls.maximumStep(),
                                                 controls.samplingBytes()),
                steering,
                program ? Optional.of(NativeChoice.nativeValue(choice)) : Optional.empty(),
                Optional.empty());
            long bytes;
            try {
                // Sum of independently granted simultaneous caps, not a budget retry.
                // Model retention has its own cap; fixed controls come from C++ sizeof.
                bytes =
                    Math.addExact(Math.addExact(request.limits().maximumConversionBytes(),
                                                request.limits().maximumScratchBytes()),
                                  Math.addExact(controls.checkBytes(), controls.samplingBytes()));
            } catch (ArithmeticException overflow) {
                return refusedPreparation(Status.MEMORY_LIMIT);
            }
            var world = new PhaseWorld(request.world(), null);
            NativeSteeringExecution.Build built;
            try (var scope = world.attempt(host, boundary)) {
                built = NativeSteeringExecution.createLocal(
                    configuration, registry(request.registry()).orElse(null),
                    model(request.model(), controls.maximumModelBytes()), world,
                    new NativeSteeringExecution.Attempt(
                        request.observed(), request.duration(), request.execution(),
                        permit(boundary),
                        input(request.intent(),
                              choice instanceof SteeringRecipe recipe ? recipe : null),
                        request.body()),
                    new NativeSteeringExecution.Limits(request.limits().work(), bytes,
                                                       NativeSteeringExecution.controlBytes()),
                    limits(request.limits(), !(request.intent() instanceof Acquired), responses));
            }
            return publish(built, world, request.limits(), null, controls.maximumModelBytes());
        });
    }
    private static Preparation publish(NativeSteeringExecution.Build built, PhaseWorld world,
                                       Steering.Limits local, ProfileLimits profile,
                                       long modelBytes) {
        boolean published = false;
        try {
            var report = diagnostics(built.report());
            var phase = built.execution().map(
                v -> (SteeringPhase) new BoundPhase(v, world, local, profile, modelBytes));
            var result = new Preparation(report, phase);
            published = true;
            return result;
        } finally {
            if (!published)
                built.execution().ifPresent(NativeSteeringExecution::close);
        }
    }
    public static Preparation prepareProfile(NativeProfile profile, ProfileRequest request,
                                             Host host, Boundary boundary, SteeringRecipe recipe) {
        Objects.requireNonNull(profile);
        Objects.requireNonNull(request);
        Objects.requireNonNull(host);
        return call(() -> {
            var limits = request.limits();
            var grant = NativeSteeringExecution.profileLimits(profile, limits.work(),
                                                              limits.maximumConversionBytes());
            if (grant.isEmpty())
                return refusedPreparation(Status.MEMORY_LIMIT);
            var world = new PhaseWorld(request.world(), request.pose());
            NativeSteeringExecution.Build built;
            try (var scope = world.attempt(host, boundary)) {
                built = NativeSteeringExecution.create(
                    profile, registry(request.registry()).orElse(null),
                    new NativeInputs.ConfiguredModel(request.movement(),
                                                     limits.maximumMovementKeyBytes()),
                    world,
                    new NativeSteeringExecution.Attempt(request.observed(), request.duration(),
                                                        request.execution(), permit(boundary),
                                                        input(request.intent(), recipe)),
                    grant.orElseThrow(), profileInputs(limits), avoidance(request.avoidance()));
            }
            return publish(built, world, null, limits, 0);
        });
    }
    @Override
    public MovementExecution execution() {
        return call(() -> {
            peer.checkOpen();
            return execution;
        });
    }
    @Override
    public Query<Frontier> frontier() {
        return call(() -> {
            var observed = peer.frontier();
            if (observed.isEmpty())
                return new Query<>(Status.ABSENT, Optional.empty());
            if (!observed.orElseThrow().source().equals(world.metadata().source()))
                return new Query<>(Status.STALE, Optional.empty());
            var resources = peer.resources();
            return new Query<>(Status.READY,
                               Optional.of(new Frontier(observed.orElseThrow(), world.frame(),
                                                        resources.remainingWork())));
        });
    }
    private Continuation refused(Status status) {
        var report = execution.report();
        return new Continuation(new Diagnostics(status, Optional.empty(), report.work(), 0, 0),
                                new MovementExecution.Proposal(report, Optional.empty()));
    }
    private Continuation next(SteeringRecipe recipe, Frontier expected, NextPhase next,
                              ProfileNextPhase configured, Host host, Boundary boundary) {
        Objects.requireNonNull(expected);
        Objects.requireNonNull(host);
        return call(() -> {
            var current = frontier();
            if (current.status() != Status.READY)
                return refused(current.status());
            var actual = current.value().orElseThrow();
            if (!actual.observation().equals(expected.observation()) ||
                !actual.frame().equals(expected.frame()))
                return refused(Status.STALE);
            if (actual.remainingWork() == 0)
                return refused(Status.WORK_LIMIT);
            // These are the pre-existing standalone/profile public roles. A
            // profile continuation resolves its model from the retained C++ configuration.
            if ((configured != null) != (profile != null))
                return refused(Status.UNSUPPORTED);
            var intent =
                configured == null ? Objects.requireNonNull(next).intent() : configured.intent();
            var selection = configured == null ? next.registry() : configured.registry();
            var data = configured == null
                           ? model(next.model(), modelBytes)
                           : new NativeInputs.ConfiguredModel(configured.movement(),
                                                              profile.maximumMovementKeyBytes());
            var request = new NativeSteeringExecution.Next(
                actual.observation(), configured == null ? next.duration() : configured.duration(),
                permit(boundary), input(intent, recipe), registry(selection), selection.isEmpty());
            var avoidance = configured == null ? null : avoidance(configured.avoidance());
            NativeSteeringExecution.Continued result;
            try (var scope = world.attempt(host, boundary)) {
                result = peer.continueWith(data, request, inputs(false, intent, null), avoidance);
            }
            return new Continuation(diagnostics(result.report()),
                                    ExecutionValues.proposal(result.outcome()));
        });
    }
    @Override
    public Continuation continuePhase(Frontier expected, NextPhase next, Host host) {
        return continuePhase(expected, next, host, null);
    }
    @Override
    public Continuation continuePhase(Frontier expected, NextPhase next, Host host,
                                      Boundary boundary) {
        return next(null, expected, next, null, host, boundary);
    }
    @Override
    public Continuation continuePhase(SteeringRecipe recipe, Frontier expected, NextPhase next,
                                      Host host) {
        return continuePhase(recipe, expected, next, host, null);
    }
    @Override
    public Continuation continuePhase(SteeringRecipe recipe, Frontier expected, NextPhase next,
                                      Host host, Boundary boundary) {
        return next(Objects.requireNonNull(recipe), expected, next, null, host, boundary);
    }
    @Override
    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host) {
        return continueProfilePhase(expected, next, host, null);
    }
    @Override
    public Continuation continueProfilePhase(Frontier expected, ProfileNextPhase next, Host host,
                                             Boundary boundary) {
        return next(null, expected, null, Objects.requireNonNull(next), host, boundary);
    }
    @Override
    public Continuation continueProfilePhase(SteeringRecipe recipe, Frontier expected,
                                             ProfileNextPhase next, Host host) {
        return continueProfilePhase(recipe, expected, next, host, null);
    }
    @Override
    public Continuation continueProfilePhase(SteeringRecipe recipe, Frontier expected,
                                             ProfileNextPhase next, Host host, Boundary boundary) {
        return next(Objects.requireNonNull(recipe), expected, null, Objects.requireNonNull(next),
                    host, boundary);
    }
    @Override
    public Status publishWorld(Revision source, Revision frame) {
        return call(() -> {
            peer.checkOpen();
            return world.publish(source, frame);
        });
    }
    @Override
    public void close() {
        call(() -> {
            peer.close();
            return null;
        });
    }
}
