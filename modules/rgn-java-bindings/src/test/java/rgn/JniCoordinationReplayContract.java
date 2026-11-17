// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static rgn.support.Status.READY;
import static rgn.JniCoordinationScheduleContract.HOST_STRATEGY;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.JniGroupStartContract.Fixture;
import rgn.coordination.CoordinationReplay;
import rgn.coordination.CoordinationReplay.Member;
import rgn.coordination.CoordinationReplay.Status;
import rgn.coordination.CoordinationSchedule;
import rgn.coordination.CoordinationSchedule.Check;
import rgn.coordination.CoordinationSchedule.Limits;
import rgn.coordination.CoordinationSchedule.Route;
import rgn.coordination.CoordinationSchedule.Settings;
import rgn.coordination.CoordinationSchedule.Slot;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchStrategy;
import rgn.support.QueryContext;
import rgn.support.Revision;

public final class JniCoordinationReplayContract {
    private static final long WORK = 65_536, BYTES = 1 << 18;
    private static final double DURATION = 2, STEP = .125;
    private static final Revision CALENDAR = new Revision(707, 1);
    private static final Settings SETTINGS =
        new Settings(0, DURATION, 0, 2, 1, true, false, new long[0], 0);
    private static final SearchQuery.Limits SEARCH = new SearchQuery.Limits(16, 16, BYTES);

    private static final class World implements CoordinationSchedule.World {
        private Revision revision = new Revision(788, 1);
        @Override
        public Revision revision() {
            return revision;
        }
        @Override
        public Availability exhaustion() {
            return Availability.READY;
        }
        @Override
        public Check check(Slot slot, QueryContext context) {
            return new Check(Availability.READY, slot.moving()[0] && slot.moving()[1]);
        }
        void revise() { revision = new Revision(revision.identity(), revision.revision() + 1); }
    }

    private static Fixture fresh() { return new Fixture(false, false, DURATION, 2, false); }

    private static List<Route> routes(Fixture fixture) {
        var model = fixture.model.info().model();
        return fixture.drivers.stream()
            .map(driver -> {
                var initial = driver.current.state();
                var terminal =
                    new State(initial.position().add(initial.velocity().multiply(DURATION)),
                              initial.velocity(), initial.support(), initial.hostState());
                return new Route(driver.current.body(), List.of(initial, terminal), List.of(model),
                                 List.of(model, model));
            })
            .toList();
    }

    private static CoordinationSchedule selected(World world, List<Route> routes, long work,
                                                 long bytes) {
        return selected(
            CoordinationSchedule.open(world, CALENDAR, routes, SETTINGS, SearchStrategy.A_STAR,
                                      new Limits(work, bytes, BYTES, BYTES, 2, SEARCH)));
    }

    private static CoordinationSchedule selected(CoordinationSchedule.Build build) {
        JniGroupStartContract.require(build.status() == Availability.READY, build.toString());
        var calendar = build.schedule().orElseThrow();
        try {
            var found = calendar.advance(16);
            JniGroupStartContract.require(found.phase() == SearchQuery.Phase.FOUND &&
                                              calendar.select() == Availability.READY,
                                          found.toString());
            return calendar;
        } catch (Throwable failure) {
            calendar.close();
            throw failure;
        }
    }

    private static List<Member> members(Fixture fixture) {
        return List.of(new Member(fixture.owners.get(0), fixture.drivers.get(0).current),
                       new Member(fixture.owners.get(1), fixture.drivers.get(1).current));
    }

    private static void check(CoordinationReplay.Report report, Status expected, long next) {
        JniGroupStartContract.require(report.status() == expected && report.nextSlot() == next,
                                      expected + " at slot " + next + ", received " + report);
    }

