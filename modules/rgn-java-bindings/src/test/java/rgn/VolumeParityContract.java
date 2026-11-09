// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.dsl.VolumeNavigation;
import rgn.geometry.Vec3;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.profile.NavigationProfile.NamedMove;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest.AttemptLimits;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ParityTrace.check;
import static rgn.ParityTrace.units;
import static rgn.ParityTrace.vector;

public final class VolumeParityContract {
    private static final Revision EXECUTION = new Revision(5, 1);
    private static final double STEP = .125;

    private VolumeParityContract() {}

    private record Scenario(String name, long revision, boolean solid, String selection, double control,
                            long setupWork, long work, Status expected) {
        static Scenario read(String line) {
            var values = line.split("\\s+");
            check(values.length == 8 && (values[2].equals("0") || values[2].equals("1")), "Volume scenario fields");
            return new Scenario(values[0], Long.parseLong(values[1]), values[2].equals("1"), values[3],
                Double.parseDouble(values[4]), Long.parseLong(values[5]), Long.parseLong(values[6]), Status.valueOf(values[7]));
        }

        boolean sharesProfile(Scenario other) {
            return SessionParity.strategy(name) == SessionParity.strategy(other.name)
                && selection.equals(other.selection) && control == other.control && setupWork == other.setupWork;
        }
    }

    public static void main(String[] args) throws Exception {
        VolumePlanner.load(Path.of(args[0]));
        var corpus = Path.of(args[2]);
        var scenarios = ParityTrace.scenarios(corpus).stream().map(Scenario::read).toList();
        var actual = new ArrayList<String>();
        var request = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        for (int first = 0; first < scenarios.size();) {
            int end = first + 1;
            while (end < scenarios.size() && scenarios.get(first).sharesProfile(scenarios.get(end))) {
                ++end;
            }
            replay(scenarios.subList(first, end), request, actual);
            first = end;
        }
        ParityTrace.compare(args[1], corpus, actual);
    }

    private static void replay(List<Scenario> group, VolumeRequest request, List<String> trace) {
        var key = group.getFirst();
        var configured = request.limits();
        var preparation = configured.preparation();
        var limits = new NavigationProfile.Limits(configured.searchStates(), configured.queueEntries(),
            configured.searchBytes(), configured.pathBytes(), preparation.checkBytes(), preparation.sequencePhases(),
            preparation.sequenceScratchBytes(), preparation.sequenceBytes(), preparation.samplingBytes());
        var setup = new SetupLimits(key.setupWork(), 1024, 1, 32, 4096, 4096);
        var motion = request.moves().getFirst().movement();
        NavigationProfile profile;
        var strategy = SessionParity.strategy(key.name());
        try {
            var builder = NavigationProfile.profile()
                .movements(List.of(new NamedMove("volume", motion, OptionalDouble.of(key.control()))), List.of(key.selection()))
                .routing(request.settings().strategy()).execution(request.settings().execution()).limits(limits);
            if (strategy != null) {
                builder.repair(SessionParity.settings(strategy, 3));
            }
            profile = builder.resolve(new Revision(12, 1), new Revision(11, 1), setup);
        } catch (PlanningException error) {
            check(error.report().status() == Status.INVALID && error.report().work() > 0, "unknown selection");
            for (var scenario : group) {
                check(scenario.expected() == Status.INVALID, "expected profile refusal");
                trace.add(scenario.name() + " INVALID 0 0");
            }
            return;
        }
        if (strategy != null) {
            try (profile) {
                check(group.size() == 1, "one scenario per session strategy");
                trace.add(repair(key, request, profile));
            }
            return;
        }
        var attempts = new ArrayList<Attempt>(group.size());
        try {
            try (profile) {
                check(profile.setupWork() > 0 && profile.setupWork() <= key.setupWork(), "profile grant");
                for (var scenario : group) {
                    attempts.add(open(scenario, request, profile));
                }
            }
            for (var attempt : attempts) {
                trace.add(attempt.replay(request));
            }
        } finally {
            for (var attempt : attempts) {
                if (attempt.plan() != null) {
                    attempt.plan().close();
                }
            }
        }
    }

    private static String repair(Scenario scenario, VolumeRequest request, NavigationProfile profile) {
        var initial = new VolumeContract.Host();
        var live = new VolumeContract.Host();
        var blocked = new VolumeContract.Host();
        blocked.solid = true;
        var reopened = new VolumeContract.Host();
        var caps = request.limits();
        var limits = new AttemptLimits(scenario.work(), caps.preparation().inputBytes(), caps.volumeTemporaryBytes(),
            caps.volumeRetainedBytes(), caps.volumeCells(), caps.sourceBytes(), caps.sourceScratchBytes(), caps.proposalsPerState());
        var world = new VolumeNavigation.World(request.world(), request.domain(), request.gravity());
        try (var session = new VolumeNavigation().agent(request.body()).usingProfile(profile).in(world)
            .variants(request.variants()).from(request.start()).goal(request.goal())
            .openSession(request.request(), SessionParity.REVISIONS, initial, live::validate, limits)) {
            profile.close();
            var trace = SessionParity.replay(scenario.name(), session,
                new ExecutionDriver(request.body(), request.world(), request.start()), request.goal(), 3,
                blocked::validate, reopened::validate);
            check(initial.classifications() == 1, "repair retains the classified root");
            return trace;
        }
    }

