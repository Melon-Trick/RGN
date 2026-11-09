// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.dsl.GroundNavigation.World;
import rgn.dsl.GroundNavigation;
import rgn.dsl.GroundProfile;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.PoseRequest;
import rgn.motion.following.OrientedFollowing.PoseSample;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing.Admission;
import rgn.motion.following.PathFollowing.Guide;
import rgn.motion.following.PathFollowing.Permissions;
import rgn.motion.following.PathFollowing.Request;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundProfileHandle.NamedMove;
import rgn.navigation.ground.GroundProfileHandle.SetupLimits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ParityTrace.check;
import static rgn.ParityTrace.units;

public final class GroundParityContract {
    private static final Revision EXECUTION = new Revision(5, 1);
    private static final Revision FACING_FRAME = new Revision(112, 1);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final double STEP = .125;

    private GroundParityContract() {}

    private record Scenario(String name, String selection, double bodyTop, double goal, double generationDistance,
                            double maximumDuration, long setupWork, long attemptWork, Status expected) {
        static Scenario read(String line) {
            var values = line.split("\\s+");
            check(values.length == 9, "fixture fields");
            return new Scenario(values[0], values[1], Double.parseDouble(values[2]), Double.parseDouble(values[3]),
                Double.parseDouble(values[4]), Double.parseDouble(values[5]), Long.parseLong(values[6]),
                Long.parseLong(values[7]), Status.valueOf(values[8]));
        }

        boolean following() {
            return name.equals("follow");
        }
    }

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        var corpus = Path.of(args[2]);
        var actual = ParityTrace.scenarios(corpus).stream().map(line -> run(planner, Scenario.read(line))).toList();
        ParityTrace.compare(args[1], corpus, actual);
    }

    private static String run(GroundPlanner planner, Scenario scenario) {
        var request = GroundContract.request(12, 1024, scenario.attemptWork(), scenario.generationDistance(),
            scenario.maximumDuration());
        var terminal = new State(new Vec3(scenario.goal(), request.goal().position().y(), 0),
            request.goal().velocity(), request.goal().support(), request.goal().hostState());
        var strategy = SessionParity.strategy(scenario.name());
        if (strategy != null) {
            return repair(planner, scenario, request, terminal, strategy);
        }
        if (scenario.name().equals("look-proof-loss")) {
            return oriented(planner, scenario, request, terminal);
        }
        var catalogue = List.of(new NamedMove("surface", request.moves().getFirst()));
        var host = new GroundContract.Host(scenario.bodyTop());
        var setup = new SetupLimits(scenario.setupWork(), 1024, 32, 4096, 4096);
        var builder = GroundProfile.profile().movements(catalogue, List.of(scenario.selection()))
            .routing(request.settings()).limits(request.limits());
        if (scenario.following()) {
            var options = FollowingContract.options(true);
            builder.smoothing(options.smoothing()).following(options.following());
        }
        try (var profile = builder.resolve(planner, new Revision(110, 1), new Revision(111, 1), setup);
             var plan = new GroundNavigation(planner).agent(request.body()).usingProfile(profile)
                 .in(new World(request.world(), request.mesh(), request.gravity()))
                 .from(request.start()).goal(terminal).open(request.request(), host)) {
            check(profile.setupWork() > 0 && profile.setupWork() <= setup.work(), "setup work bound");
            profile.close();
            var report = scenario.expected() == Status.CANCELLED ? plan.cancel() : plan.report();
            for (int slice = 0; report.status() == Status.PLANNING && slice < 1024; ++slice) {
                report = plan.advance(8);
            }
            check(report.status() == scenario.expected() && report.work() <= scenario.attemptWork(), "plan outcome");
            var trace = new StringBuilder(prefix(scenario, report.status(), host));
            if (report.status() == Status.READY) {
                var phase = plan.phase(0).orElseThrow();
                var last = plan.phase(report.phases() - 1).orElseThrow();
                check((scenario.following() ? report.phases() >= 3 : report.phases() == 1)
                    && phase.initial().equals(request.start()) && last.terminal().equals(terminal),
                    "published phase endpoints");
                trace.append(' ').append(report.phases()).append(' ').append(phase.model().identity()).append(' ')
                    .append(phase.model().revision()).append(' ').append(units(last.terminal().position().x()))
                    .append(' ').append(units(report.cost())).append(' ').append(units(report.duration()));
                var execution = scenario.following() ? admitFollowed(plan, trace) : plan.admit(EXECUTION);
                observeStop(plan, execution, request, trace, null);
                trace.append(' ').append(host.validations());
            } else {
                check(report.phases() == 0 && plan.phase(0).isEmpty(), "no phase on terminal refusal");
            }
            return trace.toString();
        } catch (PlanningException error) {
            var status = error.report().status();
            check((status == Status.INVALID || status == Status.WORK_LIMIT) && status == scenario.expected()
                && host.samples() == 0 && host.validations() == 0, "setup or opening refusal " + error);
            return prefix(scenario, status, host);
        }
    }

    private static String oriented(GroundPlanner planner, Scenario scenario, GroundRequest request, State terminal) {
        var physical = new GroundContract.Host(scenario.bodyTop());
        var pose = new PoseHost(physical);
        var caps = request.limits();
        var settings = request.settings();
        var setup = new NavigationProfile.SetupLimits(scenario.setupWork(), 4096, 1, 32, 4096, 4096);
        var limits = new NavigationProfile.Limits(caps.searchStates(), caps.queueEntries(), caps.searchBytes(),
            caps.pathBytes(), caps.checkBytes(), caps.sequencePhases(), caps.sequenceScratchBytes(),
            caps.sequenceBytes(), caps.samplingBytes());
        var following = new PathFollowing.Settings("rgn.seek", 1, 64, List.of(.5),
            new PathFollowing.VelocityLimits(3, 8, 0, 1, OptionalDouble.empty(), 2, 65_536),
            new PathFollowing.Limits(2, 4, 8, 1, 32, 65_536, 0, 65_536, 65_536, 4096));
        var axes = new OrientedFollowing.Axes(null, null, "rgn.face-target",
            OrientedFollowing.FacingTarget.INDEPENDENT, null, UP, null, null, null, OptionalDouble.empty(),
            new Steering.FacingSettings(2, 3, 12));
        try (var profile = NavigationProfile.profile().routing(settings.strategy())
                .execution(new PreparationSettings(settings.positionError(), settings.velocityError(),
                    settings.timeError(), settings.maximumStep()))
                .limits(limits).movements(List.of(new NavigationProfile.NamedMove("surface",
                    request.moves().getFirst(), OptionalDouble.empty(), true)), List.of(scenario.selection()))
                .orientedFollowing(new OrientedFollowing.Policy(following, axes, FACING_FRAME, null))
                .resolve(new Revision(110, 1), new Revision(111, 1), setup);
             var plan = new GroundNavigation(planner).agent(request.body()).usingProfile(profile,
                    new NavigationProfile.GroundSource(settings.edgeSpacing(), settings.projectionDistance(),
                        caps.sourceStates(), caps.sourceBytes()))
                .in(new World(request.world(), request.mesh(), request.gravity())).from(request.start()).goal(terminal)
                .openOriented(request.request(), physical, GroundRequest.AttemptLimits.from(caps),
                    new Binding(FACING_FRAME, pose, pose::sample, 4096))) {
            profile.close();
            var report = plan.report();
            for (int slice = 0; report.status() == Status.PLANNING && slice < 1024; ++slice) {
                report = plan.advance(8);
            }
            check(report.status() == Status.READY && report.phases() >= 3, "oriented guide");
            var phase = plan.phase(0).orElseThrow();
            var last = plan.phase(report.phases() - 1).orElseThrow();
            check(phase.initial().equals(request.start()) && last.terminal().equals(terminal), "oriented anchors");
            var trace = new StringBuilder(prefix(scenario, report.status(), physical));
            trace.append(' ').append(report.phases()).append(' ').append(phase.model().identity())
                .append(' ').append(phase.model().revision()).append(' ').append(units(last.terminal().position().x()))
                .append(' ').append(units(report.cost())).append(' ').append(units(report.duration()));
            var admission = plan.follow(followRequest(plan.followingGuide().orElseThrow(),
                new Revision(66, 1), new Revision(67, 1), 65_536));
            check(admission.committed() && admission.status() == Status.READY, "oriented admission " + admission);
            observeStop(plan, admission.execution().orElseThrow(), request, trace, pose);
            return trace.toString();
        }
    }

    private static long poseAt(State initial, State terminal, double duration, double time) {
        long from = initial.hostState();
        return Math.round(from + (terminal.hostState() - from) * time / duration);
    }

    private static final class PoseHost implements OrientedFollowing.Host {
        private final GroundContract.Host physical;
        private boolean revoked;

        PoseHost(GroundContract.Host physical) {
            this.physical = physical;
        }

        @Override
        public OrientedFollowing.Observed observe(Observation body, long available) {
            var p = body.state().position();
            var target = new Steering.Target(new Vec3(p.x() + 3, p.y(), p.z()), null);
            double yaw = body.state().hostState() / 1_000_000.0;
            var facing = new Steering.FacingObservation(new Vec3(Math.sin(yaw), 0, Math.cos(yaw)), REST,
                new Steering.Epoch(FACING_FRAME, body.time()), UP);
            return new OrientedFollowing.Observed(Status.READY, new OrientedFollowing.Snapshot(
                body.body(), body.source(), body.version(), facing, target, target, null), 1);
        }

        @Override
        public SteeringPhase.Endpoint resolve(SteeringPhase.Locomotion input, State guide, long available) {
            long yaw = input.observed().state().hostState() + units(input.angularVelocity().orElseThrow().y()
                * input.duration() / 2);
            return new SteeringPhase.Endpoint(Status.READY,
                new State(guide.position(), input.velocity().orElseThrow(), guide.support(), yaw), 1);
        }

        @Override
        public SteeringPhase.Proof validate(SteeringPhase.Locomotion input, MovementPhase phase,
                                            SteeringPhase.Trajectory trajectory, long available) {
            var bounds = trajectory.bounds(0, phase.duration()).value().orElseThrow();
            var proof = physical.validate(input.observed().body(), phase, bounds, available);
            return new SteeringPhase.Proof(proof.status(), input.observed().source(),
                SteeringPhase.Coverage.WHOLE_MOVEMENT, proof.work());
        }

        PoseSample sample(PoseRequest request, double time, long available) {
            return revoked ? new PoseSample(Status.STALE, 0, 1) : new PoseSample(Status.READY,
                poseAt(request.initial(), request.terminal(), request.duration(), time), 1);
        }
    }

    private static String repair(GroundPlanner planner, Scenario scenario, GroundRequest request, State terminal,
                                 IncrementalStrategy strategy) {
        var caps = request.limits();
        var settings = request.settings();
        var profileCaps = new NavigationProfile.Limits(caps.searchStates(), caps.queueEntries(), caps.searchBytes(),
            caps.pathBytes(), caps.checkBytes(), caps.sequencePhases(), caps.sequenceScratchBytes(),
            caps.sequenceBytes(), caps.samplingBytes());
        var setup = new NavigationProfile.SetupLimits(scenario.setupWork(), 1024, 1, 32, 4096, 4096);
        var initial = new GroundContract.Host(scenario.bodyTop());
        var live = new GroundContract.Host(scenario.bodyTop());
        var blocked = new GroundContract.Host(1);
        var reopened = new GroundContract.Host(scenario.bodyTop());
        var source = new NavigationProfile.GroundSource(settings.edgeSpacing(), settings.projectionDistance(),
            128, caps.sourceBytes());
        try (var profile = NavigationProfile.profile().routing(settings.strategy())
                .execution(new PreparationSettings(settings.positionError(), settings.velocityError(),
                    settings.timeError(), settings.maximumStep()))
                .limits(profileCaps).movements(List.of(new NavigationProfile.NamedMove("surface",
                    request.moves().getFirst(), OptionalDouble.empty())), List.of(scenario.selection()))
                .repair(SessionParity.settings(strategy, 128)).resolve(new Revision(12, 1), new Revision(11, 1), setup);
             var session = new GroundNavigation(planner).agent(request.body()).usingProfile(profile, source)
                 .in(new World(request.world(), request.mesh(), request.gravity()))
                 .from(request.start()).goal(terminal).openSession(request.request(), SessionParity.REVISIONS,
                     initial, live::validate, GroundRequest.AttemptLimits.from(caps))) {
            profile.close();
            var range = session.canonicalRange().orElseThrow();
            check(range.source().equals(SessionParity.REVISIONS.source()) && range.states() <= 128, "Ground change range");
            return SessionParity.replay(scenario.name(), session,
                new ExecutionDriver(request.body(), request.world(), request.start()), terminal,
                Math.toIntExact(range.states()), blocked::validate, reopened::validate);
        }
    }

    private static String prefix(Scenario scenario, Status status, GroundContract.Host host) {
        return scenario.name() + " " + status + " " + host.samples() + " " + host.validations();
    }

    private static MovementExecution admitFollowed(NavigationPlan plan, StringBuilder trace) {
        var original = plan.followingGuide().orElseThrow();
        var junction = plan.phase(0).orElseThrow().terminal();
        var revised = new Revision(original.revision().identity(), original.revision().revision() + 1);
        var published = plan.smooth(new PlanSmoothing.Input(original.revision(), new Revision(68, 1), revised,
            List.of(0L), List.of(1L), true, 65_536, 65_536));
        var guide = plan.followingGuide().orElseThrow();
        check(published.committed() && published.status() == Status.READY && guide.revision().equals(revised)
            && published.changed() && guide.phaseCount() < original.phaseCount()
            && guide.phaseCount() >= 2 && plan.phase(0).orElseThrow().terminal().equals(junction),
            "published smoothing revision and protected junction");
        trace.append(" SMOOTH ").append(revised.identity()).append(' ').append(revised.revision()).append(' ')
            .append(guide.phaseCount()).append(' ').append(published.changed() ? 1 : 0).append(' ')
            .append(published.completedPasses());
        var permissions = new Revision(66, 1);
        var policy = new Revision(67, 1);
        refused(plan.follow(followRequest(original, permissions, policy, 65_536)), Status.STALE);
        refused(plan.follow(followRequest(guide, permissions, policy, 0)), Status.WORK_LIMIT);
        check(plan.followingGuide().orElseThrow().equals(guide), "refusals preserve the published guide");
        var admitted = plan.follow(followRequest(guide, permissions, policy, 65_536));
        var report = admitted.policy().orElseThrow();
        check(admitted.committed() && admitted.status() == Status.READY && report.status() == Status.READY
            && report.guide().equals(revised) && report.permissions().equals(permissions)
            && report.revision().equals(policy) && report.configuration().equals(new Revision(110, 1)),
            "admit the revised guide under explicit permission");
        trace.append(" STALE WORK_LIMIT FOLLOW ").append(report.guide().identity()).append(' ')
            .append(report.guide().revision()).append(' ').append(report.permissions().identity()).append(' ')
            .append(report.revision().identity()).append(' ').append(report.configuration().identity());
        return admitted.execution().orElseThrow();
    }

    private static Request followRequest(Guide guide, Revision permissions, Revision policy, long work) {
        return new Request(new Permissions(guide, permissions, List.of(0L), List.of()), policy, EXECUTION,
            4096, 4096, work);
    }

    private static void refused(Admission admission, Status expected) {
        check(admission.status() == expected && !admission.committed() && admission.execution().isEmpty(),
            "admission refused without transferring authority " + admission);
    }

    private static void observeStop(NavigationPlan plan, MovementExecution execution, GroundRequest request, StringBuilder trace,
                                    PoseHost pose) {
        var driver = new ExecutionDriver(request.body(), request.world(), request.start());
        var begin = command(execution, driver, CommandKind.BEGIN, trace);
        if (pose != null) {
            var endpoint = begin.phase().terminal();
            check(endpoint.velocity().x() > 0 && endpoint.hostState() > 0, "proposal translates and turns");
            trace.append(" LOOK ").append(endpoint.hostState());
            ParityTrace.vector(trace, endpoint.velocity());
        }
        var stale = execution.acknowledge(new Receipt(begin.execution(), begin.sequence() + 1,
            Disposition.APPLIED, Issue.NONE, Status.READY, Optional.of(driver.current)));
        check(stale.event() == Event.IGNORED && stale.pendingSequence() == begin.sequence(),
            "mismatched receipt preserves command");
        trace.append(" IGNORED ").append(stale.pendingSequence());
        check(execution.acknowledge(driver.apply(begin, null)).authority() == Authority.OWNED, "confirmed ownership");
        ExecutionDriver.expectRetained(plan);
        var advance = command(execution, driver, CommandKind.ADVANCE, trace);
        var references = ExecutionDriver.references(execution, advance);
        var applied = driver.apply(advance, references, state -> {
            if (pose == null) {
                return state;
            }
            var phase = advance.phase();
            long yaw = poseAt(phase.initial(), phase.terminal(), phase.duration(), advance.end());
            check(yaw == references.end().hostState(), "independent actuator pose");
            return new State(state.position(), state.velocity(), state.support(), yaw);
        });
        check(execution.acknowledge(applied).authority() == Authority.OWNED, "confirmed advance");
        var velocity = driver.current.state().velocity();
        check(Math.hypot(Math.hypot(velocity.x(), velocity.y()), velocity.z()) > 0, "interrupt during motion");
        if (pose != null) {
            long yaw = driver.current.state().hostState();
            check(yaw > 0, "receipt confirms a partial turn");
            trace.append(" APPLIED ").append(yaw);
            ParityTrace.vector(trace, velocity);
            pose.revoked = true;
            var refused = execution.propose(driver.current, STEP);
            check(refused.command().isEmpty() && refused.report().movement() == Status.STALE
                && refused.report().authority() == Authority.OWNED && refused.report().interruptionRequested(),
                "lost pose proof retains authority until stopped " + refused);
            trace.append(" STALE");
        } else {
            execution.requestInterruption();
        }
        var stop = command(execution, driver, CommandKind.INTERRUPT, trace);
        var settled = execution.acknowledge(driver.apply(stop, null));
        check(settled.phase() == Phase.INTERRUPTED && settled.authority() == Authority.FREE
            && driver.current.owner().isEmpty(), "observed release");
        var position = driver.current.state().position();
        trace.append(" INTERRUPTED ").append(driver.current.version()).append(' ').append(units(position.x()))
            .append(' ').append(units(position.y())).append(' ').append(units(position.z())).append(' ')
            .append(units(driver.current.time()));
        if (pose != null) {
            var state = driver.current.state();
            check(state.velocity().equals(REST) && state.hostState() > 0
                && execution.propose(driver.current, STEP).command().isEmpty(),
                "stop is final and preserves observed pose");
            trace.append(" REST_POSE ").append(state.hostState());
        }
    }

    private static Command command(MovementExecution execution, ExecutionDriver driver, CommandKind kind,
                                   StringBuilder trace) {
        var command = execution.propose(driver.current, STEP).command().orElseThrow();
        check(command.kind() == kind && command.execution().equals(EXECUTION), "command and grant");
        trace.append(' ').append(command.sequence()).append(' ').append(command.before().version());
        return command;
    }

}
