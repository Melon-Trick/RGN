// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession.PathStep;
import rgn.navigation.session.NavigationSession.Report;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ParityTrace.check;
import static rgn.ParityTrace.units;
import static rgn.ParityTrace.vector;

final class SessionParity {
    static final SessionRevisions REVISIONS = new SessionRevisions(new Revision(30, 1), new Revision(40, 1));
    private static final Revision FIRST = new Revision(5, 1);
    private static final Revision SECOND = new Revision(5, 2);
    private static final int WORK = 4_000_000;
    private static final int BYTES = 1 << 20;
    private static final double STEP = .125;

    private SessionParity() {}

    static IncrementalStrategy strategy(String scenario) {
        return switch (scenario) {
            case "repair-lpa" -> IncrementalStrategy.LPA_STAR;
            case "repair-lite" -> IncrementalStrategy.D_STAR_LITE;
            case "repair-dstar" -> IncrementalStrategy.D_STAR;
            default -> null;
        };
    }

    static RepairSettings settings(IncrementalStrategy strategy, long changedStates) {
        return new RepairSettings(new Revision(12, 2), strategy, BYTES, changedStates);
    }

    static String replay(String scenario, NavigationSession session, ExecutionDriver driver,
                         State goal, int changedStates, MovementValidator blocked, MovementValidator reopened) {
        var out = new StringBuilder(scenario);
        var initial = finish(session, Status.READY);
        trace(session, initial, out);
        check(session.admit(FIRST, WORK).committed(), "first admission");
        var proposal = session.propose(driver.current, STEP);
        var begin = proposal.command().orElseThrow();
        check(begin.kind() == CommandKind.BEGIN, "pending begin with no physical effect");
        long pending = begin.sequence();
        long[] ids = new long[changedStates];
        for (int index = 0; index < ids.length; ++index) {
            ids[index] = index;
        }
        repair(session, 2, ids, blocked);
        var closed = finish(session, Status.NO_PATH);
        var waiting = session.propose(driver.current, STEP);
        check(waiting.command().isEmpty() && waiting.report().pendingSequence() == pending
            && waiting.report().work() == proposal.report().work()
            && closed.liveWorld().equals(driver.current.source()) && closed.source().equals(initial.source()),
            "repair preserves live world and pending grant");
        trace(session, closed, out);
        var unknown = session.acknowledge(new Receipt(FIRST, pending, Disposition.UNKNOWN,
            Issue.NONE, Status.READY, Optional.empty()));
        var refused = session.admit(SECOND, WORK);
        check(unknown.authority() == Authority.UNKNOWN && unknown.pendingSequence() == pending
            && !refused.committed() && refused.status() == Status.AUTHORITY_UNRESOLVED,
            "unknown retains the same command and forbids replacement");
        out.append(" UNKNOWN ").append(pending);
        var declined = session.acknowledge(new Receipt(FIRST, pending, Disposition.DECLINED,
            Issue.NONE, Status.READY, Optional.of(driver.current)));
        check(declined.authority() == Authority.FREE && declined.pendingSequence() == 0,
            "observed refusal releases the unapplied begin");
        out.append(" DECLINED ").append(driver.current.version());
        repair(session, 3, ids, reopened);
        driver.revise();
        driver.revise();
        check(session.publishWorld(driver.current.source()) == Status.READY, "publish observed world");
        var restored = finish(session, Status.READY);
        check(restored.source().equals(initial.source()), "canonical source retained");
        trace(session, restored, out);
        check(session.admit(SECOND, WORK).committed(), "admit repaired route");
        long commands = 0;
        var execution = session.execution();
        for (int tick = 0; tick < 128 && execution.report().arrival().isEmpty(); ++tick) {
            var command = session.propose(driver.current, STEP).command().orElseThrow();
            check(command.execution().equals(SECOND) && command.sequence() == ++commands, "new grant order");
            session.acknowledge(driver.apply(command, ExecutionDriver.references(execution, command)));
        }
        var report = execution.report();
        var arrival = report.arrival().orElseThrow();
        check(report.authority() == Authority.FREE && arrival.owner().isEmpty() && arrival.equals(driver.current)
            && arrival.time() == restored.plan().duration() && near(arrival.state().position(), goal.position())
            && near(arrival.state().velocity(), goal.velocity()) && arrival.state().support().equals(goal.support())
            && arrival.state().hostState() == goal.hostState(), "observed arrival after graph repair");
        out.append(" ARRIVED ").append(commands).append(' ').append(arrival.version()).append(' ').append(units(arrival.time()));
        vector(out, arrival.state().position());
        vector(out, arrival.state().velocity());
        return out.toString();
    }

    private static boolean near(Vec3 a, Vec3 b) {
        return Math.hypot(Math.hypot(a.x() - b.x(), a.y() - b.y()), a.z() - b.z()) < 1e-6;
    }

    private static void repair(NavigationSession session, long version, long[] ids, MovementValidator validator) {
        var change = new Change(REVISIONS.source(), new Revision(40, version - 1), new Revision(40, version),
            new Revision(2, version), new Revision(1, version), WORK, BYTES);
        check(session.repair(change, ids, validator).committed(), "same-source graph repair");
    }

    private static Report finish(NavigationSession session, Status expected) {
        var report = session.report();
        for (int slice = 0; report.plan().status() == Status.PLANNING && slice < 128; ++slice) {
            report = session.advance(32);
        }
        check(report.plan().status() == expected, "incremental planning outcome");
        return report;
    }

    private static void trace(NavigationSession session, Report report, StringBuilder out) {
        var plan = report.plan();
        out.append(' ').append(report.graph().revision()).append(' ').append(report.request().revision())
            .append(' ').append(report.episode()).append(' ').append(plan.status());
        if (plan.status() == Status.NO_PATH) {
            check(session.phase(0).isEmpty(), "blocked episode has no proposal");
            return;
        }
        check(plan.phases() == 1, "single prepared phase");
        var path = new PathStep[2];
        var copy = session.copyPathSteps(path, BYTES);
        check(copy.status() == Status.READY && copy.states() == 2 && path[0].action().isEmpty(),
            "canonical path and selected action");
        var phase = session.phase(0).orElseThrow();
        out.append(' ').append(path[0].state()).append(' ').append(path[1].state()).append(' ')
            .append(path[1].action().orElseThrow()).append(' ').append(phase.model().identity())
            .append(' ').append(units(plan.cost())).append(' ').append(units(plan.duration()));
    }
}
