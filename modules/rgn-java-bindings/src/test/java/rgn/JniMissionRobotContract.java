// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static java.nio.charset.StandardCharsets.US_ASCII;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.DoubleFunction;
import java.util.function.Function;
import java.util.function.Supplier;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.profile.BoundProfile;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.mission.MissionAction;
import rgn.mission.MissionActionPlan;
import rgn.mission.MissionCondition;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionCondition.Truth;
import rgn.mission.MissionEvent;
import rgn.mission.MissionFact;
import rgn.mission.MissionInstance;
import rgn.mission.MissionInstance.ObservationView;
import rgn.mission.MissionInstance.PostStatus;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.MissionValue.Kind;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.mission.StateMachine;
import rgn.mission.StateMachine.Entry;
import rgn.mission.StateMachine.StateId;
import rgn.mission.StateMachine.Transition;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.MovementPhase;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementCalibration.Mode;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.execution.NavigationStop;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

public final class JniMissionRobotContract {
    private static final long BYTES = 1 << 20, WORK = 1_000_000, BODY = Long.MIN_VALUE + 42;
    private static final int MAX_POLLS = 64, MAX_COMMANDS = 64;
    private static final double STEP = .125;
    private static final Revision WORLD = new Revision(7, 2), FRAME = new Revision(99, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final RobotHost.Revisions REVISIONS =
        new RobotHost.Revisions(new Revision(22, 1), new Revision(900, 1), new Revision(17, 1));
    private static final MissionAction.Id MOVE = new MissionAction.Id(1);
    private static final MissionAction.Resource BODY_RESOURCE = new MissionAction.Resource(5);
    private static final StateId IDLE = new StateId(1), MOVING = new StateId(2), DONE = new StateId(3),
                                FAILED = new StateId(4), STOPPED = new StateId(5);
    private static final MissionEvent.Id GO = new MissionEvent.Id(1), ARRIVED = new MissionEvent.Id(2),
                                        ERROR = new MissionEvent.Id(3), STOP = new MissionEvent.Id(4);
    private static final MissionFact.Id ALLOWED = new MissionFact.Id(1);
    private static final MissionValue GOAL = MissionValue.integer(17);
    private static final Predicate CAN_START = new Predicate(3);

    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }

    private static StateMachine mission() {
        try (var actions = MissionActionPlan.builder(
                 new MissionActionPlan.Limits(8, 4, 4, 4, BYTES), WORK, BYTES);
             var plan = actions.action(new MissionAction.Schema(MOVE, Kind.INTEGER, Kind.UNIT, true),
                                       BODY_RESOURCE).invoke(MOVE, GOAL).build().plan().orElseThrow();
             var condition = MissionCondition.builder(new MissionCondition.Limits(2, 2, BYTES), WORK);
             var guard = condition.test(CAN_START).build().condition().orElseThrow();
             var builder = StateMachine.builder(1,
                 new StateMachine.Limits(8, 8, 2, 8, 0, BYTES, 0, 0, 0, 0, 1, 0), WORK, BYTES)) {
            var binding = new MissionAction.Binding(plan, new MissionAction.Limits(2, BYTES),
                                                     ARRIVED, ERROR, STOP);
            return builder.initial(IDLE).state(IDLE, false).state(MOVING, false).state(DONE, true)
                .state(FAILED, true).state(STOPPED, true)
                .event(GO, Kind.UNIT).event(ARRIVED, Kind.UNIT).event(ERROR, Kind.UNIT)
                .event(STOP, Kind.UNIT).fact(ALLOWED, Kind.BOOLEAN, Optional.empty())
                .act(new Transition(IDLE, GO, MOVING, 0, Optional.empty(), Optional.of(guard),
                                    Entry.INITIAL), binding, new MissionAction.Output[0])
                .transition(new Transition(MOVING, ARRIVED, DONE))
                .transition(new Transition(MOVING, ERROR, FAILED))
                .transition(new Transition(MOVING, STOP, STOPPED)).build().definition().orElseThrow();
        }
    }

    private static Robot.Limits limits(long transportBytes) {
        return new Robot.Limits(new MissionInstance.Limits(2, BYTES, BYTES, 0, 0),
                                16 * BYTES, 2, BYTES, WORK, WORK, 64, BYTES, transportBytes);
    }

    private static final class Host implements RobotHost {
        private boolean timed;
        private final ExecutionDriver body;
        private final JniPublicSessionContract.Facing facing = new JniPublicSessionContract.Facing();
        private final RequestWorld live;
        private final RequestWorld snapshot;
        private final long executionIdentity;
        private final boolean followed;
        private int validations, resolutions, permissions;
        private boolean waiting;
        private Supplier<NativeProfile> profile = () -> JniMovementSourceContract.repairProfile("rgn.lpastar");
        private DoubleFunction<State> stateAt = JniMovementSourceContract::state;
        private RuntimeException failure;
        private Guide borrowed;

        Host(long executionIdentity, boolean followed) {
            this(executionIdentity, followed, BODY);
        }

        Host(long executionIdentity, boolean followed, long bodyIdentity) {
            this.executionIdentity = executionIdentity;
            this.followed = followed;
            body = new ExecutionDriver(bodyIdentity, WORLD, JniMovementSourceContract.state(0));
            body.acceptRetarget = true;
            MovementValidator.WithTrajectory validator = new MovementValidator.WithTrajectory() {
                @Override
                public Validation validate(long identity, MovementPhase phase, Bounds envelope,
                                           MovementTrajectory trajectory, long available) {
                    validations++;
                    require(identity == body.current.body() && trajectory.duration() == phase.duration(),
                            "Plans validate the actual native trajectory for the selected body");
                    return new Validation(Status.READY, 1);
                }
            };
            var binding = new OrientedFollowing.Binding(
                FRAME, facing, (request, time, work) ->
                    new OrientedFollowing.PoseSample(Status.READY, request.initial().hostState(), 1),
                BYTES);
            live = RequestWorld.create(new AgentPlanRequest.World(
                WORLD, ZERO, validator, followed ? Optional.of(binding) : Optional.empty(),
                Optional.empty()));
            snapshot = RequestWorld.create(new AgentPlanRequest.World(WORLD, ZERO, validator));
        }

