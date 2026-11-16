// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.atomic.AtomicInteger;
import rgn.coordination.GroupStart;
import rgn.coordination.GroupStart.Member;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.avoidance.NeighborSnapshot;
import rgn.internal.jni.motion.avoidance.NativeNeighbors;
import rgn.internal.jni.movement.BoundModel;
import rgn.internal.jni.movement.NativePreparation;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.movement.Contact;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.References;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Physical host fixture; native models/proof and the existing execution owners remain authoritative. */
public final class JniGroupStartContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision WORLD = new Revision(7, 2), POPULATION = new Revision(2, 1),
                                  FRAME = new Revision(99, 1);
    private static final long WORK = 65536, BYTES = 1 << 18;
    static final Metadata METADATA = new Metadata(
        WORLD, POPULATION, FRAME, new Bounds(new Vec3(-32, -32, -32), new Vec3(32, 32, 32)), 0, 0);
    static final Separation SEPARATION = new Separation(2, 4, 1, .125);
    static final ProofEpoch EPOCH = new ProofEpoch(WORLD, POPULATION, FRAME);
    static Limits limits(long work, long bytes) { return new Limits(work, bytes, 2, 2, 2, 2, 12); }
    static ProofLimits proof(long work, long bytes) {
        return new ProofLimits(work, bytes, 2, 2, 12);
    }
    static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    static final class Source implements HostMovementModel.Callbacks {
        Runnable onQuery;
        RuntimeException error;
        QueryContext retained;
        private void visit(QueryContext context) {
            retained = context;
            if (onQuery != null)
                onQuery.run();
            if (error != null)
                throw error;
            context.consume(1);
        }
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext context) {
            visit(context);
            return new HostMovementModel.Result<>(
                Status.READY, new HostMovementModel.Program(ZERO, ZERO, request.duration(), 0,
                                                            Contact.ENDPOINT_SUPPORT, 0));
        }
        private State sample(MovementModel.Candidate candidate, double elapsed) {
            var start = candidate.phase().initial();
            return new State(start.position().add(start.velocity().multiply(elapsed)),
                             start.velocity(), start.support(), start.hostState());
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double elapsed, QueryContext context) {
            visit(context);
            return new HostMovementModel.Result<>(
                Status.READY, new MovementModel.Sample(sample(candidate, elapsed), ZERO, false));
        }
        @Override
        public HostMovementModel.Result<Bounds>
        bounds(MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
            visit(context);
            var a = sample(candidate, begin).position();
            var b = sample(candidate, end).position();
            return new HostMovementModel.Result<>(
                Status.READY, new Bounds(new Vec3(Math.min(a.x(), b.x()), Math.min(a.y(), b.y()),
                                                  Math.min(a.z(), b.z())),
                                         new Vec3(Math.max(a.x(), b.x()), Math.max(a.y(), b.y()),
                                                  Math.max(a.z(), b.z()))));
        }
    }
    static final class Fixture implements AutoCloseable {
        final Source source = new Source();
        final HostMovementModel model = BoundModel.hosted(new Revision(5, 1), false, BYTES, source,
                                                          HostMovementModel.Capabilities.NONE);
        final List<NavigationPlan> plans = new ArrayList<>();
        final List<MovementExecution> owners = new ArrayList<>();
        final List<ExecutionDriver> drivers = new ArrayList<>();
        final List<Command> commands = new ArrayList<>();
        final List<Member> members = new ArrayList<>();
        final List<Actor> actors = new ArrayList<>();
        final AvoidanceSnapshot population;
        Fixture() { this(false, false, 2); }
        Fixture(boolean crossing) { this(crossing, false, 2); }
        Fixture(boolean crossing, boolean mixedWorld) { this(crossing, mixedWorld, 2); }
        Fixture(double duration) { this(false, false, duration); }
        Fixture(boolean crossing, boolean mixedWorld, double duration) {
            this(crossing, mixedWorld, duration, 2);
        }
        Fixture(boolean crossing, boolean mixedWorld, double duration, double speed) {
            this(crossing, mixedWorld, duration, speed, true);
        }
        Fixture(boolean crossing, boolean mixedWorld, double duration, double speed,
                boolean prepareCommands) {
            for (int index = 0; index < 2; ++index) {
                double direction = index == 0 ? 1 : -1;
                double lane = crossing ? 0 : (index == 0 ? -2 : 2);
                var start = new State(new Vec3(-2 * direction, 2, lane),
                                      new Vec3(speed * direction, 0, 0), OptionalLong.empty(), 0);
                var terminal = new State(start.position().add(start.velocity().multiply(duration)),
                                         start.velocity(), start.support(), start.hostState());
                var request = new MovementPreparation.Request(
                    WORLD, new Revision(4, index + 1), index + 1, ZERO, start, terminal,
                    List.of(new MovementPreparation.Phase(model, MovementPreparation.Goal.INSTANCE,
                                                          duration)),
                    null, null, new PreparationSettings(1e-7, 1e-7, 1e-7, .125),
                    new MovementPreparation.Limits(1, BYTES,
                                                   NativePreparation.controls().callbackBytes(),
                                                   BYTES, BYTES, BYTES, BYTES, BYTES, BYTES, WORK));
                var built = NativePreparation.prepare(
                    request,
                    (body, phase, bounds,
                     available) -> new MovementValidator.Validation(Status.READY, 1));
                require(built.report().status() == Status.READY,
                        "real generic host preparation " + built.report());
                var plan = built.plan().orElseThrow();
                plans.add(plan);
                var execution = plan.admit(new Revision(6, index + 1));
                owners.add(execution);
                var driver = new ExecutionDriver(index + 1, WORLD, start);
                drivers.add(driver);
                var point = start.position();
                actors.add(new Actor(driver.current,
                                     new Bounds(point.subtract(new Vec3(.125, .125, .125)),
                                                point.add(new Vec3(.125, .125, .125))),
                                     true));
            }
            var input = new ArrayList<>(
                actors.stream()
                    .map(actor
                         -> new NeighborSnapshot.Actor(actor.observation(), actor.envelope(),
                                                       NeighborSnapshot.Knowledge.LINEAR_VELOCITY,
                                                       Optional.<Revision>empty()))
                    .toList());
            if (mixedWorld) {
                var point = new Vec3(24, 2, 24);
                var observed = new Observation(3, new Revision(9, 1), 1, 0,
                                               new State(point, ZERO, OptionalLong.empty(), 0),
                                               Optional.empty());
                input.add(new NeighborSnapshot.Actor(
                    observed,
                    new Bounds(point.subtract(new Vec3(.125, .125, .125)),
                               point.add(new Vec3(.125, .125, .125))),
                    NeighborSnapshot.Knowledge.POSITION_ONLY, Optional.empty()));
            }
            try (var neighbors =
                     NeighborSnapshot
                         .build(new NeighborSnapshot.Description(POPULATION, FRAME, 0, 0,
                                                                 Optional.of(METADATA.coverage())),
                                input,
                                new NeighborSnapshot.Limits(WORK, BYTES, BYTES, 3, 2, BYTES, BYTES))
                         .snapshot()
                         .orElseThrow()) {
                var projection = new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0);
                var built = mixedWorld ? ((NativeNeighbors)neighbors)
                                             .prepareUnscoped(SEPARATION, projection, BYTES)
                                       : neighbors.prepare(WORLD, SEPARATION, projection, BYTES);
                population = built.snapshot().orElseThrow();
            }
            if (prepareCommands)
                prepareBegins();
        }
        void prepareBegins() {
            require(commands.isEmpty(), "begin commands are created once");
            for (int index = 0; index < owners.size(); ++index) {
                var execution = owners.get(index);
                var driver = drivers.get(index);
                var command = execution.propose(driver.current, .125).command().orElseThrow();
                commands.add(command);
                members.add(
                    new Member(execution, command.execution(), command.sequence(), index, 1e-6));
            }
        }
        Report shared(ProofLimits limits) {
            return GroupStart.verify(population, EPOCH, members, limits);
        }
        Report raw(Limits limits) {
            return GroupStart.verify(METADATA, actors, members, SEPARATION, limits);
        }
        void untouched() {
            for (var driver : drivers)
                require(driver.effects == 0 && driver.current.owner().isEmpty(),
                        "proof cannot apply a host effect");
        }
        void apply(List<Command> values) {
            var references = new References[2];
            for (int index = 0; index < 2; ++index) {
                require(values.get(index).before().equals(drivers.get(index).current),
                        "atomic compare of both observations");
                references[index] =
                    ExecutionDriver.references(owners.get(index), values.get(index));
            }
            var receipts = new Receipt[2];
            // Private effects first, no publication or callback between physical actors.
            for (int index = 0; index < 2; ++index)
                receipts[index] = drivers.get(index).apply(values.get(index), references[index]);
            for (int index = 0; index < 2; ++index)
                owners.get(index).acknowledge(receipts[index]);
        }
        @Override
        public void close() {
            source.onQuery = null;
            source.error = null;
            for (int index = 0; index < commands.size(); ++index) {
                var command = commands.get(index);
                if (drivers.get(index).effects == 0 &&
                    owners.get(index).report().pendingSequence() == command.sequence())
                    owners.get(index).acknowledge(
                        new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                                    Issue.MOVEMENT_FAILURE, Status.REFUSED,
                                    Optional.of(drivers.get(index).current)));
            }
            population.close();
            for (var plan : plans)
                plan.close();
            model.close();
        }
    }
    private static void composition() {
        try (var fixture = new Fixture()) {
            require(fixture.raw(limits(WORK, BYTES)).status() == Status.READY,
                    "raw population reaches the native command proof");
            require(fixture.shared(proof(WORK, BYTES)).status() == Status.READY,
                    "existing population index is borrowed");
            fixture.untouched();
        }
    }
    private static void routing() {
        try (var fixture = new Fixture()) {
            var visits = new AtomicInteger();
            var iterators = new AtomicInteger();
            var members = new AbstractList<Member>() {
                @Override
                public int size() {
                    return fixture.members.size();
                }
                @Override
                public Member get(int index) {
                    throw new AssertionError("The group proof must iterate sequentially");
                }
                @Override
                public Iterator<Member> iterator() {
                    require(iterators.incrementAndGet() == 1, "one iterator for routing and proof");
                    return new Iterator<>() {
                        private final Iterator<Member> source = fixture.members.iterator();
                        @Override
                        public boolean hasNext() {
                            return source.hasNext();
                        }
                        @Override
                        public Member next() {
                            visits.incrementAndGet();
                            return source.next();
                        }
                    };
                }
            };
            var underCap = new Limits(WORK, BYTES, 3, 2, 1, 3, 12);
            require(GroupStart.verify(METADATA, fixture.actors, members, SEPARATION, underCap)
                                .status() == Status.MEMORY_LIMIT &&
                        iterators.get() == 0,
                    "reject member cap before routing");
            require(GroupStart.verify(METADATA, fixture.actors, members, SEPARATION,
                                      limits(WORK, BYTES))
                                .status() == Status.READY &&
                        visits.get() == fixture.members.size(),
                    "selected native proof sees each member exactly once");
            var built = AvoidanceSnapshot.build(
                METADATA, fixture.actors, SEPARATION,
                new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0),
                new AvoidanceSnapshot.Limits(WORK, BYTES, 3, 2, BYTES));
            try (var population = built.snapshot().orElseThrow()) {
                require(GroupStart.verify(population, EPOCH, fixture.members, proof(WORK, BYTES))
                                .status() == Status.READY,
                        "the public factory now produces the same native population");
            }
            AvoidanceSnapshot foreign = () -> {};
            expect(IllegalArgumentException.class,
                   () -> GroupStart.verify(foreign, EPOCH, fixture.members, proof(WORK, BYTES)));
            fixture.untouched();
        }
    }
    static Actor actor(Observation observation) {
        var point = observation.state().position();
        var half = new Vec3(.125, .125, .125);
        return new Actor(observation, new Bounds(point.subtract(half), point.add(half)), true);
    }
    private static Report joined(Fixture fixture, MovementExecution owner, Command command,
                                 Observation observed) {
        return GroupStart.verify(
            METADATA, List.of(fixture.actors.get(0), actor(observed)),
            List.of(fixture.members.get(0),
                    new Member(owner, command.execution(), command.sequence(), 1, 1e-6)),
            SEPARATION, limits(WORK, BYTES));
    }
    private static void decline(MovementExecution owner, Command command, Observation observed) {
        owner.acknowledge(new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                                      Issue.MOVEMENT_FAILURE, Status.REFUSED,
                                      Optional.of(observed)));
    }
    private static void ownerRoles() {
        try (var fixture = new Fixture(1); var registry = JniSteeringExecutionContract.registry();
             var profile = JniSteeringExecutionContract.profile(Optional.empty(), false);
             var model = JniSteeringExecutionContract.model()) {
            var world = new JniSteeringExecutionContract.World();
            var driver = JniSteeringExecutionContract.driver(false);
            var built = NativeSteeringExecution.create(
                profile, registry, model, world,
                new NativeSteeringExecution.Attempt(
                    driver.current, 1, new Revision(500, 1), Optional.empty(),
                    JniSteeringExecutionContract.direct("rgn.seek", driver.current)),
                new NativeSteeringExecution.Limits(WORK, BYTES, BYTES),
                new NativeInputs.Limits(16, 4096, BYTES, BYTES));
            try (var raw = JniSteeringExecutionContract.owner(built)) {
                var owner = BoundExecution.view(raw);
                var command = owner.propose(driver.current, .125).command().orElseThrow();
                try {
                    require(joined(fixture, owner, command, driver.current).status() ==
                                Status.READY,
                            "same proof borrows a real local steering authority");
                    world.staleFrame = true;
                    require(joined(fixture, owner, command, driver.current).status() ==
                                Status.STALE,
                            "actual local steering frame is checked");
                    fixture.untouched();
                    require(driver.effects == 0, "steering proof performs no actuation");
                } finally {
                    decline(owner, command, driver.current);
                }
            }
        }
        try (var fixture = new Fixture(1);
             var sessionFixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = sessionFixture.open();
            JniExecutionContract.ready(session);
            JniExecutionContract.admit(session);
            var owner = BoundExecution.view(session);
            var driver =
                new ExecutionDriver(Long.MIN_VALUE + 42, WORLD, JniMovementSourceContract.state(0));
            var command = owner.propose(driver.current, .125).command().orElseThrow();
            try {
                require(!command.releasesAtPhaseEnd() &&
                            joined(fixture, owner, command, driver.current).status() ==
                                Status.UNSUPPORTED,
                        "a real retained multi-phase session keeps the legacy group-start refusal");
                fixture.untouched();
                require(driver.effects == 0, "unsupported session proof performs no actuation");
            } finally {
                decline(owner, command, driver.current);
            }
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static void contracts() {
        try (var fixture = new Fixture()) {
            var original = fixture.members.get(0);
            fixture.members.set(0,
                                new Member(original.owner(), original.execution(),
                                           original.sequence() + 1, 0, original.trackingError()));
            require(fixture.shared(proof(WORK, BYTES)).status() == Status.STALE,
                    "actual pending key is authenticated");
            fixture.members.set(0, original);
            require(GroupStart
                            .verify(fixture.population,
                                    new ProofEpoch(WORLD, POPULATION, new Revision(3, 2)),
                                    fixture.members, proof(WORK, BYTES))
                            .status() == Status.STALE,
                    "stale frame refuses");
            expect(ClassCastException.class,
                   ()
                       -> GroupStart.verify(fixture.population, EPOCH,
                                            (List)List.of("wrong", "wrong"), proof(WORK, BYTES)));
            expect(ClassCastException.class,
                   ()
                       -> GroupStart.verify(METADATA, (List)List.of("wrong", "wrong"),
                                            fixture.members, SEPARATION, limits(WORK, BYTES)));
            fixture.untouched();
        }
        try (var fixture = new Fixture(true)) {
            require(fixture.raw(limits(WORK, BYTES)).status() == Status.UNSUPPORTED &&
                        fixture.shared(proof(WORK, BYTES)).status() == Status.UNSUPPORTED,
                    "continuous interior collision refuses both forms");
            fixture.untouched();
        }
        try (var fixture = new Fixture(false, true)) {
            require(
                fixture.shared(proof(WORK, BYTES)).status() == Status.STALE,
                "foreign-world actor outside the swept neighborhood still retires the shared epoch");
            fixture.untouched();
        }
    }
    private static void ownership() {
        try (var fixture = new Fixture()) {
            CompletableFuture
                .runAsync(()
                              -> expect(IllegalStateException.class,
                                        () -> fixture.shared(proof(WORK, BYTES))))
                .join();
            fixture.source.onQuery = () -> {
                require(fixture.shared(proof(WORK, BYTES)).status() == Status.REENTRANT,
                        "nested proof refuses before capture");
                expect(IllegalStateException.class, fixture.population::close);
                expect(IllegalStateException.class, fixture.plans.get(0)::close);
            };
            require(fixture.shared(proof(WORK, BYTES)).status() == Status.READY,
                    "outer borrowed owners remain valid");
            fixture.source.onQuery = null;
            expect(IllegalStateException.class, () -> fixture.source.retained.consume(1));
            var cause = new IllegalStateException("actual host model bounds failure");
            fixture.source.error = cause;
            try {
                fixture.shared(proof(WORK, BYTES));
                throw new AssertionError("lost callback cause");
            } catch (IllegalStateException failure) {
                require(failure == cause, "original callback cause identity");
            }
            fixture.source.error = null;
            require(fixture.raw(limits(WORK, BYTES)).status() == Status.READY,
                    "new explicit attempt after callback refusal");
            fixture.population.close();
            try {
                fixture.shared(proof(WORK, BYTES));
                throw new AssertionError("closed snapshot accepted");
            } catch (IllegalStateException failure) {
                require(failure.getMessage().contains("avoidance snapshot"),
                        "public snapshot lifetime diagnostic is preserved");
            }
            fixture.untouched();
        }
    }
    private static void resources() {
        try (var fixture = new Fixture()) {
            for (boolean raw : List.of(false, true)) {
                var measured =
                    raw ? fixture.raw(limits(WORK, BYTES)) : fixture.shared(proof(WORK, BYTES));
                require(measured.status() == Status.READY && measured.work() > 0 &&
                            measured.peakBytes() > 0,
                        "measure actual native grant and PMR");
                var exact = raw ? fixture.raw(limits(measured.work(), measured.peakBytes()))
                                : fixture.shared(proof(measured.work(), measured.peakBytes()));
                require(exact.status() == Status.READY, "exact measured caps accepted " + exact);
                var shortWork =
                    raw ? fixture.raw(limits(measured.work() - 1, measured.peakBytes()))
                        : fixture.shared(proof(measured.work() - 1, measured.peakBytes()));
                var shortMemory =
                    raw ? fixture.raw(limits(measured.work(), measured.peakBytes() - 1))
                        : fixture.shared(proof(measured.work(), measured.peakBytes() - 1));
                require(shortWork.status() == Status.WORK_LIMIT &&
                            shortMemory.status() == Status.MEMORY_LIMIT,
                        "one less credit or byte refuses");
            }
            var huge = new AbstractList<Actor>() {
                @Override
                public int size() {
                    return Integer.MAX_VALUE;
                }
                @Override
                public Actor get(int index) {
                    throw new AssertionError("unadmitted actor access");
                }
            };
            require(
                GroupStart.verify(METADATA, huge, fixture.members, SEPARATION, limits(WORK, BYTES))
                        .status() == Status.MEMORY_LIMIT,
                "actor count preflight precedes element access");
            var noWork = fixture.shared(proof(0, BYTES));
            require(noWork.status() == Status.WORK_LIMIT && noWork.work() == 0 &&
                        noWork.peakBytes() == 0,
                    "work refusal before allocation");
            fixture.untouched();
        }
    }
    private static void consumers() {
        try (var fixture = new Fixture()) {
            require(fixture.shared(proof(WORK, BYTES)).status() == Status.READY,
                    "physical group admitted by common native operation");
            fixture.untouched();
            fixture.apply(fixture.commands);
            for (int tick = 0; tick < 16; ++tick) {
                var commands = new ArrayList<Command>();
                for (int index = 0; index < 2; ++index)
                    commands.add(fixture.owners.get(index)
                                     .propose(fixture.drivers.get(index).current, .125)
                                     .command()
                                     .orElseThrow());
                fixture.apply(commands);
            }
            for (int index = 0; index < 2; ++index)
                require(fixture.owners.get(index).report().phase() ==
                                MovementExecution.Phase.COMPLETED &&
                            fixture.drivers.get(index).current.owner().isEmpty() &&
                            fixture.drivers.get(index).current.time() == 2,
                        "real destination and released authority after physical receipts");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> {
            composition();
            ownerRoles();
            routing();
        }
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI group start " + category + ": OK");
    }
}
