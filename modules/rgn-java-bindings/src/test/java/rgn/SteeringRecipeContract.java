// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.Facing;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.FacingSettings;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.TimeModel;
import rgn.motion.steering.Steering.Velocity;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

public final class SteeringRecipeContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), TARGET = new Vec3(10, 0, 0);
    private static final Epoch EPOCH = new Epoch(new Revision(1, 1), 2);
    private static final SteeringRecipe.Limits SETUP = new SteeringRecipe.Limits(128, 8192, 4096, 2048);
    private static final Steering.Limits USE = new Steering.Limits(3, 64, 8192, 0, 0, 2048);
    private static final CompositionSettings NO_SETTINGS =
        new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty());
    private SteeringRecipeContract() {}
    public static void main(String[] args) throws Exception {
        if (args.length == 2) BindingPackageContract.verifyPackage(args);
        var steering = Steering.load(Path.of(args[0]));
        axes(steering); ownership(); validity(); resources(); composition(steering);
        System.out.println("PASS recipe: axes, ownership/thread, validity, resources, composition");
    }
    private static Input input(Steering.Limits limits) {
        return new Input(new State(ZERO, ZERO, OptionalLong.empty(), 0), new Revision(5, 2), EPOCH, .25,
            new Settings(10, 100, 0, 1, OptionalDouble.empty(), null, null, OptionalDouble.empty(),
                new FacingSettings(2, 4, 100)), limits);
    }
    private static ExtendedComposition intent(String linear) {
        return new ExtendedComposition(new Composition(new Target(TARGET, null), null, null, null, null),
            linear, null, null, OptionalDouble.empty(), null, null, null, null, NO_SETTINGS);
    }
    private static SteeringRecipe open() {
        return SteeringRecipe.builder(SETUP).linear(new String("rgn.seek")).build().recipe().orElseThrow();
    }
    private static void axes(Steering steering) {
        try (var recipe = open()) {
            require(recipe.axes().linear().orElseThrow().equals("rgn.seek")
                && recipe.axes().radial().isEmpty() && !recipe.axes().normalVelocity(), "native inspection");
            var request = input(USE);
            var actual = recipe.compose(request, intent(null)).preference();
            var expected = steering.composeExtended(request, intent("rgn.seek")).preference();
            require(actual.status() == Status.READY &&
                        actual.velocity().orElseThrow().equals(
                            new Vec3(request.settings().maximumSpeed(), 0, 0)) &&
                        actual.velocity().equals(expected.velocity()) &&
                        actual.configuration().orElseThrow().equals(request.configuration()),
                    "native seek preserves configured speed, direction and revision");
        }
    }
    private static void ownership() throws Exception {
        var builder = SteeringRecipe.builder(SETUP).linear("rgn.seek");
        var built = builder.build();
        try { builder.linear("rgn.flee"); throw new AssertionError("sealed builder accepted"); }
        catch (IllegalStateException expected) {}
        var recipe = built.recipe().orElseThrow();
        var snapshot = recipe.axes();
        var failure = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try {
                try { recipe.compose(input(USE), intent(null)); throw new AssertionError("foreign compose"); }
                catch (IllegalStateException expected) {}
                try { recipe.close(); throw new AssertionError("foreign close"); }
                catch (IllegalStateException expected) {}
            } catch (Throwable thrown) { failure.set(thrown); }
        });
        thread.start(); thread.join();
        if (failure.get() != null) throw new AssertionError(failure.get());
        require(recipe.compose(input(USE), intent(null)).preference().status() == Status.READY, "preserved owner");
        recipe.close(); recipe.close();
        require(snapshot.linear().orElseThrow().equals("rgn.seek"), "owned inspection survives close");
        try { recipe.compose(input(USE), intent(null)); throw new AssertionError("closed compose"); }
        catch (IllegalStateException expected) {}
    }
    private static void validity() {
        try (var recipe = open()) {
            var conflict = recipe.compose(input(USE), intent("rgn.flee"));
            require(conflict.preference().status() == Status.INVALID && conflict.preference().velocity().isEmpty(),
                    "no overwrite");
            require(recipe.compose(input(USE), intent("")).preference().status() == Status.INVALID, "empty is invalid");
            var extraAxis = new ExtendedComposition(
                new Composition(new Target(TARGET, null), "rgn.seek", null, null, null), null, null,
                null, OptionalDouble.empty(), null, null, null, null, NO_SETTINGS);
            var unexpected = recipe.compose(input(USE), extraAxis).preference();
            require(unexpected.status() == Status.INVALID && unexpected.velocity().isEmpty(),
                    "an undeclared axis cannot publish a preference");
        }
        var unknown = SteeringRecipe.builder(SETUP).linear("unknown").build();
        require(unknown.recipe().isEmpty() && unknown.report().issue() == Issue.UNKNOWN_STRATEGY, "unknown");
        var incompatible = SteeringRecipe.builder(SETUP).linear("rgn.seek").radial("rgn.seek").build();
        require(incompatible.recipe().isEmpty() && incompatible.report().status() == Status.INVALID, "bases");
        var passiveCorrection = SteeringRecipe.builder(SETUP)
                                    .drive("rgn.coast").tangential("rgn.strafe").build();
        require(passiveCorrection.recipe().isEmpty() &&
                    passiveCorrection.report().issue() == Issue.INCOMPATIBLE_AXIS,
                "JNI rejects passive drive with an active translation correction at setup");
        try (var passiveTurn = SteeringRecipe.builder(SETUP)
                                   .drive("rgn.coast").facing("rgn.face-target")
                                   .build().recipe().orElseThrow()) {
            require(passiveTurn.axes().facing().orElseThrow().equals("rgn.face-target"),
                    "passive drive accepts an independent angular strategy");
        }
        var malformed = SteeringRecipe.builder(SETUP).linear("\ud800").build();
        require(malformed.recipe().isEmpty() && malformed.report().status() == Status.INVALID, "UTF16 refusal");
    }
    private static void resources() {
        var baseline = SteeringRecipe.builder(SETUP).linear("rgn.seek").build();
        var measured = baseline.report(); baseline.recipe().orElseThrow().close();
        var exactLimits = new SteeringRecipe.Limits(128, measured.peakBytes(), measured.wireBytes(), measured.work());
        var exact = SteeringRecipe.builder(exactLimits).linear("rgn.seek").build();
        try (var recipe = exact.recipe().orElseThrow()) {
            require(exact.report().status() == Status.READY && measured.handleBytes() > 0
                && measured.quotaControlBytes() > 0, "exact native and wire limits");
            var composed = recipe.compose(input(USE), intent(null));
            long work = composed.preference().work();
            var exactUse = new Steering.Limits(3, 64, 8192, 0, 0, work);
            require(recipe.compose(input(exactUse), intent(null)).preference().status() == Status.READY, "exact use");
            var lessUse = new Steering.Limits(3, 64, 8192, 0, 0, work - 1);
            var refusedUse = recipe.compose(input(lessUse), intent(null)).preference();
            require(refusedUse.status() == Status.WORK_LIMIT && refusedUse.velocity().isEmpty(),
                    "one less credit leaves the preference empty");
        }
        var lessWork = new SteeringRecipe.Limits(128, 8192, 4096, measured.work() - 1);
        require(SteeringRecipe.builder(lessWork).linear("rgn.seek").build().report().status() == Status.WORK_LIMIT,
            "one less setup credit");
        var lessBytes = new SteeringRecipe.Limits(128, measured.peakBytes() - 1, 4096, 2048);
        require(SteeringRecipe.builder(lessBytes).linear("rgn.seek").build().report().status() == Status.MEMORY_LIMIT,
            "one less payload byte");
        var lessWire = new SteeringRecipe.Limits(128, 8192, measured.wireBytes() - 1, 2048);
        var refused = SteeringRecipe.builder(lessWire).linear("rgn.seek").build();
        require(refused.recipe().isEmpty() && refused.report().status() == Status.MEMORY_LIMIT
            && refused.report().wireBytes() <= measured.wireBytes() - 1
            && refused.report().peakBytes() == 0, "wire refuses before native publication");
        System.out.println("recipe setup " + measured);
    }
    private static ExtendedComposition facingIntent(String faceKey, String driveKey, Epoch observedEpoch) {
        return new ExtendedComposition(
            new Composition(new Target(TARGET, null), null, null, null,
                new Facing(faceKey, new FacingObservation(new Vec3(0,0,1), ZERO, observedEpoch, null),
                    null, null, null, null)),
            null, null, new Drive(driveKey, EPOCH, new Velocity(new Vec3(2,0,0))),
            OptionalDouble.empty(), null, null, null, null, NO_SETTINGS);
    }
    private static void composition(Steering steering) {
        try (var recipe = SteeringRecipe.builder(SETUP).drive("rgn.move-velocity")
                             .facing("rgn.face-target").build().recipe().orElseThrow()) {
            var request = input(USE);
            var actual = recipe.compose(request, facingIntent(null, null, EPOCH));
            var expected = steering.composeExtended(
                request, facingIntent("rgn.face-target", "rgn.move-velocity", EPOCH));
            require(actual.preference().status() == Status.READY && actual.preference().angularVelocity().isPresent()
                && actual.preference().velocity().equals(expected.preference().velocity())
                && actual.preference().angularVelocity().equals(expected.preference().angularVelocity()), "two axes");
            var turn = actual.preference().angularVelocity().orElseThrow();
            double expectedTurn = Math.PI / (2 * request.settings().facing().responseTime());
            require(actual.preference().velocity().orElseThrow().equals(new Vec3(2, 0, 0)) &&
                        turn.x() == 0 && turn.z() == 0 && Math.abs(turn.y() - expectedTurn) < 1e-11,
                    "velocity and quarter turn follow the configured drive and facing");
            var stale =
                recipe.compose(request, facingIntent(null, null, new Epoch(EPOCH.frame(), 1.75)));
            require(stale.preference().status() == Status.STALE && stale.preference().issue() == Issue.STALE_FACING
                && stale.preference().velocity().isEmpty(), "no refreshing epoch");
            var missing = recipe.compose(request, intent(null)).preference();
            require(missing.status() == Status.MISSING_DATA && missing.velocity().isEmpty(),
                    "missing observation blocks leave the preference empty");
        }
        var gains = new SpringSettings(4, 4, .5, OptionalDouble.empty());
        try (var recipe = SteeringRecipe.builder(SETUP).linear("rgn.spring").build().recipe().orElseThrow()) {
            var motion = new TargetMotion(ZERO, EPOCH.frame(), new Revision(2,1), 2, 3, TimeModel.LINEAR);
            var axes = new Composition(new Target(TARGET, motion), null, null, null, null);
            var borrowed = new ExtendedComposition(axes, null, null, null, OptionalDouble.empty(),
                null, null, null, null, NO_SETTINGS);
            var explicit = new ExtendedComposition(axes, "rgn.spring", null, null, OptionalDouble.empty(),
                null, null, null, null, NO_SETTINGS);
            var actual = recipe.compose(input(USE), borrowed, gains);
            var expected = steering.composeExtended(input(USE), explicit, gains);
            require(actual.preference().status() == Status.READY
                && actual.preference().velocity().equals(expected.preference().velocity()), "native spring");
        }
    }
    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
