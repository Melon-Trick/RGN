package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveConfig;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveEventType;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveState;
import fr.vriege.beyondthestar.navigation.navigator.NavigationNavigator;
import fr.vriege.beyondthestar.navigation.navigator.NavigatorOutput;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.world.ModifierVolume;
import fr.vriege.beyondthestar.navigation.world.UsagePolicy;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaNavigatorTest {
    private JavaNavigatorTest() {}

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static NavigatorOutput ready(NavigationNavigator navigator, Vec3 position) {
        long end = System.nanoTime() + TimeUnit.SECONDS.toNanos(5);
        NavigatorOutput frame;
        do {
            frame = navigator.update(MovementState.stationaryAt(position), .01F);
            Thread.yield();
        } while (frame.state() == NavigationMoveState.AWAITING_PATH && System.nanoTime() < end);
        check(frame.state() != NavigationMoveState.AWAITING_PATH, "worker completion timeout");
        return frame;
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var start = new Vec3(1.5F, 3.5F, 3.5F);
        var goal = new Vec3(8.5F, 3.5F, 3.5F);
        var last = new Vec3(12.5F, 3.5F, 3.5F);
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(16, 8, 8));
        var policy = NavigationMoveConfig.configure(s -> s.arrivalDistance(.25F)
                .maximumInterVolumeGap(0)
                .trackedTargetRepathDistance(.5F)
                .replanCheckInterval(.01F)
                .maximumReplans(1)
                .queryPriority(-1)
                .maximumQueryRuntimeMs(2000)
                .usage(UsagePolicy.defaults())
                .query(q -> q.maximumExpandedNodes(100000)));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var world = sdk.createWorld();
                var workers = sdk.createScheduler(new SchedulerConfig(1, 16));
                var modifiers = sdk.modifiers(32)) {
            world.addVolume(volume);
            try (var navigator =
                    world.navigator(workers, AgentProfile.defaults(), MovementControllerConfig.defaults(), modifiers)) {
                check(navigator.info().state() == NavigationMoveState.IDLE && !navigator.cancel(), "idle state");
                long request = navigator.moveThrough(start, List.of(goal, last), policy);
                check(
                        navigator.info().request() == request
                                && ready(navigator, start).state() == NavigationMoveState.MOVING,
                        "async itinerary");
                check(navigator.setLookTarget(new Vec3(1.5F, 7.5F, 3.5F)), "look target");
                var frame = navigator.update(MovementState.stationaryAt(start), .01F);
                check(
                        frame.destinationsRemaining() == 2
                                && frame.movement().desiredForward().y() > .99F,
                        "queue and look command");
                check(navigator.setLookTarget(null), "clear look");
                navigator.update(MovementState.stationaryAt(goal), .01F);
                check(ready(navigator, goal).destinationsRemaining() == 1, "advance itinerary");
                check(navigator.appendDestination(new Vec3(14.5F, 3.5F, 3.5F)), "append destination");
                navigator.update(MovementState.stationaryAt(last), .01F);
                ready(navigator, last);
                check(
                        navigator
                                        .update(MovementState.stationaryAt(new Vec3(14.5F, 3.5F, 3.5F)), .01F)
                                        .state()
                                == NavigationMoveState.SUCCEEDED,
                        "finish itinerary");
                var events = navigator.drainEvents();
                check(
                        events.stream()
                                                .filter(e -> e.type() == NavigationMoveEventType.DESTINATION_REACHED)
                                                .count()
                                        == 3
                                && events.getLast().type() == NavigationMoveEventType.COMPLETED
                                && navigator.drainEvents().isEmpty(),
                        "ordered drained lifecycle");
                navigator.reset();
                check(navigator.info().request() == 0 && navigator.info().state() == NavigationMoveState.IDLE, "reset");
                navigator.track(start, start, policy);
                check(ready(navigator, start).state() == NavigationMoveState.HOLDING, "holding target");
                check(navigator.updateTrackedTarget(goal) && !navigator.appendDestination(last), "tracking operations");
                navigator.update(MovementState.stationaryAt(start), .01F);
                check(ready(navigator, start).state() == NavigationMoveState.MOVING, "resume tracking");
                check(navigator.stop() && navigator.info().state() == NavigationMoveState.SUCCEEDED, "stop");
                navigator.moveTo(start, goal, policy);
                ready(navigator, start);
                volume.setOccupied(14, 6, 6, true);
                check(
                        navigator
                                        .update(MovementState.stationaryAt(start), .01F)
                                        .state()
                                == NavigationMoveState.AWAITING_PATH,
                        "edited world triggers replan");
                check(ready(navigator, start).replanCount() == 1, "retained replan count");
                volume.setOccupied(14, 6, 5, true);
                check(
                        navigator
                                        .update(MovementState.stationaryAt(start), .01F)
                                        .state()
                                == NavigationMoveState.FAILED,
                        "replan budget");
                check(
                        navigator.drainEvents().stream()
                                .anyMatch(e -> e.type() == NavigationMoveEventType.FAILED
                                        && e.pathStatus() == PathResultStatus.BUDGET_EXCEEDED
                                        && !e.message().isEmpty()),
                        "failure diagnosis");
                navigator.reset();
                modifiers.add(ModifierVolume.at(bounds).usageFlags(1));
                navigator.moveTo(
                        start,
                        goal,
                        s -> s.maximumQueryRuntimeMs(2000)
                                .usage(UsagePolicy.defaults().blocked(1)));
                check(
                        ready(navigator, start).state() == NavigationMoveState.FAILED,
                        "usage policy reaches native modifiers");
                navigator.reset();
                try {
                    navigator.moveThrough(start, List.of(), policy);
                    throw new AssertionError("empty itinerary accepted");
                } catch (NativeException failure) {
                    check(
                            failure.status() == NativeStatus.NOT_READY
                                    && navigator.info().state() == NavigationMoveState.IDLE,
                            "empty itinerary refusal");
                }
            }
        }
        // The worker callback outlives admission and every source handle.
        NavigationNavigator retained;
        var entered = new CountDownLatch(1);
        var resume = new CountDownLatch(1);
        var calls = new AtomicInteger();
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var world = sdk.createWorld();
                var workers = sdk.createScheduler(new SchedulerConfig(1, 16))) {
            world.addVolume(volume);
            retained = world.navigator(workers);
            retained.moveTo(
                    start,
                    goal,
                    s -> s.maximumQueryRuntimeMs(5000)
                            .query(q -> q.callbacks(p -> p.filter(c -> {
                                calls.incrementAndGet();
                                entered.countDown();
                                try {
                                    if (!resume.await(5, TimeUnit.SECONDS))
                                        throw new AssertionError("callback release timeout");
                                } catch (InterruptedException interrupted) {
                                    Thread.currentThread().interrupt();
                                    throw new IllegalStateException(interrupted);
                                }
                                return true;
                            }))));
            try {
                check(entered.await(5, TimeUnit.SECONDS), "worker entered callback");
            } catch (InterruptedException interrupted) {
                Thread.currentThread().interrupt();
                throw new AssertionError(interrupted);
            }
        } finally {
            resume.countDown();
        }
        try (retained) {
            check(
                    ready(retained, start).state() == NavigationMoveState.MOVING && calls.get() > 0,
                    "retained services and policy callbacks");
            check(retained.cancel() && !retained.cancel(), "cancellation idempotence");
            retained.reset();
            retained.moveTo(
                    start,
                    goal,
                    s -> s.maximumQueryRuntimeMs(2000)
                            .query(q -> q.callbacks(p -> p.filter(c -> {
                                throw new IllegalStateException("async policy failure");
                            }))));
            check(
                    ready(retained, start).state() == NavigationMoveState.FAILED,
                    "worker callback failure is a lifecycle result");
        }
        System.out.println("Java autonomous navigator contracts passed");
    }
}
