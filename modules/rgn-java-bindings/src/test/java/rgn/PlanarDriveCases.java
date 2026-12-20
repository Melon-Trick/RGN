// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.motion.controls.PlanarControls;
import rgn.motion.controls.PlanarDrive.Actuation;
import rgn.motion.controls.PlanarDrive.Applied;
import rgn.motion.controls.PlanarDrive.Axes;
import rgn.motion.controls.PlanarDrive.Gate;
import rgn.motion.controls.PlanarDrive.Input;
import rgn.motion.controls.PlanarDrive.Response;
import rgn.motion.controls.PlanarDrive.Settings;
import rgn.motion.controls.PlanarDrive.Status;
import rgn.motion.controls.PlanarDrive.Target;
import rgn.motion.controls.PlanarDrive.Weights;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.support.Revision;

final class PlanarDriveCases {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), X = new Vec3(1, 0, 0),
                              Y = new Vec3(0, 1, 0), Z = new Vec3(0, 0, 1);
    private static final Revision SOURCE = new Revision(2, 3), OWNER = new Revision(8, 9);
    private static final Observation START = observation(1, 1, ZERO, ZERO);
    private PlanarDriveCases() {}

    private static void require(boolean passed, String message) {
        if (!passed)
            throw new AssertionError(message);
    }

    private static Observation observation(long version, double time, Vec3 position,
                                           Vec3 velocity) {
        return new Observation(1, SOURCE, version, time,
                               new State(position, velocity, OptionalLong.of(4), 0),
                               Optional.of(OWNER));
    }

    static Settings policy(boolean analog) {
        return new Settings(new PlanarControls.Settings(Y, .001, 1e-12, true),
                            analog ? Actuation.ANALOG : Actuation.DISCRETE,
                            new Response(1, 160, 4, 10, analog ? .02 : 0),
                            new Weights(.2, 1, 0, 0, analog ? .00002 : .09, .1, .25));
    }

    static Input sample(Vec3 desired, Gate gate, Optional<Applied> applied) {
        return new Input(
            START, X, 0, .05,
            new Target(desired.multiply(.05), desired, X, ZERO, 1, 0, OptionalDouble.empty()), gate,
            applied);
    }

    static void feedback(PlanarControls controls) {
        var settings = policy(false);
        var desired = new Vec3(1, 0, .42);
        var held = new Applied(1, SOURCE, OWNER, 1, new Axes(1, 0), .95);
        for (var gate : new Gate[] {Gate.ACTIVE, Gate.PROTECTED_PHASE, Gate.DISCONTINUITY}) {
            var command = controls.drive(settings, sample(desired, gate, Optional.of(held)))
                              .command()
                              .orElseThrow();
            require(command.retained() == (gate == Gate.ACTIVE) &&
                        command.axes().lateral() == (gate == Gate.ACTIVE ? 0 : 1),
                    "preference only in a continuous phase");
        }
        var delayed = new Applied(1, SOURCE, OWNER, 2, held.axes(), .95);
        var foreign = new Applied(1, SOURCE, new Revision(8, 10), 1, held.axes(), .95);
        for (var ignored : new Applied[] {delayed, foreign}) {
            var command =
                controls.drive(settings, sample(desired, Gate.ACTIVE, Optional.of(ignored)))
                    .command()
                    .orElseThrow();
            require(!command.retained() && command.axes().lateral() == 1,
                    "stale identity rejected");
        }
    }

    static void safety(PlanarControls controls) {
        for (var gate : new Gate[] {Gate.MANUAL, Gate.STALE, Gate.DANGER}) {
            var result = controls.drive(policy(false), sample(X, gate, Optional.empty()));
            require(result.status().name().equals(gate.name()) && result.command().isEmpty(),
                    "veto");
        }
        var invalid = new Settings(policy(false).layout(), Actuation.DISCRETE,
                                   new Response(0, 1, 1, 1, 0), policy(false).weights());
        require(!invalid.valid() &&
                    controls.drive(invalid, sample(X, Gate.ACTIVE, Optional.empty())).status() ==
                        Status.INVALID_SETTINGS,
                "delegate validity");
    }

    static void limits(PlanarControls controls) {
        for (boolean analog : new boolean[] {false, true}) {
            var settings = policy(analog);
            require(settings.valid(), "valid settings");
            var target = new Target(X.multiply(.05), X, Z, ZERO, 1, 0, OptionalDouble.of(.01));
            var aligned = controls
                              .drive(settings, new Input(START, X, 0, .05, target, Gate.ACTIVE,
                                                         Optional.empty()))
                              .command()
                              .orElseThrow();
            require(aligned.axes().equals(new Axes(0, 0)) && aligned.turnRate() == .5,
                    "align first");
            var exit = new Target(X.multiply(.05), X, X, Z, 1, 1.1, OptionalDouble.empty());
            var refused = controls.drive(
                settings, new Input(START, X, 0, .05, exit, Gate.ACTIVE, Optional.empty()));
            require(refused.status() == Status.UNREACHABLE && refused.command().isEmpty(),
                    "infeasible exit");
            var advance = controls.drive(settings, sample(X, Gate.ACTIVE, Optional.empty()))
                              .command()
                              .orElseThrow();
            require(advance.predictedVelocity().sameCoordinates(X) &&
                        advance.predictedPosition().sameCoordinates(X.multiply(.05)),
                    "predicted movement");
        }
    }

    static void tracking(PlanarControls controls) {
        for (var view : new Vec3[] {X, Z, new Vec3(-1, 0, 0)})
            for (int hz : new int[] {20, 40, 80})
                for (boolean analog : new boolean[] {false, true})
                    route(controls, view, hz, analog);
    }

    private static void route(PlanarControls controls, Vec3 view, int hz, boolean analog) {
        var settings = policy(analog);
        var right = view.cross(Y);
        var bisector = view.add(view.add(right).unit().orElseThrow()).multiply(.5);
        var observed = START;
        var guide = ZERO;
        Optional<Applied> applied = Optional.empty();
        double step = 1.0 / hz;
        for (int tick = 0; tick < 3 * hz; ++tick) {
            boolean exit = tick >= 2 * hz;
            var reference = exit ? right : tick < hz ? bisector : view;
            guide = guide.add(reference.multiply(step));
            var desired =
                exit ? reference : reference.add(right.multiply(tick % 2 == 0 ? -.015 : .015));
            var target = new Target(guide, desired, view, exit ? right : ZERO, 1, exit ? 1 : 0,
                                    OptionalDouble.empty());
            var input = new Input(observed, view, 0, step, target,
                                  exit ? Gate.PROTECTED_PHASE : Gate.ACTIVE, applied);
            var result = controls.drive(settings, input);
            require(result.status() == Status.READY, "native tracking decision");
            var command = result.command().orElseThrow();
            var axes = command.axes();
            System.out.printf("rgn-planar %d %d %d %d %d %d %d%n", hz, analog ? 1 : 0, tick,
                              Math.round(axes.longitudinal() * 1e9),
                              Math.round(axes.lateral() * 1e9),
                              Math.round(command.turnRate() * 1e9), command.retained() ? 1 : 0);
            var requested = view.multiply(axes.longitudinal()).add(right.multiply(axes.lateral()));
            var velocity = requested.divide(Math.max(1, requested.length()));
            var position = observed.state().position().add(velocity.multiply(step));
            require(command.predictedPosition().subtract(position).length() < 1e-12,
                    "observed motion");
            double since = applied.isPresent() && applied.get().axes().equals(axes)
                               ? applied.get().heldSince()
                               : observed.time();
            observed =
                observation(observed.version() + 1, observed.time() + step, position, velocity);
            applied = Optional.of(new Applied(1, SOURCE, OWNER, observed.version(), axes, since));
        }
        require(observed.state().position().subtract(guide).length() < .005, "observed goal");
    }
}