    private static void composition() {
        try (var fixture = fresh();
             var calendar = selected(new World(), routes(fixture), WORK, BYTES)) {
            var cursor = calendar.replay();
            JniGroupStartContract.require(calendar.replay() == cursor && cursor.nextSlot() == 0,
                                          "one cursor on the same calendar");
            var selected = calendar.slot(0).slot().orElseThrow().progress();
            long[] progress = {-7, -8, -9};
            check(cursor.open(members(fixture), progress), Status.READY, 0);
            JniGroupStartContract.require(progress[0] == selected[0] &&
                                              progress[1] == selected[1] && progress[2] == -9,
                                          "opening writes only the prefix in route order");
            progress[0] = -6;
            check(cursor.open(members(fixture), progress), Status.INVALID, 0);
            JniGroupStartContract.require(progress[0] == -6, "duplicate open preserves output");
            check(cursor.settle(fixture.owners), Status.AWAITING_BOUNDARY, 0);
            check(cursor.approve(0, fixture.owners.get(0), fixture.drivers.get(0).current),
                  Status.REFUSED, 0);
            fixture.prepareBegins();
            for (int i = 0; i < fixture.owners.size(); ++i)
                check(cursor.approve(i, fixture.owners.get(i), fixture.drivers.get(i).current),
                      Status.READY, 0);
            check(cursor.settle(fixture.owners), Status.AWAITING_RECEIPT, 0);
            fixture.untouched();
        }
        try (var fixture = fresh()) {
            var state = fixture.drivers.getFirst().current.state();
            var model = fixture.model.info().model();
            var empty = new Route(1, List.of(state), List.of(), List.of(model));
            try (var calendar = selected(new World(), List.of(empty), WORK, BYTES)) {
                long[] tail = {-1};
                check(calendar.replay().open(List.of(), tail), Status.COMPLETED, 0);
                JniGroupStartContract.require(tail[0] == -1, "no-edge replay writes no progress");
            }
        }
    }

    private static void contracts() {
        try (var fixture = fresh()) {
            var world = new World();
            var routes = new ArrayList<>(routes(fixture));
            var first = routes.getFirst();
            routes.set(0, new Route(first.body(), first.states(), List.of(new Revision(999, 1)),
                                    first.holdModels()));
            try (var calendar = selected(world, routes, WORK, BYTES)) {
                var cursor = calendar.replay();
                long[] shortOutput = {-1};
                var before = calendar.read().resources().work();
                var shortOpen = cursor.open(members(fixture), shortOutput);
                check(shortOpen, Status.STATE_LIMIT, 0);
                JniGroupStartContract.require(shortOpen.work() == before && shortOutput[0] == -1,
                                              "short output refuses before capture or work");
                long[] progress = {-3, -4};
                check(cursor.open(members(fixture).reversed(), progress), Status.INVALID, 0);
                JniGroupStartContract.require(progress[0] == -3 && progress[1] == -4,
                                              "invalid bindings leave decoded progress private");
                check(cursor.open(members(fixture), progress), Status.READY, 0);
                fixture.prepareBegins();
                check(cursor.approve(0, fixture.owners.getFirst(),
                                     fixture.drivers.getFirst().current),
                      Status.REFUSED, 0);
                var second = fixture.drivers.get(1).current;
                var changed = new Observation(second.body(), second.source(), second.version() + 1,
                                              second.time(), second.state(), second.owner());
                check(cursor.approve(1, fixture.owners.get(1), changed), Status.REFUSED, 0);
                world.revise();
                check(cursor.approve(1, fixture.owners.get(1), second), Status.STALE, 0);
                fixture.untouched();
            }
        }
    }

    private static void ownership() throws InterruptedException {
        try (var fixture = fresh(); var replacement = fresh();
             var calendar = selected(new World(), routes(fixture), WORK, BYTES)) {
            var cursor = calendar.replay();
            check(cursor.open(members(fixture)), Status.READY, 0);
            replacement.prepareBegins();
            check(cursor.approve(0, replacement.owners.getFirst(),
                                 replacement.drivers.getFirst().current),
                  Status.STALE, 0);
            check(cursor.settle(replacement.owners), Status.STALE, 0);
            check(cursor.settle(fixture.owners.reversed()), Status.STALE, 0);
            var foreign = new AtomicReference<Throwable>();
            Thread
                .startVirtualThread(() -> {
                    try {
                        cursor.settle(fixture.owners);
                    } catch (Throwable error) {
                        foreign.set(error);
                    }
                })
                .join();
            JniGroupStartContract.require(foreign.get() instanceof WrongThreadException,
                                          "cursor remains owner-thread confined");
            fixture.plans.getFirst().close();
            JniGroupStartContract.expect(IllegalStateException.class,
                                         () -> cursor.settle(fixture.owners));
            JniGroupStartContract.require(cursor.nextSlot() == 0,
                                          "closed owner never advances the cursor");
            calendar.close();
            JniGroupStartContract.expect(IllegalStateException.class, cursor::nextSlot);
        }
    }

