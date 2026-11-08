// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.Steering.Composition;
import rgn.Steering.Displacement;
import rgn.Steering.Epoch;
import rgn.Steering.Facing;
import rgn.Steering.FacingObservation;
import rgn.Steering.FacingSettings;
import rgn.Steering.Input;
import rgn.Steering.Issue;
import rgn.Steering.Limits;
import rgn.Steering.PredictionSettings;
import rgn.Steering.RangeSettings;
import rgn.Steering.Report;
import rgn.Steering.Settings;
import rgn.Steering.Target;
import rgn.Steering.TargetMotion;
import rgn.Steering.Term;
import rgn.Steering.TimeModel;

public final class SteeringContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 FORWARD = new Vec3(0, 0, 1);
    private static final Revision PROFILE = new Revision(5, 2);
    private static final Epoch EPOCH = new Epoch(new Revision(1, 1), 2);
    private static final Settings SETTINGS = new Settings(10, 100, 0, 1, OptionalDouble.empty(),
        new PredictionSettings(2, OptionalDouble.empty()), new RangeSettings(6, 7, 8, 2),
        OptionalDouble.of(2.5), new FacingSettings(2, 4, 100));
    private static final Limits LIMITS = new Limits(3, 32, 1024, 512, 0, 256);
    private static final List<Term> TERMS = List.of(new Term("rgn.seek", new Target(new Vec3(10, 0, 0), null), 1),
        new Term("rgn.seek", new Target(new Vec3(0, 0, 10), null), 3));

    private SteeringContract() {}

    public static void main(String[] args) throws Exception {
        var steering = Steering.load(Path.of(args[0]));
        weighted(steering);
        axes(steering);
        refusals(steering);
        resources(steering);
        System.out.println("Steering Java: weighted terms, observed axes, refusal diagnostics and budgets");
    }

    private static Input input(Limits limits) {
        return new Input(new State(ZERO, ZERO, OptionalLong.empty(), 0), PROFILE, EPOCH, .25, SETTINGS, limits);
    }

    private static void weighted(Steering steering) {
        var report = steering.evaluate(input(LIMITS), TERMS);
        require(report.status() == Status.READY && report.velocity().isPresent()
            && near(report.velocity().orElseThrow(), new Vec3(2.5, 0, 7.5))
            && report.angularVelocity().isEmpty() && report.configuration().orElseThrow().equals(PROFILE)
            && report.epoch().orElseThrow().equals(EPOCH) && report.work() > 0
            && report.conversionPeakBytes() > 0 && report.wireBytes() > 0, "weighted native preference");
    }

    private static Target movingTarget(double validUntil) {
        return new Target(new Vec3(9, 0, 0), new TargetMotion(new Vec3(.5, 0, .25),
            EPOCH.frame(), new Revision(2, 1), 2, validUntil, TimeModel.LINEAR));
    }

    private static Facing facing() {
        return new Facing("rgn.face-target", new FacingObservation(FORWARD, ZERO, EPOCH, null),
            UP, null, null, null);
    }

    private static void axes(Steering steering) {
        var report = steering.compose(input(LIMITS), new Composition(movingTarget(3),
            "rgn.maintain-range", "rgn.strafe", UP, facing()));
        require(report.status() == Status.READY && near(report.velocity().orElseThrow(), new Vec3(1.5, 0, -2.25))
            && near(report.angularVelocity().orElseThrow(), new Vec3(0, Math.PI / 4, 0))
            && report.conversionPeakBytes() == 0, "independent linear and angular preferences");
        var forecast = new Facing("rgn.look-ahead", facing().observed(), UP, null, null,
            new Displacement(new Vec3(2, 0, 0), 1, EPOCH));
        var look = steering.compose(input(LIMITS), new Composition(new Target(ZERO, null),
            null, null, null, forecast));
        require(look.status() == Status.READY && look.velocity().isEmpty()
            && near(look.angularVelocity().orElseThrow(), new Vec3(0, Math.PI / 4, 0)),
            "host forecast changes only the requested angular axis");
    }

    private static void refusals(Steering steering) {
        rejected(steering.evaluate(input(LIMITS), List.of(TERMS.getFirst(),
            new Term("inconnu-π", new Target(ZERO, null), 0))), Status.UNSUPPORTED, Issue.UNKNOWN_STRATEGY);
        var old = new Target(new Vec3(9, 0, 0), new TargetMotion(ZERO,
            EPOCH.frame(), new Revision(2, 1), 0, 1, TimeModel.LINEAR));
        rejected(steering.compose(input(LIMITS), new Composition(old,
            "rgn.maintain-range", null, null, facing())), Status.STALE, Issue.STALE_TARGET);
        rejected(steering.compose(input(LIMITS), new Composition(movingTarget(3),
            "rgn.seek", null, null, facing())), Status.INVALID, Issue.INCOMPATIBLE_AXIS);
    }

    private static void resources(Steering steering) {
        var conversion = steering.evaluate(input(new Limits(3, 32, 1024, 0, 0, 256)), TERMS);
        rejected(conversion, Status.MEMORY_LIMIT, Issue.NONE);
        require(conversion.conversionPeakBytes() == 0, "conversion refused before allocation");
        var work = steering.evaluate(input(new Limits(3, 32, 1024, 512, 0, 18)), TERMS);
        rejected(work, Status.WORK_LIMIT, Issue.NONE);
        require(work.work() == 18, "conversion and native computation spend the same grant");
        var wire = steering.evaluate(input(new Limits(3, 32, 0, 512, 0, 256)), TERMS);
        rejected(wire, Status.MEMORY_LIMIT, Issue.NONE);
        require(wire.work() == 0 && wire.wireBytes() == 0, "wire quota checked before allocation");
        rejected(steering.evaluate(input(new Limits(1, 32, 1024, 512, 0, 256)), TERMS),
            Status.MEMORY_LIMIT, Issue.TERM_LIMIT);
    }

    private static boolean near(Vec3 actual, Vec3 expected) {
        return Math.abs(actual.x() - expected.x()) < 1e-11 && Math.abs(actual.y() - expected.y()) < 1e-11
            && Math.abs(actual.z() - expected.z()) < 1e-11;
    }

    private static void rejected(Report report, Status status, Issue issue) {
        require(report.status() == status && report.issue() == issue
            && report.velocity().isEmpty() && report.angularVelocity().isEmpty(), report.toString());
    }

    private static void require(boolean value, String message) {
        if (!value) {
            throw new AssertionError(message);
        }
    }
}
