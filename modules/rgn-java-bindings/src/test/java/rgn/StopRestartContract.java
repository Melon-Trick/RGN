// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.NavigationContextContract.Host;
import static rgn.NavigationContextContract.context;
import static rgn.NavigationContextContract.initial;
import static rgn.NavigationContextContract.terminal;
import static rgn.NavigationContextContract.world;
import static rgn.NavigationContextContract.profile;
import static rgn.NavigationContextContract.ready;
import static rgn.NavigationContextContract.drive;
import static rgn.ExecutionDriver.references;

/** Actual native stop values and new requests; no fabricated proof or endpoint receipts. */
public final class StopRestartContract {
    private static final long WORK = 10000000;
    private static final Revision WORLD = new Revision(7, 1), OLD = new Revision(45, 1),
                                  FRESH = new Revision(55, 1);
    private static final Revision REQUEST = new Revision(22, 2);
    private static final NavigationContext.Limits CONTEXT =
        new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 8192);
    private static final NavigationStop.Limits CAPTURE = new NavigationStop.Limits(65536, 65536);
    private static final NavigationStop.SetupLimits SETUP = new NavigationStop.SetupLimits(WORK, 11);
    private static final AgentPlanRequest.SessionRevisions REVISIONS =
        new AgentPlanRequest.SessionRevisions(new Revision(23, 2), new Revision(24, 2), REQUEST);
    private static void require(boolean valid, String text) {
        if (!valid)
            throw new AssertionError(text);
    }
    private static void refused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected refusal " + status);
        } catch (PlanningException failure) {
            require(failure.report().status() == status, "planning refusal " + failure.report());
        } catch (ExecutionException failure) {
            require(failure.status() == status, "execution refusal " + failure.status());
        }
    }
    private static final class Stopped implements AutoCloseable {
        final boolean flying;
        final Host host = new Host();
        NavigationContext context;
        AgentPlanRequest request;
        NavigationPlan plan;
        NavigationSession session;
        MovementExecution execution;
        NavigationStop proof;
        Observation observed;
        Stopped(boolean flying, boolean repair) {
            this.flying = flying;
            context = context(flying, host, CONTEXT);
            try (var profile = profile(flying)) {
                request = context.agent(42, new AgentPlanRequest.Limits(4096))
                              .usingProfile(profile)
                              .in(world(flying, host))
                              .from(initial(flying))
                              .goal(terminal(flying));
            }
            if (repair) {
                request.planning(world(flying, host));
                session = request.openSession(
                    new AgentPlanRequest.SessionRevisions(new Revision(23, 1), new Revision(24, 1),
                                                          new Revision(22, 1)),
                    WORK);
                ready(session);
                require(session.admit(OLD, WORK).committed(), "old session admission");
                execution = session.execution();
            } else {
                plan = request.open(new Revision(22, 1), WORK);
                ready(plan);
                execution = plan.admit(OLD);
            }
            require(execution.stopped(CAPTURE).isEmpty(), "admission is not a stop proof");
            var physical = new ExecutionDriver(42, WORLD, initial(flying));
            var begin = execution.propose(physical.current, .125).command().orElseThrow();
            execution.acknowledge(physical.apply(begin, references(execution, begin)));
            var advance = execution.propose(physical.current, .125).command().orElseThrow();
            execution.acknowledge(physical.apply(advance, references(execution, advance)));
            require(physical.current.state().velocity().x() > 0, "brake an observed moving body");
            execution.requestInterruption();
            var interruption = execution.propose(physical.current, .125).command().orElseThrow();
            execution.acknowledge(new MovementExecution.Receipt(
                OLD, interruption.sequence(), MovementExecution.Disposition.UNKNOWN,
                MovementExecution.Issue.OUTCOME_UNKNOWN, Status.READY, Optional.empty()));
            require(execution.stopped(CAPTURE).isEmpty(), "unknown stop effect is not a proof");
            if (session != null)
                refused(Status.AUTHORITY_UNRESOLVED, session::close);
            else
                refused(Status.AUTHORITY_UNRESOLVED, plan::close);
            request.close();
            request = null;
            execution.acknowledge(physical.apply(interruption, null));
            observed = physical.current;
            proof = execution.stopped(CAPTURE).orElseThrow();
            require(proof.info().observation().equals(observed) &&
                        proof.info().execution().equals(OLD) && observed.owner().isEmpty() &&
                        observed.state().velocity().x() == 0,
                    "actual applied interruption facts");
        }
        void retireOld() {
            if (plan != null) {
                plan.close();
                plan = null;
            }
            if (session != null) {
                session.close();
                session = null;
            }
            execution = null;
            if (request != null) {
                request.close();
                request = null;
            }
            if (context != null) {
                context.close();
                context = null;
            }
        }
        public void close() {
            if (proof != null) {
                proof.close();
                proof = null;
            }
            retireOld();
        }
    }
    private static AgentPlanRequest request(NavigationContext context, Host host, boolean flying,
                                            Observation observed, boolean repair, boolean connector,
                                            long wire) {
        try (var profile = profile(flying)) {
            var result = context.agent(42, new AgentPlanRequest.Limits(wire))
                             .usingProfile(profile)
                             .in(new AgentPlanRequest.World(observed.source(),
                                                            new Vec3(0, flying ? 0 : -10, 0), host))
                             .from(connector ? initial(flying) : observed.state())
                             .goal(terminal(flying));
            if (repair)
                result.planning(new AgentPlanRequest.World(observed.source(),
                                                           new Vec3(0, flying ? 0 : -10, 0), host));
            return result;
        }
    }
    private static void setup(AgentPlanRequest request, NavigationStop proof, Observation observed,
                              NavigationProfile profile, boolean connector,
                              NavigationStop.SetupLimits limits) {
        request.afterStop(Optional.ofNullable(proof), observed,
                          connector
                              ? Optional.of(new NavigationStop.Connector(profile, "host.custom", 2))
                              : Optional.empty(),
                          limits);
    }
    private static void arrive(AgentPlanRequest request, Observation observed, boolean repair) {
        var physical = new ExecutionDriver(42, observed.source(), observed.state());
        physical.current = observed;
        if (repair) {
            try (var session = request.openSession(REVISIONS, WORK)) {
                ready(session);
                require(session.admit(FRESH, WORK).committed(), "fresh session admission");
                drive(session.execution(), physical);
            }
        } else {
            try (var plan = request.open(REQUEST, WORK)) {
                ready(plan);
                drive(plan.admit(FRESH), physical);
            }
        }
    }
    private static void proof() {
        for (boolean repair : new boolean[] {false, true}) {
            try (var stopped = new Stopped(false, repair)) {
                var info = stopped.proof.info();
                stopped.retireOld();
                System.gc();
                require(stopped.proof.info().equals(info), "copied facts survive retirement/GC");
                stopped.proof.close();
                require(stopped.proof.info().equals(info), "copied info survives handle close");
                try (var context = context(false, new Host(), CONTEXT);
                     var request = context.agent(42, new AgentPlanRequest.Limits(4096))) {
                    try {
                        request.afterStop(Optional.of(stopped.proof), stopped.observed,
                                          Optional.empty(), SETUP);
                        throw new AssertionError("closed proof used");
                    } catch (IllegalStateException expected) {
                    }
                }
            }
        }
    }
    private static void ownership() throws Exception {
        try (var stopped = new Stopped(false, false)) {
            var failure = new AtomicReference<Throwable>();
            var wrong = Thread.ofPlatform().start(() -> {
                try {
                    stopped.proof.close();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            wrong.join();
            require(failure.get() instanceof WrongThreadException,
                    "proof confined to its owner thread");
            stopped.retireOld();
            System.gc();
            var host = new Host();
            try (var context = context(false, host, CONTEXT);
                 var request = request(context, host, false, stopped.observed, false, true, 4096);
                 var connector = profile(false)) {
                setup(request, stopped.proof, stopped.observed, connector, true, SETUP);
                connector.close();
                var fake = new NavigationStop() {
                    public Info info() {
                        return stopped.proof.info();
                    }
                    public void close() {}
                };
                try {
                    setup(request, fake, stopped.observed, null, false, SETUP);
                    throw new AssertionError("fake proof accepted");
                } catch (IllegalArgumentException expected) {
                }
                host.reenter = () -> refused(Status.REENTRANT, stopped.proof::close);
                try (var plan = request.open(REQUEST, WORK)) {
                    ready(plan);
                    require(host.reenter == null, "proof close rejected through real callback");
                    stopped.proof.close();
                    stopped.proof = null;
                    drive(plan.admit(FRESH), observedDriver(stopped.observed));
                }
            }
        }
    }
    private static ExecutionDriver observedDriver(Observation observed) {
        var host = new ExecutionDriver(42, observed.source(), observed.state());
        host.current = observed;
        return host;
    }
    private static void journeys() {
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true})
                for (boolean connector : new boolean[] {false, true}) {
                    try (var stopped = new Stopped(flying, repair)) {
                        stopped.retireOld();
                        var host = new Host();
                        try (var context = context(flying, host, CONTEXT);
                             var request = request(context, host, flying, stopped.observed, repair,
                                                   connector, 4096);
                             var profile = profile(flying)) {
                            setup(request, stopped.proof, stopped.observed, profile, connector,
                                  SETUP);
                            long setupWork = request.stopSetupReport().orElseThrow().work();
                            require(connector ? setupWork > 1 : setupWork == 1,
                                    "explicit bounded setup work");
                            stopped.proof.close();
                            stopped.proof = null;
                            profile.close();
                            System.gc();
                            arrive(request, stopped.observed, repair);
                        }
                    }
                }
    }
    private static void resources() {
        try (var stopped = new Stopped(false, false)) {
            var info = stopped.proof.info();
            require(info.wireBytes() == 0, "JNI copies the proof facts without a wire buffer");
            try (var extra =
                     stopped.execution
                         .stopped(new NavigationStop.Limits(info.nativeBytes(), info.wireBytes()))
                         .orElseThrow()) {
                require(extra.info().equals(info), "exact native proof cap and zero wire budget");
            }
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> stopped.execution.stopped(
                            new NavigationStop.Limits(info.nativeBytes() - 1, info.wireBytes())));
            stopped.retireOld();
            var host = new Host();
            try (var context = context(false, host, CONTEXT); var profile = profile(false);
                 var request = request(context, host, false, stopped.observed, false, true, 4096)) {
                refused(Status.WORK_LIMIT,
                        () -> setup(request, stopped.proof, stopped.observed, null, false,
                                    new NavigationStop.SetupLimits(0, 11)));
                require(request.stopSetupReport().orElseThrow().status() == Status.WORK_LIMIT,
                        "refusal remains observable");
                try (var ordinary = request.open(REQUEST, WORK)) {
                    ready(ordinary);
                }
                setup(request, stopped.proof, stopped.observed, profile, true, SETUP);
                var measured = request.stopSetupReport().orElseThrow();
                refused(Status.WORK_LIMIT,
                        ()
                            -> setup(request, stopped.proof, stopped.observed, profile, true,
                                     new NavigationStop.SetupLimits(measured.work() - 1, 11)));
                refused(Status.MEMORY_LIMIT,
                        ()
                            -> setup(request, stopped.proof, stopped.observed, profile, true,
                                     new NavigationStop.SetupLimits(WORK, 10)));
                long bytes = measured.wireBytes();
                try (var exact =
                         request(context, host, false, stopped.observed, false, true, bytes)) {
                    setup(exact, stopped.proof, stopped.observed, profile, true,
                          new NavigationStop.SetupLimits(measured.work(), 11));
                    require(exact.stopSetupReport().orElseThrow().equals(measured),
                            "exact connector setup work and wire limits");
                    long work;
                    try (var plan = exact.open(REQUEST, WORK)) {
                        work = ready(plan).work();
                    }
                    try (var plan = exact.open(REQUEST, work)) {
                        ready(plan);
                    }
                    try {
                        try (var plan = exact.open(REQUEST, work - 1)) {
                            var report = plan.report();
                            for (int i = 0; i < 10000 && report.status() == Status.PLANNING; ++i)
                                report = plan.advance(64);
                            require(report.status() == Status.WORK_LIMIT,
                                    "one less restart work refuses");
                        }
                    } catch (PlanningException error) {
                        require(error.report().status() == Status.WORK_LIMIT,
                                "one less open work refuses");
                    }
                }
                try (var shortWire =
                         request(context, host, false, stopped.observed, false, true, bytes - 1)) {
                    refused(Status.MEMORY_LIMIT,
                            ()
                                -> setup(shortWire, stopped.proof, stopped.observed, profile, true,
                                         SETUP));
                }
                System.out.println("stop native=" + info.nativeBytes() +
                                   " captureWire=" + info.wireBytes() + " setupWire=" + bytes);
            }
        }
    }
    private static Observation revision(Observation observed, Revision source, long body) {
        return new Observation(body, source, observed.version() + 1, observed.time(),
                               observed.state(), observed.owner());
    }
    private static void epochs() {
        try (var stopped = new Stopped(false, false)) {
            stopped.retireOld();
            var host = new Host();
            try (var context = context(false, host, CONTEXT); var profile = profile(false)) {
                var newer = revision(stopped.observed, new Revision(7, 2), 42);
                try (var request = request(context, host, false, newer, false, false, 4096)) {
                    setup(request, stopped.proof, newer, null, false, SETUP);
                    refused(Status.STALE, () -> request.open(REQUEST, WORK));
                }
                try (var request = request(context, host, false, newer, false, true, 4096)) {
                    setup(request, stopped.proof, newer, profile, true, SETUP);
                    arrive(request, newer, false);
                }
                try (var request =
                         request(context, host, false, stopped.observed, false, false, 4096)) {
                    setup(request, null, stopped.observed, null, false, SETUP);
                    refused(Status.INVALID, () -> request.open(REQUEST, WORK));
                    setup(request, stopped.proof, revision(stopped.observed, WORLD, 43), null,
                          false, SETUP);
                    refused(Status.INVALID, () -> request.open(REQUEST, WORK));
                    setup(request, stopped.proof, stopped.observed, null, false, SETUP);
                    refused(Status.UNSUPPORTED,
                            ()
                                -> request.afterStop(Optional.of(stopped.proof), stopped.observed,
                                                     Optional.of(new NavigationStop.Connector(
                                                         profile, "host.absent", 2)),
                                                     SETUP));
                    var marker = new RuntimeException("restart validator");
                    host.validateError = marker;
                    try {
                        try (var plan = request.open(REQUEST, WORK)) {
                            ready(plan);
                        }
                        throw new AssertionError("callback failure lost");
                    } catch (PlanningException error) {
                        require(error.report().status() == Status.CALLBACK_FAILURE &&
                                    error.getCause() == marker,
                                "original callback cause");
                    } finally {
                        host.validateError = null;
                    }
                    try (var plan = request.open(REQUEST, WORK)) {
                        ready(plan);
                        refused(Status.REFUSED, () -> plan.admit(OLD));
                        drive(plan.admit(FRESH), observedDriver(stopped.observed));
                    }
                }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        switch (args[1]) {
        case "proof" -> proof();
        case "ownership" -> ownership();
        case "journeys" -> journeys();
        case "resources" -> resources();
        case "epochs" -> epochs();
        default -> throw new AssertionError("Unknown stop category");
        }
        System.out.println("PASS stop restart " + args[1]);
    }
}