    private static void resources() {
        try (var fixture = fresh()) {
            long exactWork;
            long calendarPeak;
            var routes = routes(fixture);
            try (var size = selected(new World(), routes, WORK, BYTES)) {
                calendarPeak = size.read().resources().peakStorageBytes();
                var open = size.replay().open(members(fixture));
                check(open, Status.READY, 0);
                exactWork = open.work();
            }
            var projectionWork = exactWork + routes.size();
            try (var exact = selected(new World(), routes, projectionWork, BYTES)) {
                long[] progress = {-1, -1};
                var opened = exact.replay().open(members(fixture), progress);
                check(opened, Status.READY, 0);
                JniGroupStartContract.require(opened.work() == projectionWork && progress[0] == 0 &&
                                                  progress[1] == 0,
                                              "projection uses exactly one credit per route");
                check(exact.replay().settle(fixture.owners), Status.WORK_LIMIT, 0);
            }
            try (var tight = selected(new World(), routes, projectionWork - 1, BYTES)) {
                long[] progress = {-1, -2};
                check(tight.replay().open(members(fixture), progress), Status.WORK_LIMIT, 0);
                JniGroupStartContract.require(progress[0] == -1 && progress[1] == -2,
                                              "work refusal leaves the whole output intact");
            }
            try (var tight = selected(new World(), routes, WORK, calendarPeak)) {
                long[] progress = {-1, -2};
                check(tight.replay().open(members(fixture), progress), Status.MEMORY_LIMIT, 0);
                JniGroupStartContract.require(progress[0] == -1 && progress[1] == -2,
                                              "native memory refusal leaves the output intact");
            }
            fixture.untouched();
        }
    }

    private static List<Command> prepareAdvances(Fixture fixture) {
        var commands = new ArrayList<Command>(2);
        for (int i = 0; i < fixture.owners.size(); ++i)
            commands.add(fixture.owners.get(i)
                             .propose(fixture.drivers.get(i).current, STEP)
                             .command()
                             .orElseThrow());
        return commands;
    }