    private static Attempt open(Scenario scenario, VolumeRequest request, NavigationProfile profile) {
        var host = new VolumeContract.Host();
        host.solid = scenario.solid();
        var world = new VolumeNavigation.World(new Revision(1, scenario.revision()), request.domain(), request.gravity());
        var source = request.limits();
        var limits = new AttemptLimits(scenario.work(), source.preparation().inputBytes(), source.volumeTemporaryBytes(),
            source.volumeRetainedBytes(), source.volumeCells(), source.sourceBytes(), source.sourceScratchBytes(), source.proposalsPerState());
        try {
            var plan = new VolumeNavigation().agent(request.body()).usingProfile(profile).in(world)
                .variants(request.variants()).from(request.start()).goal(request.goal())
                .open(new Revision(2, scenario.revision()), host, limits);
            return new Attempt(scenario, host, world.revision(), plan);
        } catch (PlanningException error) {
            check(error.report().status() == Status.WORK_LIMIT && scenario.expected() == Status.WORK_LIMIT
                && host.classifications() == 0 && error.report().work() <= scenario.work(), "attempt grant before classification");
            return new Attempt(scenario, host, world.revision(), null);
        }
    }

    private record Attempt(Scenario scenario, VolumeContract.Host host, Revision world, NavigationPlan plan) {
        String replay(VolumeRequest request) {
            var out = new StringBuilder(scenario.name()).append(' ').append(scenario.expected());
            if (plan == null) {
                return out.append(" 0 0").toString();
            }
            var report = plan.report();
            for (int tick = 0; report.status() == Status.PLANNING && tick < 128; ++tick) {
                report = plan.advance(32);
            }
            check(report.status() == scenario.expected() && report.work() <= scenario.work(), "plan status and grant");
            long classified = host.classifications();
            out.append(' ').append(classified).append(' ').append(host.validations());
            if (report.status() != Status.READY) {
                check(report.status() == Status.NO_PATH && host.validations() == 0 && plan.phase(0).isEmpty(),
                    "control bound refuses before host validation");
                return out.toString();
            }
            long phases = report.phases();
            check(scenario.solid() ? phases > 1 : phases == 1, "direct or multi-phase Volume route");
            out.append(' ').append(phases).append(' ').append(units(report.cost())).append(' ').append(units(report.duration()));
            var previous = request.start();
            for (long index = 0; index < phases; ++index) {
                var phase = plan.phase(index).orElseThrow();
                check(phase.initial().equals(previous) && phase.model().equals(request.moves().getFirst().movement().model())
                    && phase.terminal().hostState() == 11 && phase.terminal().support().isEmpty(),
                    "exact phase continuity, model and host state");
                vector(out, phase.terminal().position());
                vector(out, phase.terminal().velocity());
                out.append(' ').append(units(phase.duration())).append(' ').append(units(phase.cost()));
                previous = phase.terminal();
            }
            check(previous.equals(request.goal()), "exact planned goal");
            observeArrival(plan, request, world, phases, report.duration(), out);
            check(classified > 0 && host.classifications() == classified, "execution retains the classified tree");
            return out.append(' ').append(host.validations()).toString();
        }
    }

    private static void observeArrival(NavigationPlan plan, VolumeRequest request, Revision world, long phases, double duration,
                                       StringBuilder out) {
        var execution = plan.admit(EXECUTION);
        var host = new ExecutionDriver(request.body(), world, request.start());
        long transitions = 0;
        long sequence = 0;
        boolean deferred = false;
        long limit = (long) (duration / STEP) + phases + 1;
        for (long tick = 0; tick < limit && execution.report().arrival().isEmpty(); ++tick) {
            var proposal = execution.propose(host.current, STEP);
            check(proposal.report().authority() == Authority.UNKNOWN && proposal.report().arrival().isEmpty(),
                "propose without confirming arrival");
            var command = proposal.command().orElseThrow();
            check(command.execution().equals(EXECUTION) && command.sequence() == ++sequence
                && command.before().version() == host.current.version(), "receipt identity and order");
            if (command.kind() == CommandKind.TRANSITION) {
                check(near(host.current.state().position(), command.phase().initial().position()), "observed junction");
                ++transitions;
            }
            if (command.kind() == CommandKind.ADVANCE && !deferred) {
                var waiting = execution.acknowledge(new Receipt(EXECUTION, sequence, Disposition.UNKNOWN,
                    Issue.NONE, Status.READY, Optional.empty()));
                check(waiting.authority() == Authority.UNKNOWN && waiting.pendingSequence() == sequence,
                    "unknown receipt preserves the pending effect");
                out.append(" UNKNOWN ").append(sequence);
                deferred = true;
            }
            var received = execution.acknowledge(host.apply(command, ExecutionDriver.references(execution, command)));
            check(received.phase() == Phase.ACTIVE || received.phase() == Phase.COMPLETED, "applied observation progresses");
        }
        var report = execution.report();
        var arrival = report.arrival().orElseThrow();
        check(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE && arrival.owner().isEmpty()
            && arrival.equals(host.current) && arrival.time() == duration && near(arrival.state().position(), request.goal().position())
            && near(arrival.state().velocity(), request.goal().velocity()) && transitions + 1 == phases,
            "final receipt publishes the observed arrival and releases authority");
        out.append(" ARRIVED ").append(transitions).append(' ').append(sequence).append(' ').append(arrival.version())
            .append(' ').append(units(arrival.time()));
        vector(out, arrival.state().position());
        vector(out, arrival.state().velocity());
    }

    private static boolean near(Vec3 actual, Vec3 expected) {
        return Math.hypot(Math.hypot(actual.x() - expected.x(), actual.y() - expected.y()), actual.z() - expected.z()) < 1e-6;
    }
}
