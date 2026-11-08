// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.TimeUnit;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Command;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Event;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundProfileHandle.NamedMove;
import rgn.GroundProfileHandle.SetupLimits;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.dsl.GroundNavigation;
import rgn.dsl.GroundNavigation.World;
import rgn.dsl.GroundProfile;

public final class GroundParityContract {
    private static final Revision EXECUTION = new Revision(5, 1);
    private static final double STEP = .125;

    private GroundParityContract() {}

    private record Scenario(String name, String selection, double bodyTop, double goal, long setupWork,
                            long attemptWork, Status expected) {
        static Scenario read(String line) {
            var values = line.split("\\s+");
            check(values.length == 7, "fixture fields");
            return new Scenario(values[0], values[1], Double.parseDouble(values[2]), Double.parseDouble(values[3]),
                Long.parseLong(values[4]), Long.parseLong(values[5]), Status.valueOf(values[6]));
        }
    }

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        var corpus = Path.of(args[2]);
        var expected = nativeTrace(args[1], corpus);
        var actual = new ArrayList<String>();
        for (var line : Files.readAllLines(corpus)) {
            if (!line.isBlank() && !line.startsWith("#")) {
                actual.add(run(planner, Scenario.read(line)));
            }
        }
        check(!actual.isEmpty() && expected.size() == actual.size(), "scenario count");
        for (int index = 0; index < actual.size(); ++index) {
            check(expected.get(index).equals(actual.get(index)),
                "C++ " + expected.get(index) + "\nJava " + actual.get(index));
            System.out.println(actual.get(index));
        }
    }

    private static List<String> nativeTrace(String executable, Path corpus) throws Exception {
        var process = new ProcessBuilder(executable, corpus.toString()).redirectError(ProcessBuilder.Redirect.INHERIT)
            .start();
        try (var output = process.getInputStream()) {
            check(process.waitFor(30, TimeUnit.SECONDS), "native probe timed out");
            check(process.exitValue() == 0, "native probe failed");
            return new String(output.readNBytes(4096), StandardCharsets.UTF_8).lines().toList();
        } finally {
            if (process.isAlive()) {
                process.destroyForcibly();
            }
        }
    }

    private static String run(GroundPlanner planner, Scenario scenario) {
        var request = GroundContract.request(12, 1024, scenario.attemptWork());
        var terminal = new State(new Vec3(scenario.goal(), request.goal().position().y(), 0),
            request.goal().velocity(), request.goal().support(), request.goal().hostState());
        var catalogue = List.of(new NamedMove("surface", request.moves().getFirst()));
        var host = new GroundContract.Host(scenario.bodyTop());
        var setup = new SetupLimits(scenario.setupWork(), 1024, 32, 4096, 4096);
        try (var profile = GroundProfile.profile().movements(catalogue, List.of(scenario.selection()))
                 .routing(request.settings()).limits(request.limits())
                 .resolve(planner, new Revision(110, 1), new Revision(111, 1), setup);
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
                check(report.phases() == 1 && phase.initial().equals(request.start())
                    && phase.terminal().equals(terminal), "published phase endpoints");
                trace.append(' ').append(report.phases()).append(' ').append(phase.model().identity()).append(' ')
                    .append(phase.model().revision()).append(' ').append(units(phase.terminal().position().x()))
                    .append(' ').append(units(report.cost())).append(' ').append(units(report.duration()));
                observeStop(plan, request, trace);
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

    private static String prefix(Scenario scenario, Status status, GroundContract.Host host) {
        return scenario.name() + " " + status + " " + host.samples() + " " + host.validations();
    }

    private static void observeStop(Plan plan, GroundRequest request, StringBuilder trace) {
        var execution = plan.admit(EXECUTION);
        var driver = new ExecutionDriver(request.body(), request.world(), request.start());
        var begin = command(execution, driver, CommandKind.BEGIN, trace);
        var stale = execution.acknowledge(new Receipt(begin.execution(), begin.sequence() + 1,
            Disposition.APPLIED, Issue.NONE, Status.READY, Optional.of(driver.current)));
        check(stale.event() == Event.IGNORED && stale.pendingSequence() == begin.sequence(),
            "mismatched receipt preserves command");
        trace.append(" IGNORED ").append(stale.pendingSequence());
        check(execution.acknowledge(driver.apply(begin, null)).authority() == Authority.OWNED, "confirmed ownership");
        ExecutionDriver.expectRetained(plan);
        var advance = command(execution, driver, CommandKind.ADVANCE, trace);
        check(execution.acknowledge(driver.apply(advance, ExecutionDriver.references(execution, advance)))
            .authority() == Authority.OWNED, "confirmed advance");
        check(driver.current.state().velocity().x() > 0, "interrupt during motion");
        execution.requestInterruption();
        var stop = command(execution, driver, CommandKind.INTERRUPT, trace);
        var settled = execution.acknowledge(driver.apply(stop, null));
        check(settled.phase() == Phase.INTERRUPTED && settled.authority() == Authority.FREE
            && driver.current.owner().isEmpty(), "observed release");
        trace.append(" INTERRUPTED ").append(driver.current.version()).append(' ')
            .append(units(driver.current.state().position().x())).append(' ').append(units(driver.current.time()));
    }

    private static Command command(GroundExecution execution, ExecutionDriver driver, CommandKind kind,
                                   StringBuilder trace) {
        var command = execution.propose(driver.current, STEP).command().orElseThrow();
        check(command.kind() == kind && command.execution().equals(EXECUTION), "command and grant");
        trace.append(' ').append(command.sequence()).append(' ').append(command.before().version());
        return command;
    }

    private static long units(double value) {
        return Math.round(value * 1_000_000);
    }

    private static void check(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