        @Override public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
            require(predicate.equals(CAN_START) && view.input().event().id().equals(GO),
                    "Host observes the actual mission input");
            var allowed = view.fact(ALLOWED).value();
            return Reading.observed(allowed.isEmpty() ? Truth.UNKNOWN :
                                    allowed.orElseThrow().equals(MissionValue.bool(true))
                                        ? Truth.TRUE : Truth.FALSE);
        }

        @Override public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                            QueryContext context) {
            resolutions++;
            if (failure != null)
                throw failure;
            require(order.action().equals(MOVE) && order.input().equals(GOAL) &&
                        identity == body.current.body(),
                    "Navigation is resolved from the exact mission order");
            if (!context.consume(1))
                return NavigationInput.unavailable(MissionStatus.WORK_LIMIT);
            if (waiting)
                return NavigationInput.unavailable(MissionStatus.WAITING_FOR_OBSERVATION);
            return NavigationInput.ready(
                new Route(live, snapshot, body.current, new Endpoint(body.current.state(), Optional.empty()),
                          new Endpoint(stateAt.apply(2), Optional.empty()),
                          REVISIONS, executionIdentity, Optional.empty()));
        }

        @Override public FollowingInput resolveFollowing(MissionAction.Order order, Guide guide,
                                                          QueryContext context) {
            if (!followed)
                return FollowingInput.ordinaryAdmission();
            permissions++;
            require(guide.phaseCount() == 2 && context.consume(1),
                    "Following observes the actual prepared guide under work");
            borrowed = guide;
            var first = guide.phase(0).orElseThrow();
            require(first.begin() == 0 && first.end() > 0 && guide.phase(2).isEmpty(),
                    "One bounded read exposes the native prepared phase");
            return new FollowingInput(MissionStatus.READY, Optional.of(new Following(
                guide.revision(), new Revision(701, 1), new Revision(702, 1), List.of(0L),
                List.of(), Optional.empty(), Optional.empty())));
        }
    }

    private static <T> T withBuilder(Host host, long owner, Function<Robot.Builder, T> operation) {
        var source = new JniSessionContract.Host();
        source.body = host.body.current.body();
        source.stateAt = host.stateAt;
        try (var context = JniPublicContextContract.source(
                source,
                new NavigationContext.Limits(16, 16, 16, BYTES, WORK, BYTES, BYTES));
             var profile = BoundProfile.adopt(host.followed
                 ? JniFollowingContract.profile("rgn.seek", true, Optional.empty())
                 : host.profile.get())) {
            return operation.apply(Robot.builder(owner, source.body).usingProfile(profile)
                                       .in(context).host(host));
        }
    }

    private static Robot.Open open(Host host, long owner, long transportBytes, long credits) {
        try (var machine = mission()) {
            return withBuilder(host, owner, builder -> builder.mission(machine)
                .navigationActions(BODY_RESOURCE, MOVE).open(limits(transportBytes), credits, 0));
        }
    }

    private static Robot ready(Host host, long owner) {
        var result = open(host, owner, BYTES, WORK);
        require(result.status() == MissionStatus.READY && result.cause().isEmpty(),
                "Native Robot opened " + result.status());
        return result.robot().orElseThrow();
    }

    private static void start(Robot robot) {
        require(robot.state().equals(IDLE) &&
                    robot.post(new MissionEvent(GO, MissionValue.unit()), WORK) == PostStatus.ACCEPTED,
                "Post declared mission input");
        require(robot.advance(0, WORK).status() == MissionStatus.WAITING_FOR_OBSERVATION &&
                    robot.state().equals(IDLE), "Unknown observation retains the input");
        require(robot.setFact(MissionFact.Write.set(ALLOWED, MissionValue.bool(true)), WORK) ==
                    MissionStatus.READY && robot.advance(1, WORK).state().equals(MOVING),
                "A fresh observation starts one native action");
    }

    private static void admit(Robot robot) {
        for (int i = 0; i < MAX_POLLS; ++i) {
            var poll = robot.nextAction(WORK);
            if (poll.status() != MissionStatus.READY || poll.navigation() != Status.READY ||
                poll.cause().isPresent() || poll.order().isPresent())
                throw new AssertionError("Navigation stays in the C++ Robot " + poll);
            var navigation = robot.navigation();
            if (navigation.flatMap(Robot.Navigation::execution).isPresent()) {
                var value = navigation.orElseThrow();
                require(value.planning().orElseThrow().revisions().equals(REVISIONS) &&
                            value.configuration().isPresent() &&
                            value.execution().orElseThrow().phase() == Phase.READY,
                        "Planning, provenance and authority reported together");
                return;
            }
        }
        throw new AssertionError("Robot did not admit within the fixture limit");
    }

    private static void beginResolution(Robot robot) {
        var pending = robot.nextAction(WORK);
        require(pending.status() == MissionStatus.READY && pending.order().isEmpty() &&
                    robot.navigation().isPresent(), "Native action reserves a pending attempt");
    }

    private static Command command(Robot robot, Host host) {
        var result = robot.proposeMovement(host.body.current, STEP, WORK);
        require(result.status() == MissionStatus.READY && result.cause().isEmpty(),
                "Physical proposal " + result);
        var command = result.proposal().orElseThrow().command().orElseThrow();
        require(robot.pendingMovement().orElseThrow().equals(command), "Pending command reconciliation");
        return command;
    }

    private static Receipt apply(Robot robot, Host host, Command command) {
        var references = command.kind() == CommandKind.ADVANCE
            ? robot.samplePending(command.sequence(), host.body.current.source(), WORK, BYTES)
                .references().orElseThrow()
            : null;
        var receipt = host.body.apply(command, references);
        var received = robot.receiveMovement(receipt, WORK);
        require(received.status() == MissionStatus.READY && received.cause().isEmpty(),
                "Actual observed receipt " + received);
        return receipt;
    }

    record Frame(CommandKind kind, long sequence, double x, double seconds, boolean free) {}
    record Evidence(Frame frame, Receipt receipt) {}

    private static List<Evidence> arrive(Robot robot, Host host) {
        var trace = new ArrayList<Evidence>();
        for (int i = 0; i < MAX_COMMANDS; ++i) {
            var command = command(robot, host);
            var receipt = apply(robot, host, command);
            trace.add(evidence(host, command, receipt));
            if (settleArrival(robot, host))
                return List.copyOf(trace);
        }
        throw new AssertionError("Robot did not arrive within the fixture limit");
    }

    private static boolean settleArrival(Robot robot, Host host) {
        var navigation = robot.navigation().orElseThrow();
        if (!navigation.awaitingMissionReceipt())
            return false;
        var execution = navigation.execution().orElseThrow();
        require(execution.phase() == Phase.COMPLETED && execution.arrival().isPresent() &&
                    host.body.current.owner().isEmpty() && robot.pendingMovement().isEmpty(),
                "Physical arrival precedes the logical receipt");
        require(robot.nextAction(WORK).status() == MissionStatus.READY &&
                    robot.advance(2, WORK).state().equals(DONE) && host.validations > 0,
                "Confirmed movement publishes the completion event");
        return true;
    }

    private static void replay(List<Evidence> trace) {
        var host = new Host(506, false);
        try (var robot = ready(host, 808)) {
            start(robot);
            admit(robot);
            for (var evidence : trace) {
                var command = command(robot, host);
                var recorded = evidence.receipt();
                var previous = recorded.observation().orElseThrow();
                require(command.kind() == evidence.frame().kind() &&
                            command.sequence() == recorded.sequence() &&
                            command.before().equals(host.body.current) &&
                            command.execution().identity() != recorded.execution().identity(),
                        "Replay preserves sequence with a separate authority");
                var observed = new Observation(previous.body(), previous.source(), previous.version(),
                    previous.time(), previous.state(), previous.owner().map(ignored -> command.execution()));
                var receipt = new Receipt(command.execution(), recorded.sequence(), recorded.disposition(),
                    recorded.issue(), recorded.movement(), Optional.of(observed), recorded.regionalRevision(),
                    recorded.regionalContinuation(), recorded.coordination(), recorded.steeringBoundary());
                require(robot.receiveMovement(receipt, WORK).status() == MissionStatus.READY,
                        "Recorded observation passes the same native receipt checks");
                host.body.current = observed;
            }
            require(settleArrival(robot, host) && host.body.effects == 0,
                    "Replay of bounded receipts reaches the same terminal state");
        }
    }

    private static void journey() {
        var host = new Host(500, false);
        List<Evidence> trace;
        try (var robot = ready(host, 800)) {
            start(robot);
            beginResolution(robot);
            host.waiting = true;
            require(robot.nextAction(WORK).status() == MissionStatus.WAITING_FOR_OBSERVATION &&
                        robot.pendingMovement().isEmpty(), "Withhold movement while host input is absent");
            host.waiting = false;
            admit(robot);
            trace = arrive(robot, host);
            require(trace.getFirst().frame().kind() == CommandKind.BEGIN &&
                        Math.abs(trace.getLast().frame().x() - 2) < 1e-6 && host.resolutions == 2,
                    "Actual physical goal after a single explicit recovery");
        }
        replay(trace);
        printTrace(trace);
    }

    private static void printTrace(List<Evidence> trace) {
        for (var evidence : trace) {
            var frame = evidence.frame();
            System.out.printf("rgn-mission %s %d %d %d %d%n", frame.kind(), frame.sequence(),
                              Math.round(frame.x() * 1_000_000),
                              Math.round(frame.seconds() * 1_000_000), frame.free() ? 1 : 0);
        }
        System.out.println("rgn-mission DONE");
    }

    private static void interruption() {
        var host = new Host(501, false);
        try (var robot = ready(host, 801)) {
            start(robot);
            admit(robot);
            apply(robot, host, command(robot, host));
            require(host.body.current.owner().isPresent(), "Body is under confirmed movement authority");
            try {
                robot.close();
                throw new AssertionError("Closing would release an active body");
            } catch (IllegalStateException expected) {
                require(expected.getMessage().contains("physical authority"), "Reject early physical close");
            }
            require(robot.cancelAction(WORK) == MissionStatus.READY &&
                        robot.nextAction(WORK).status() == MissionStatus.READY,
                    "Cancellation requests a real interruption");
            var stop = command(robot, host);
            require(stop.kind() == CommandKind.INTERRUPT &&
                        robot.stopped(new NavigationStop.Limits(BYTES, BYTES)).isEmpty(),
                    "Proof is absent before the observed stop");
            apply(robot, host, stop);
            try (var proof = robot.stopped(new NavigationStop.Limits(BYTES, BYTES)).orElseThrow()) {
                require(proof.info().execution().equals(stop.execution()) &&
                            proof.info().observation().owner().isEmpty(),
                        "Sealed stop contains the exact released authority");
            }
            require(robot.nextAction(WORK).status() == MissionStatus.READY &&
                        robot.advance(2, WORK).state().equals(STOPPED),
                    "Confirmed interruption produces the declared cancellation event");
        }
    }

    private static void following() {
        var host = new Host(502, true);
        try (var robot = ready(host, 802)) {
            start(robot);
            admit(robot);
            try {
                host.borrowed.phase(0);
                throw new AssertionError("Prepared guide escaped its callback");
            } catch (IllegalStateException expected) {
                require(expected.getMessage().contains("ended"), "Prepared guide view expired");
            }
            arrive(robot, host);
            require(host.permissions == 1 && host.facing.observes > 0 &&
                        host.facing.resolves > 0 && host.facing.checks > 0,
                    "Robot borrows the installed oriented following authority");
        }
    }

    private static void resources() {
        var host = new Host(503, false);
        require(open(host, 803, BYTES, 0).status() == MissionStatus.WORK_LIMIT,
                "Setup staging uses the explicit grant");
        try (var robot = open(host, 804, 0, WORK).robot().orElseThrow()) {
            start(robot);
            beginResolution(robot);
            var refused = robot.nextAction(WORK);
            require(refused.status() == MissionStatus.MEMORY_LIMIT && refused.cause().isEmpty() &&
                        robot.pendingMovement().isEmpty(), "Transport memory is bounded");
            require(robot.cancelAction(WORK) == MissionStatus.READY &&
                        robot.nextAction(WORK).status() == MissionStatus.READY &&
                        robot.nextAction(WORK).status() == MissionStatus.READY,
                    "No-world attempt can be retired under its own logical receipt");
        }
        var failure = new IllegalStateException("Host observation unavailable");
        host.failure = failure;
        try (var robot = ready(host, 805)) {
            start(robot);
            beginResolution(robot);
            var refused = robot.nextAction(WORK);
            require(refused.status() == MissionStatus.CALLBACK_FAILURE &&
                        refused.cause().orElseThrow() == failure && robot.pendingMovement().isEmpty(),
                    "Host failure keeps its original exception");
            require(robot.nextAction(WORK).status() == MissionStatus.READY &&
                        robot.advance(2, WORK).state().equals(FAILED),
                    "Failed resolution becomes a correlated logical outcome");
        }
        try (var machine = mission();
             var robot = Robot.builder(809, BODY).mission(machine).host(host)
                 .open(limits(0), WORK, 0).robot().orElseThrow()) {
            start(robot);
            var order = robot.nextAction(WORK).order().orElseThrow();
            require(order.action().equals(MOVE) &&
                        robot.receiveAction(new MissionAction.Receipt(order.ticket(),
                            MissionAction.ReceiptKind.ACCEPTED, Optional.empty()), WORK) ==
                        MissionStatus.READY &&
                        robot.receiveAction(new MissionAction.Receipt(order.ticket(),
                            MissionAction.ReceiptKind.SUCCEEDED, Optional.of(MissionValue.unit())),
                            WORK) == MissionStatus.READY &&
                        robot.advance(2, WORK).state().equals(DONE),
                    "An action-only Robot uses the host receipt protocol");
        }
    }

    private static void isolation() {
        var east = new Host(504, false);
        var west = new Host(505, false, BODY + 1);
        try (var first = ready(east, 806); var second = ready(west, 807)) {
            start(first);
            start(second);
            admit(first);
            admit(second);
            var a = arrive(first, east);
            require(second.state().equals(MOVING) && west.body.effects == 0,
                    "First body receipt cannot move the second owner");
            var b = arrive(second, west);
            require(a.stream().map(Evidence::frame).toList().equals(
                        b.stream().map(Evidence::frame).toList()),
                    "Equivalent native journeys produce the same normalized trace");
        }
    }

    private static Evidence evidence(Host host, Command command, Receipt receipt) {
        return new Evidence(new Frame(command.kind(), command.sequence(),
                        host.body.current.state().position().x(), host.body.current.time(),
                        host.body.current.owner().isEmpty()), receipt);
    }

    private static RobotJourney.Open standardOpen(Host host, Optional<RobotJourney.Actuation> target,
                                                   long credits, long planBytes) {
        var robot = host.timed
            ? new Robot.Limits(new MissionInstance.Limits(2, BYTES, BYTES, 0, 0),
                               16 * BYTES, 2, BYTES, WORK, WORK, 1, BYTES, BYTES,
                               OptionalLong.of(1_000_000_000L))
            : limits(BYTES);
        var limits = new RobotJourney.Limits(robot, planBytes, BYTES, BYTES);
        return withBuilder(host, 800, builder -> builder.navigateTo(GOAL, limits, credits, 0, target));
    }

    private static RobotJourney standardReady(Host host, Actuator actuator) {
        var target = Optional.ofNullable(actuator).map(value -> new RobotJourney.Actuation(
            value, WORK, BYTES, Optional.of(new RobotJourney.Sampling(WORK, BYTES))));
        var opened = standardOpen(host, target, WORK, BYTES);
        require(opened.status() == MissionStatus.READY, "Standard journey " + opened.status());
        return opened.journey().orElseThrow();
    }

    private enum Fault { LOST, STALE, REFUSED, TAKEOVER }

    private static final class Actuator implements RobotJourney.Target {
        Fault fault;
        final Host host;
        final long[] times;
        final RuntimeException lost = new IllegalStateException("lost after application");
        Receipt last;
        int submitted, reconciled;
        boolean loseFirst;
        List<Evidence> trace;

        Actuator(Host host, long[] times) {
            this.host = host;
            this.times = times;
        }
        @Override public Receipt submit(Command command, Optional<SampleResult> samples,
                                        QueryContext context) {
            require(context.consume(1), "Physical grant");
            return dispatch(command, samples);
        }
        Receipt dispatch(Command command, Optional<SampleResult> samples) {
            if (++submitted == 1)
                times[0] = System.nanoTime();
            require(command.sequence() == submitted &&
                        samples.isPresent() == (command.kind() == CommandKind.ADVANCE),
                    "One submission per identity with samples only for advances");
            if (fault == Fault.STALE)
                host.body.revise();
            last = fault == Fault.REFUSED
                       ? new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                                     Issue.DECLINED, Status.READY, Optional.of(host.body.current))
                       : host.body.apply(
                             command, samples.map(s -> s.references().orElseThrow()).orElse(null));
            if (times[1] == 0 && host.body.current.state().position().x() != 0)
                times[1] = System.nanoTime();
            if (trace != null)
                trace.add(evidence(host, command, last));
            if (loseFirst && submitted == 1)
                throw lost;
            if (fault == Fault.LOST && submitted == 1)
                return new Receipt(command.execution(), command.sequence(), Disposition.UNKNOWN,
                                   Issue.NONE, Status.READY, Optional.empty());
            return last;
        }
        @Override public Receipt reconcile(Revision execution, long sequence, QueryContext context) {
            require(context.consume(1), "Reconciliation grant");
            return resolve(execution, sequence);
        }
        Receipt resolve(Revision execution, long sequence) {
            require(last.execution().equals(execution) && last.sequence() == sequence,
                    "Reconcile the exact pending effect");
            ++reconciled;
            return last;
        }
    }

    private static void runStandard(RobotJourney journey, Host host, int start) {
        for (int i = start; i < MAX_POLLS + MAX_COMMANDS && !journey.finished(); ++i) {
            var result = journey.tick(i, host.body.current, STEP, WORK);
            require(result.status() == MissionStatus.READY && result.command().isEmpty() &&
                        result.cause().isEmpty(), "Unexpected automatic step");
        }
        require(journey.finished(), "Journey exceeds tick bound");
    }

    private static void explicitJourney(Host host, List<Evidence> trace, long[] times) {
        explicitJourney(host, trace, times, false);
    }

    private static byte[] explicitJourney(Host host, List<Evidence> trace, long[] times, boolean record) {
        return explicitJourney(host, trace, times, record, null);
    }

    static void calibrated(Mode mode) {
        explicitJourney(new Host(500, false), null, new long[2], false, mode);
    }

    private static byte[] explicitJourney(Host host, List<Evidence> trace, long[] times,
                                          boolean record, Mode mode) {
        try (var journey = standardReady(host, null);
             var calibration = mode == null ? null : new JniCalibrationContract.Run(mode)) {
            if (record)
                require(journey.startRecording(SCENE, TRACE_LIMITS) == RobotTrace.Status.READY, "Capture");
            for (int tick = 0; tick < MAX_POLLS + MAX_COMMANDS && !journey.finished(); ++tick) {
                var result = journey.tick(tick, host.body.current, STEP, WORK);
                if (result.status() != MissionStatus.READY || result.cause().isPresent())
                    throw new AssertionError("Explicit tick " + result);
                if (result.command().isEmpty())
                    continue;
                var command = result.command().orElseThrow();
                if (times[0] == 0)
                    times[0] = System.nanoTime();
                if (trace != null)
                    require(journey.pendingMovement().orElseThrow().equals(command), "One pending identity");
                var refs = command.kind() == CommandKind.ADVANCE
                    ? journey.samplePending(command.sequence(), host.body.current.source(), WORK, BYTES)
                          .references().orElseThrow()
                    : null;
                var receipt = host.body.apply(command, refs);
                var update = journey.receiveMovement(receipt, WORK);
                require(update.status() == MissionStatus.READY, "Standard receipt");
                if (calibration != null && refs != null)
                    calibration.observe(command, refs, receipt, update.report().orElseThrow().event());
                if (times[1] == 0 && host.body.current.state().position().x() != 0)
                    times[1] = System.nanoTime();
                if (trace != null)
                    trace.add(evidence(host, command, receipt));
            }
            require(journey.phase() == RobotJourney.Phase.ARRIVED && journey.finished() &&
                        journey.failure() == MissionStatus.READY &&
                        journey.navigation().orElseThrow().execution().orElseThrow().arrival()
                            .orElseThrow().equals(host.body.current), "Retained real arrival");
            if (calibration != null)
                calibration.verify();
            if (!record)
                return null;
            var capture = journey.capture();
            require(capture.status() == RobotTrace.Status.COMPLETE, "Capture " + capture.status());
            return capture.bytes();
        }
    }

    private static void standard() {
        var host = new Host(500, false);
        var trace = new ArrayList<Evidence>();
        explicitJourney(host, trace, new long[2]);
        var automatic = new Host(500, false);
        automatic.timed = true;
        var actuator = new Actuator(automatic, new long[2]);
        actuator.trace = new ArrayList<>();
        try (var journey = standardReady(automatic, actuator)) {
            runStandard(journey, automatic, 0);
            require(journey.phase() == RobotJourney.Phase.ARRIVED && trace.equals(actuator.trace),
                    "Automatic and explicit journeys agree on every frame and full receipt");
            var frame = journey.navigation().orElseThrow().frame().orElseThrow();
            require(frame.steps() <= 1 && frame.workLimit() == WORK &&
                        frame.limits().maximumElapsedNanos() == 1_000_000_000L,
                    "one-step session keeps the original planning quota");
        }
        printTrace(trace);
    }

    private static void standardStop() {
        for (boolean moving : new boolean[] {false, true}) {
            var host = new Host(501, false);
            var actuator = new Actuator(host, new long[2]);
            try (var journey = standardReady(host, actuator)) {
                int tick = 0;
                if (moving) {
                    while (actuator.times[1] == 0 && tick < MAX_POLLS)
                        journey.tick(tick++, host.body.current, STEP, WORK);
                    require(actuator.times[1] != 0, "Motion observed");
                }
                journey.cancel();
                runStandard(journey, host, tick);
                require(journey.phase() == RobotJourney.Phase.CANCELLED && host.body.current.owner().isEmpty(),
                        "Confirmed cancellation");
                if (moving) {
                    try (var proof = journey.stopped(new NavigationStop.Limits(BYTES, BYTES)).orElseThrow()) {
                        require(proof.info().observation().equals(host.body.current), "Stop survives settlement");
                    }
                } else
                    require(actuator.submitted == 0, "No effect before admission");
            }
        }
    }

    private static void standardReceipts() {
        var host = new Host(502, false);
        var actuator = new Actuator(host, new long[2]);
        actuator.loseFirst = true;
        try (var journey = standardReady(host, actuator)) {
            int tick = 0;
            while (tick < MAX_POLLS) {
                var result = journey.tick(tick++, host.body.current, STEP, WORK);
                if (actuator.submitted == 0)
                    continue;
                require(result.status() == MissionStatus.CALLBACK_FAILURE &&
                            result.cause().orElseThrow() == actuator.lost &&
                            result.phase() == RobotJourney.Phase.RECONCILING &&
                            journey.pendingMovement().isPresent(), "Lost receipt retains cause and owner");
                break;
            }
            try {
                journey.close();
                throw new AssertionError("Premature close");
            } catch (IllegalStateException expected) {
                require(!journey.finished(), "Owner survives refused close");
            }
            journey.tick(tick++, host.body.current, STEP, WORK);
            require(actuator.reconciled == 1 && actuator.submitted == 1 &&
                        journey.pendingMovement().isEmpty(), "One reconciliation without resubmission");
            require(journey.receiveMovement(actuator.last, WORK).status() != MissionStatus.READY,
                    "Duplicate receipt rejected");
            runStandard(journey, host, tick);
            require(journey.phase() == RobotJourney.Phase.ARRIVED && actuator.reconciled == 1,
                    "Arrival after lost reply");
        }
    }

    private static void standardResources() {
        var host = new Host(503, false);
        require(standardOpen(host, Optional.empty(), 0, BYTES).status() == MissionStatus.WORK_LIMIT,
                "Bounded opening work");
        require(standardOpen(host, Optional.empty(), WORK, 0).journey().isEmpty(),
                "Plan quota enforced");
        host.waiting = true;
        try (var journey = standardReady(host, new Actuator(host, new long[2]))) {
            int tick = 0;
            while (tick < MAX_POLLS && host.resolutions == 0) {
                var result = journey.tick(tick++, host.body.current, STEP, WORK);
                if (host.resolutions != 0)
                    require(result.status() == MissionStatus.WAITING_FOR_OBSERVATION,
                            "Unavailable input is retryable");
            }
            require(host.resolutions == 1 && host.body.effects == 0, "No effect while waiting");
            host.waiting = false;
            runStandard(journey, host, tick);
            require(journey.phase() == RobotJourney.Phase.ARRIVED, "Recovery from missing input");
        }
    }

    private static void standardRefusal() {
        var host = new Host(507, false);
        host.failure = new IllegalArgumentException("Unresolvable destination");
        try (var journey = standardReady(host, null)) {
            int tick = 0;
            while (tick < MAX_POLLS) {
                var result = journey.tick(tick++, host.body.current, STEP, WORK);
                if (host.resolutions == 0)
                    continue;
                require(result.status() == MissionStatus.CALLBACK_FAILURE &&
                            result.cause().orElseThrow() == host.failure && result.command().isEmpty(),
                        "Keep the original resolution failure");
                break;
            }
            journey.cancel();
            for (; tick < MAX_POLLS && !journey.finished(); ++tick)
                journey.tick(tick, host.body.current, STEP, WORK);
            require(host.resolutions == 1 && journey.finished() &&
                        journey.phase() != RobotJourney.Phase.ARRIVED && host.body.effects == 0,
                    "No false arrival or unauthorized retry");
        }
    }

    private static void standardIsolation() {
        var a = new Host(504, true);
        var b = new Host(505, false, BODY + 1);
        try (var first = standardReady(a, new Actuator(a, new long[2]));
             var second = standardReady(b, new Actuator(b, new long[2]))) {
            first.tick(0, a.body.current, STEP, WORK);
            second.cancel();
            runStandard(second, b, 0);
            runStandard(first, a, 1);
            require(first.phase() == RobotJourney.Phase.ARRIVED && a.permissions > 0 &&
                        second.phase() == RobotJourney.Phase.CANCELLED && b.body.effects == 0,
                    "Independent control and following policy");
        }
    }

    private static void measureStandard(Host host, long[] times) {
        try (var journey = standardReady(host, new Actuator(host, times))) {
            runStandard(journey, host, 0);
            require(journey.phase() == RobotJourney.Phase.ARRIVED &&
                        journey.navigation().orElseThrow().execution().orElseThrow().arrival().isPresent(),
                    "Confirmed automatic arrival");
        }
    }

    private static void measureManual(Host host, long[] times) {
        try (var robot = ready(host, 800)) {
            start(robot);
            admit(robot);
            for (int i = 0; i < MAX_COMMANDS; ++i) {
                var proposal = robot.proposeMovement(host.body.current, STEP, WORK);
                var next = proposal.proposal().orElseThrow().command().orElseThrow();
                if (i == 0)
                    times[0] = System.nanoTime();
                var refs = next.kind() == CommandKind.ADVANCE
                    ? robot.samplePending(next.sequence(), host.body.current.source(), WORK, BYTES)
                          .references().orElseThrow()
                    : null;
                var receipt = host.body.apply(next, refs);
                if (times[1] == 0 && host.body.current.state().position().x() != 0)
                    times[1] = System.nanoTime();
                require(robot.receiveMovement(receipt, WORK).status() == MissionStatus.READY,
                        "bench receipt");
                if (settleArrival(robot, host))
                    return;
            }
        }
        throw new AssertionError("manual journey exceeded the command limit");
    }

    private static final RobotTrace.Limits TRACE_LIMITS = new RobotTrace.Limits(32768, 8);
    private static final RobotTrace.Scenario SCENE = new RobotTrace.Scenario(
        new Revision(2, 1), new Revision(12, 1), WORLD, BODY, 1, 1,
        "rgn.lpastar spatial 20 100 100 10 2 1 3 step .125 driver exact".getBytes(US_ASCII),
        "empty chain 0 1 2 unit-x state 8 graph 900 1 goal 17".getBytes(US_ASCII));

    private static RobotTrace.Report replay(Host host, byte[] bytes, RobotTrace.Scenario expected,
                                            long budget, RobotTrace.Restore restore) {
        var input = new RobotTrace.Replay(bytes, expected, TRACE_LIMITS, budget, restore);
        var limits = new RobotJourney.Limits(limits(BYTES), BYTES, BYTES, BYTES);
        var result = withBuilder(host, 800, b -> b.replayTo(GOAL, limits, WORK, 0, input));
        require(host.body.effects == 0, "Offline replay never actuates");
        return result;
    }

    private static RobotTrace.Restore restore(Host host) {
        return (now, observation, step, events) -> {
            host.body.current = observation;
            if (events.length == 1 && events[0] == MANUAL && !host.waiting)
                return Optional.of(new RobotTrace.Restored(true, Optional.empty()));
            if (events.length != 0) {
                require(events.length == 1 && events[0] == 1 && host.waiting, "Unknown event");
                host.waiting = false;
            }
            return Optional.of(new RobotTrace.Restored());
        };
    }

    private static byte[] record() {
        return explicitJourney(new Host(500, false), null, new long[2], true);
    }

    private static final byte MANUAL = 2;

    private static List<Evidence> controlLoss(Fault fault, boolean automatic) {
        var host = new Host(500, false);
        var target = new Actuator(host, new long[2]);
        target.fault = fault;
        target.trace = new ArrayList<>();
        try (var journey = standardReady(host, automatic ? target : null)) {
            if (!automatic)
                require(journey.startRecording(SCENE, TRACE_LIMITS) == RobotTrace.Status.READY,
                        "Capture explicit control loss");
            boolean cancelled = false;
            for (int tick = 0; tick < MAX_POLLS && !journey.finished(); ++tick) {
                boolean manual = fault == Fault.TAKEOVER && target.submitted == 2 && !cancelled;
                if (manual) {
                    require(host.body.current.owner().isPresent() && host.body.current.time() > 0,
                            "Transfer during observed motion");
                    journey.cancel();
                    cancelled = true;
                }
                var result = !automatic && manual
                                 ? journey.tickRecorded(tick, host.body.current, STEP, WORK,
                                                        Optional.empty(), new byte[] {MANUAL})
                                 : journey.tick(tick, host.body.current, STEP, WORK);
                require(result.cause().isEmpty() &&
                            (result.status() == MissionStatus.READY || journey.finished()),
                        "Fault poll " + result);
                if (automatic || journey.pendingMovement().isEmpty())
                    continue;
                var pending = journey.pendingMovement().orElseThrow();
                Receipt receipt;
                if (result.command().isPresent()) {
                    require(result.command().orElseThrow().equals(pending), "Pending proposal");
                    var samples =
                        pending.kind() == CommandKind.ADVANCE
                            ? Optional.of(journey.samplePending(
                                  pending.sequence(), host.body.current.source(), WORK, BYTES))
                            : Optional.<SampleResult>empty();
                    receipt = target.dispatch(pending, samples);
                } else {
                    receipt = target.resolve(pending.execution(), pending.sequence());
                }
                require(journey.receiveMovement(receipt, WORK).status() == MissionStatus.READY,
                        "Settle the same identity");
            }
            require(journey.finished() && journey.pendingMovement().isEmpty() &&
                        host.body.current.owner().isEmpty(),
                    "Terminal journey without authority");
            var proof = journey.navigation().orElseThrow().execution().orElseThrow().arrival();
            require(proof.isPresent() == (fault == Fault.LOST), "Only a recovered trip may arrive");
            switch (fault) {
            case LOST ->
                require(journey.phase() == RobotJourney.Phase.ARRIVED && target.reconciled == 1 &&
                            host.body.effects == 18 && target.submitted == 18 &&
                            proof.orElseThrow().equals(host.body.current),
                        "Lost after one physical effect");
            case REFUSED, STALE ->
                require(journey.phase() == RobotJourney.Phase.FAILED && target.submitted == 1 &&
                            target.reconciled == 0 && host.body.effects == 0 &&
                            target.last.disposition() == Disposition.DECLINED &&
                            (fault == Fault.STALE ? target.last.movement() == Status.STALE
                                                  : target.last.issue() == Issue.DECLINED),
                        "A refused begin cannot produce motion");
            case TAKEOVER -> {
                require(journey.phase() == RobotJourney.Phase.CANCELLED && target.submitted == 3 &&
                            target.trace.getLast().frame().kind() == CommandKind.INTERRUPT &&
                            host.body.current.state().velocity().equals(ZERO),
                        "Physical brake");
                try (var stop =
                         journey.stopped(new NavigationStop.Limits(BYTES, BYTES)).orElseThrow()) {
                    require(stop.info().observation().equals(host.body.current), "Confirmed stop");
                }
            }
            }
            if (!automatic) {
                var capture = journey.capture();
                require(capture.status() == RobotTrace.Status.COMPLETE, "Complete fault capture");
                var isolated = new Host(500, false);
                var report = replay(isolated, capture.bytes(), SCENE, 64 * WORK, restore(isolated));
                require(report.status() == RobotTrace.Status.COMPLETE &&
                            report.receipts() == target.submitted + target.reconciled,
                        "Fault replay " + fault + " " + report);
            }
            return target.trace;
        }
    }

    private static void controlLoss() {
        for (var fault : Fault.values())
            require(controlLoss(fault, false).equals(controlLoss(fault, true)),
                    "Same commands and receipts through both drivers " + fault);
    }

    private static void traceRoundTrip() {
        var bytes = record();
        var header = RobotTrace.inspect(bytes, bytes.length);
        var scenario = header.scenario().orElseThrow();
        require(header.status() == RobotTrace.Status.READY && scenario.body() == BODY &&
                    scenario.world().equals(WORLD) && Arrays.equals(scenario.geometry(), SCENE.geometry()) &&
                    Arrays.equals(scenario.configuration(), SCENE.configuration()), "Header round trip");
        var host = new Host(500, false);
        var result = replay(host, bytes, SCENE, 64 * WORK, restore(host));
        require(result.status() == RobotTrace.Status.COMPLETE && result.receipts() == 18 &&
                    result.work() > 0 && result.work() <= 64 * WORK && result.cause().isEmpty(),
                "Replay " + result);
        require(Arrays.equals(bytes, record()), "Repeatable bytes");
        System.out.println("Replay " + result + " bytes " + bytes.length);
    }

    private static void traceLimits() {
        var bytes = record();
        require(RobotTrace.inspect(bytes, bytes.length - 1).status() == RobotTrace.Status.BYTE_LIMIT,
                "Refuse before buffer allocation");
        var host = new Host(500, false);
        var limited = replay(host, bytes, SCENE, 0, restore(host));
        require(limited.status() == RobotTrace.Status.WORK_LIMIT && limited.record() == 1 &&
                    limited.work() == 0 && limited.receipts() == 0, "First work refusal " + limited);
        var partial = replay(host, Arrays.copyOf(bytes, bytes.length - 1), SCENE, 64 * WORK, restore(host));
        require(partial.status() == RobotTrace.Status.MISSING_DATA, "Incomplete terminal " + partial);
        bytes[8]++;
        require(RobotTrace.inspect(bytes, bytes.length).status() == RobotTrace.Status.UNSUPPORTED_VERSION &&
                    replay(host, bytes, SCENE, 64 * WORK, restore(host)).status() ==
                        RobotTrace.Status.UNSUPPORTED_VERSION, "Unsupported version");
    }

    private static void traceFaults() {
        var bytes = record();
        var host = new Host(500, false);
        var fault = new IllegalStateException("missing input");
        var failure = replay(host, bytes, SCENE, 64 * WORK, (n, o, s, e) -> { throw fault; });
        require(failure.status() == RobotTrace.Status.MISSING_DATA && failure.record() == 1 &&
                    failure.cause().orElseThrow() == fault, "Preserve first host cause " + failure);
        var absent = replay(host, bytes, SCENE, 64 * WORK, (n, o, s, e) -> Optional.empty());
        require(absent.status() == RobotTrace.Status.MISSING_DATA && absent.record() == 1 &&
                    absent.receipts() == 0, "Unrecoverable event " + absent);
        var changed = new Host(501, false);
        var mismatch = replay(changed, bytes, SCENE, 64 * WORK, restore(changed));
        require(mismatch.status() == RobotTrace.Status.COMMAND_MISMATCH && mismatch.receipts() == 0,
                "Different execution must stop before first receipt " + mismatch);
        var wrong = new RobotTrace.Scenario(SCENE.schema(), SCENE.profile(), WORLD, BODY,
                                            Math.nextUp(1.0), 1, SCENE.configuration(), SCENE.geometry());
        var units = replay(host, bytes, wrong, 64 * WORK, restore(host));
        require(units.status() == RobotTrace.Status.SCENARIO_MISMATCH && units.record() == 0,
                "One ULP changes the unit " + units);
    }

    private static void traceLifecycle() {
        for (int test = 0; test < 3; test++) {
            var host = new Host(500, false);
            try (var journey = standardReady(host, null)) {
                require(journey.startRecording(SCENE, new RobotTrace.Limits(1, 0)) ==
                            RobotTrace.Status.BYTE_LIMIT, "Cannot retain scenario");
                require(journey.startRecording(SCENE, TRACE_LIMITS) == RobotTrace.Status.READY,
                        "Retry unopened capture");
                if (test == 0)
                    journey.missingTraceInput();
                journey.tickRecorded(0, host.body.current, STEP, WORK, Optional.empty(),
                                     test == 1 ? new byte[9] : new byte[] {1});
                require(journey.capture().status() == (test == 2 ? RobotTrace.Status.READY :
                            RobotTrace.Status.MISSING_DATA), "Event limit and manual gaps");
                journey.cancel();
                runStandard(journey, host, 1);
                require(journey.phase() == RobotJourney.Phase.CANCELLED, "Settlement survives gap");
            }
        }
    }

    private static void replayNative(Path path, String fault) throws Exception {
        byte[] bytes = Files.readAllBytes(path);
        var expected = new RobotTrace.Scenario(new Revision(1, 1), new Revision(61, 1), WORLD, 1, 1, 1,
            ("rgn.lpastar 128 128 8388608 1048576 1e-07 1e-07 128 4194304 1048576 " +
             "1e-06 1e-06 1e-06 0.125 65536 1048576 1048576 128 cubic-spatial-no-support " +
             "4 1 20 100 100 10 2 1 3 force-free-space 2 1000 20 20 1e-07 1e-07 1e-07 65536 1e-07 ")
                .getBytes(US_ASCII),
            ("32 1 -132 zero-gravity half 0.2 0.5 0.2 empty chain 22 1 0 1 2 unit-x " +
             "graph 900 1 request 17 1 goal 17 ").getBytes(US_ASCII));
        var host = flight(500);
        var result = replay(host, bytes, expected, 5_000_000_000L, restore(host));
        int receipts = switch (fault) {
            case "lost" -> 19;
            case "stale", "refused" -> 1;
            case "takeover" -> 4;
            case "" -> 18;
            default -> throw new IllegalArgumentException(fault);
        };
        require(!host.waiting && result.status() == RobotTrace.Status.COMPLETE &&
                    (fault.isEmpty() ? result.record() == 44 : result.record() > 0) &&
                    result.receipts() == receipts,
                "Native flight " + fault + " " + result);
        if (fault.equals("takeover")) {
            var missed = flight(500);
            var events = restore(missed);
            var omitted =
                replay(missed, bytes, expected, 5_000_000_000L,
                       (now, observation, step, input)
                           -> events.beforeTick(
                               now, observation, step,
                               input.length == 1 && input[0] == MANUAL ? new byte[0] : input));
            require(omitted.status() == RobotTrace.Status.DECISION_MISMATCH &&
                        omitted.receipts() == 2,
                    "Unobserved manual takeover " + omitted);
        }
        System.out.println("Native flight " + result);
        var changed = flight(501);
        var mismatch = replay(changed, bytes, expected, 5_000_000_000L, restore(changed));
        require(mismatch.status() == RobotTrace.Status.COMMAND_MISMATCH &&
                    mismatch.record() == 7 && mismatch.receipts() == 0, "First flight command " + mismatch);
        var cancelled = flight(500);
        var decision = replay(cancelled, bytes, expected, 5_000_000_000L,
            (n, o, s, e) -> Optional.of(new RobotTrace.Restored(true, Optional.empty())));
        require(decision.status() == RobotTrace.Status.DECISION_MISMATCH &&
                    decision.record() == 1 && decision.receipts() == 0, "First decision " + decision);
    }

    private static Host flight(long execution) {
        var host = new Host(execution, false, 1);
        host.waiting = true;
        host.profile = JniMovementSourceContract::flightProfile;
        host.stateAt = x -> new State(new Vec3(32 + x, 0, 0), new Vec3(1, 0, 0), OptionalLong.empty(), 0);
        return host;
    }

    private static void measure(String mode, int warmup, int count) {
        require(warmup >= 0 && count > 0, "positive benchmark count");
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        long id = Thread.currentThread().threadId();
        for (int i = -warmup; i < count; ++i) {
            var host = new Host(500, false);
            var times = new long[2];
            long bytes = bean.getThreadAllocatedBytes(id), cpu = bean.getCurrentThreadCpuTime();
            long start = System.nanoTime();
            switch (mode) {
                case "measure-standard" -> measureStandard(host, times);
                case "measure-manual" -> measureManual(host, times);
                case "measure-explicit" -> explicitJourney(host, null, times);
                case "measure-aggregate" -> explicitJourney(host, null, times, false, Mode.AGGREGATE);
                case "measure-detail" -> explicitJourney(host, null, times, false, Mode.DETAIL);
                case "measure-recorded" -> explicitJourney(host, null, times, true);
                default -> throw new IllegalArgumentException(mode);
            }
            long elapsed = System.nanoTime() - start;
            cpu = bean.getCurrentThreadCpuTime() - cpu;
            bytes = bean.getThreadAllocatedBytes(id) - bytes;
            require(times[0] > start && times[1] > times[0] && host.body.current.owner().isEmpty()
                        && Math.abs(host.body.current.state().position().x() - 2) < 1e-6,
                    "benchmark requires observed motion, arrival and release");
            if (i >= 0)
                System.out.println("sample " + (times[0] - start) + " " + (times[1] - start) + " "
                                   + elapsed + " " + cpu + " " + bytes + " " + host.validations);
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3 && !args[1].equals("replay-native"))
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        if ((args.length == 3 || args.length == 4) && args[1].equals("replay-native")) {
            replayNative(Path.of(args[2]), args.length == 4 ? args[3] : "");
            return;
        }
        if (args.length == 4 && args[1].startsWith("measure-")) {
            measure(args[1], Integer.parseInt(args[2]), Integer.parseInt(args[3]));
            return;
        }
        var category = args[args.length - 1];
        switch (category) {
            case "standard" -> standard();
            case "traceRoundTrip" -> traceRoundTrip();
            case "controlLoss" -> controlLoss();
            case "traceLimits" -> traceLimits();
            case "traceFaults" -> traceFaults();
            case "traceLifecycle" -> traceLifecycle();
            case "standardStop" -> standardStop();
            case "standardReceipts" -> standardReceipts();
            case "standardResources" -> {
                standardResources();
                standardRefusal();
            }
            case "standardIsolation" -> standardIsolation();
            case "journey" -> journey();
            case "interruption" -> interruption();
            case "following" -> following();
            case "resources" -> resources();
            case "isolation" -> isolation();
            default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI mission Robot " + category + " passed");
    }
}