    private static void consumers(boolean parity) {
        var world = new World();
        var factory = new DelegatingSearchFixture();
        try (var fixture = fresh();
             var registry = parity ? null : JniCoordinationScheduleContract.registered(factory);
             var calendar =
                 parity ? selected(world, routes(fixture), WORK, BYTES)
                        : selected(CoordinationSchedule.open(
                              world, CALENDAR, routes(fixture), SETTINGS, HOST_STRATEGY, registry,
                              new Limits(WORK, BYTES, BYTES, BYTES, 2, SEARCH)))) {
            if (registry != null) {
                JniGroupStartContract.require(factory.created == 1 && factory.copied == 1 &&
                                                  factory.closed == 1,
                                              "custom solver selected its path before replay");
                registry.close();
            }
            var cursor = calendar.replay();
            var revision = calendar.read().revision();
            var slot = parity ? calendar.slot(0).slot().orElseThrow() : null;
            long[] progress = {-1, -2};
            var opened = cursor.open(members(fixture), progress);
            check(opened, Status.READY, 0);
            JniGroupStartContract.require(progress[0] == 0 && progress[1] == 0,
                                          "read the starting positions from the same open");
            fixture.prepareBegins();
            var firstApproved =
                cursor.approve(0, fixture.owners.getFirst(), fixture.drivers.getFirst().current);
            var secondApproved =
                cursor.approve(1, fixture.owners.get(1), fixture.drivers.get(1).current);
            check(firstApproved, Status.READY, 0);
            check(secondApproved, Status.READY, 0);
            JniGroupStartContract.require(
                fixture.shared(JniGroupStartContract.proof(WORK, BYTES)).status() == READY,
                "physical group admitted using existing proof");
            fixture.untouched();
            fixture.apply(fixture.commands);
            for (int tick = 0; tick < DURATION / STEP - 1; ++tick)
                fixture.apply(prepareAdvances(fixture));
            var commands = prepareAdvances(fixture);
            var second = fixture.owners.get(1);
            var driver = fixture.drivers.get(1);
            var firstCommand = commands.getFirst();
            var first = fixture.owners.getFirst();
            var firstDriver = fixture.drivers.getFirst();
            var firstReference = ExecutionDriver.references(first, firstCommand);
            var secondReference = ExecutionDriver.references(second, commands.get(1));
            var arrived = firstDriver.apply(firstCommand, firstReference);
            var receipt = driver.apply(commands.get(1), secondReference);
            first.acknowledge(arrived);
            second.acknowledge(new Receipt(receipt.execution(), receipt.sequence(),
                                           Disposition.UNKNOWN, Issue.OUTCOME_UNKNOWN,
                                           receipt.movement(), Optional.empty()));
            world.revise();
            var unknown = cursor.settle(fixture.owners);
            check(unknown, Status.AWAITING_RECEIPT, 0);
            ExecutionDriver.expectRetained(fixture.plans.get(1));
            int applied = driver.effects;
            second.acknowledge(
                new Receipt(receipt.execution(), receipt.sequence() + 1, receipt.disposition(),
                            receipt.issue(), receipt.movement(), receipt.observation(),
                            receipt.regionalRevision(), receipt.regionalContinuation(),
                            receipt.coordination(), receipt.steeringBoundary()));
            var wrong = cursor.settle(fixture.owners);
            check(wrong, Status.AWAITING_RECEIPT, 0);
            second.acknowledge(receipt);
            var settled = cursor.settle(fixture.owners);
            check(settled, Status.COMPLETED, 1);
            JniGroupStartContract.require(
                driver.effects == applied && driver.current.owner().isEmpty() &&
                    firstDriver.current.time() == DURATION && driver.current.time() == DURATION,
                "both genuine receipts settle once after the old world changes");
            var afterStale = new long[] {-1, -2};
            check(cursor.open(members(fixture), afterStale), Status.STALE, 1);
            JniGroupStartContract.require(afterStale[0] == -1 && afterStale[1] == -2 &&
                                              progress[0] == 0 && progress[1] == 0,
                                          "stale open preserves prior and current output");
            var stale = calendar.slot(0);
            JniGroupStartContract.require(stale.status() == Availability.STALE &&
                                              stale.slot().isEmpty(),
                                          "a completed old slot remains stale for publication");
            if (parity) {
                var a = first.report().arrival().orElseThrow();
                var b = second.report().arrival().orElseThrow();
                int mask = (slot.moving()[0] ? 1 : 0) | (slot.moving()[1] ? 2 : 0);
                System.out.printf(
                    Locale.ROOT,
                    "coordination-replay-parity rev=%d/%d slot=%d time=%.3f-%.3f progress=%d,%d moving=%d open=%s approve=%s,%s unknown=%s wrong=%s close=REFUSED receipt=%s next=%d stale=%s arrivals=%d:%.3f:%.3f:%d,%d:%.3f:%.3f:%d%n",
                    revision.identity(), revision.revision(), slot.index(), slot.begin(),
                    slot.end(), progress[0], progress[1], mask, opened.status(),
                    firstApproved.status(), secondApproved.status(), unknown.status(),
                    wrong.status(), settled.status(), cursor.nextSlot(), stale.status(), a.body(),
                    a.time(), a.state().position().x(), firstDriver.effects, b.body(), b.time(),
                    b.state().position().x(), driver.effects);
            }
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        switch (args[args.length - 1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers(false);
        case "parity" -> consumers(true);
        default -> throw new AssertionError("Unknown coordination replay category");
        }
        System.out.println("PASS coordination replay " + args[args.length - 1]);
    }
}
