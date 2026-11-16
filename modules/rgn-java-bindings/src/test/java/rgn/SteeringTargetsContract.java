// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.AbstractList;
import java.util.Iterator;
import java.util.List;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Lead;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.Term;
import rgn.motion.steering.Steering.TimeModel;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringTargets.CollectionLimits;
import rgn.motion.steering.SteeringTargets.Destinations;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.SteeringTargets.LocalPose;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.SteeringTargets.Region;
import rgn.motion.steering.SteeringTargets.RegionRelation;
import rgn.motion.steering.SteeringTargets.Sample;
import rgn.motion.steering.SteeringTargets.Trail;
import rgn.motion.steering.SteeringTargets.TrailSample;
import rgn.motion.steering.SteeringTargets.TrailSettings;
import rgn.motion.steering.SteeringTargets.WanderSettings;
import rgn.motion.steering.SteeringTargets;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

final class SteeringTargetsContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 FORWARD = new Vec3(0, 0, 1);
    private static final Vec3 EAST = new Vec3(1, 0, 0);
    private static final Epoch EPOCH = new Epoch(new Revision(7, 1), 4);
    private static final Revision OBSERVATION = new Revision(42, 3);
    private static final FixedLimits FIXED = new FixedLimits(1024, 2);
    private static final CollectionLimits COLLECTION = new CollectionLimits(4, 1024, 512, 32);

    private SteeringTargetsContract() {}

    static void run(Steering steering) {
        predictions(steering.targets());
        frame(steering.targets());
        relativeRoles(steering);
        collections(steering);
        collectionBoundary(steering.targets());
        exploration(steering.targets());
        System.out.println("Steering Java targets: prediction, poses, observed collections and deterministic exploration");
    }

    private static void predictions(SteeringTargets targets) {
        var motion = new TargetMotion(new Vec3(2, 0, -1), EPOCH.frame(), OBSERVATION, 3.5, 5, TimeModel.LINEAR);
        var lead = targets.predictLead(new Target(new Vec3(1, 2, 3), motion), EPOCH,
            new Lead(new Vec3(0, 4, 0), .5, 4.5), new PredictionSettings(1, OptionalDouble.of(4)), FIXED);
        var predicted = ready(lead);
        require(near(predicted.position(), new Vec3(3, 4, 2)) && near(predicted.velocity(), new Vec3(2, 4, -1))
            && predicted.anticipation() == .5 && lead.work() == 1, "accelerated target prediction and work");
        var crossing = new Target(new Vec3(3, -4, 0),
            new TargetMotion(new Vec3(0, 4, 0), EPOCH.frame(), OBSERVATION, 3, 5, TimeModel.LINEAR));
        var interception = ready(targets.intercept(ZERO, crossing, EPOCH, 5, 2, FIXED));
        require(near(interception.position(), new Vec3(3, 4, 0)) && Math.abs(interception.duration() - 1) < 1e-11,
            "moving interception includes sample age once");
        refused(targets.intercept(ZERO, new Target(new Vec3(3, 0, 0), null), null, 3, .5, FIXED),
            Status.REFUSED, Issue.PREDICTION_HORIZON_EXCEEDED);
        var receding = new Target(new Vec3(3, 0, 0),
            new TargetMotion(EAST, EPOCH.frame(), OBSERVATION, 3.5, 5, TimeModel.LINEAR));
        refused(targets.intercept(ZERO, receding, EPOCH, 0, 10, FIXED),
            Status.NO_PATH, Issue.NO_INTERCEPTION);
    }

    private static void frame(SteeringTargets targets) {
        var frame = new Frame(new Vec3(4, 5, 6), UP, FORWARD, EAST, new Vec3(0, 0, .5), EPOCH, OBSERVATION);
        var offset = new Vec3(2, 0, 0);
        var point = ready(targets.offset(frame, offset, EPOCH, FIXED));
        var pose = ready(targets.pose(frame, new LocalPose(offset, EAST, new Vec3(0, -1, 0)), EPOCH, FIXED));
        require(point.equals(pose.translation()) && near(point.position(), new Vec3(4, 7, 6))
            && near(point.motion().velocity(), ZERO) && point.motion().observation().equals(OBSERVATION)
            && point.motion().timeModel() == TimeModel.INSTANTANEOUS
            && near(pose.attitude().forward(), UP) && near(pose.attitude().upHint(), EAST)
            && pose.attitude().epoch().equals(EPOCH), "owned pose and point share exact frame semantics");
        refused(targets.offset(frame, offset, new Epoch(EPOCH.frame(), 5), FIXED), Status.STALE, Issue.STALE_TARGET);
    }

    private static void relativeRoles(Steering steering) {
        record Course(Vec3 offset, Vec3 restingPoint, Vec3 turningPoint, Vec3 turningVelocity) {}
        var origin = new Vec3(4, 5, 6);
        var resting = new Frame(origin, EAST, UP, ZERO, ZERO, EPOCH, OBSERVATION);
        var now = new Epoch(EPOCH.frame(), EPOCH.time() + 1);
        var turning = new Frame(origin, FORWARD, UP, EAST, new Vec3(0, -.5, 0), now,
            new Revision(OBSERVATION.identity(), OBSERVATION.revision() + 1));
        var courses = List.of(
            new Course(new Vec3(2, 0, 0), new Vec3(6, 5, 6), new Vec3(4, 5, 8), ZERO),
            new Course(new Vec3(0, 2, 0), new Vec3(4, 5, 4), new Vec3(6, 5, 6), new Vec3(1, 0, 1)),
            new Course(new Vec3(0, -2, 0), new Vec3(4, 5, 8), new Vec3(2, 5, 6), new Vec3(1, 0, -1)));
        var settings = new Settings(4, 10, 0, 1, OptionalDouble.empty(), null, null,
            OptionalDouble.empty(), null);
        var limits = new Limits(1, 32, 4096, 0, 0, 32);
        var rendezvous = new CompositionSettings(OptionalDouble.empty(), OptionalDouble.of(1));
        var spring = new SpringSettings(4, 4, .5, OptionalDouble.empty());
        for (var course : courses) {
            var atRest = ready(steering.targets().offset(resting, course.offset(), EPOCH, FIXED));
            require(atRest.position().equals(course.restingPoint()) && atRest.motion().velocity().equals(ZERO),
                "stationary placement uses the explicit forward and left axes");
            var target = ready(steering.targets().offset(turning, course.offset(), now, FIXED));
            require(target.position().equals(course.turningPoint())
                && target.motion().velocity().equals(course.turningVelocity()),
                "forward and both escort offsets turn with the target and carry point velocity");
            var observed = new State(target.position(), target.motion().velocity(), OptionalLong.empty(), 0);
            var input = new Input(observed, OBSERVATION, now, .25, settings, limits);
            var axes = new Composition(target, null, null, null, null);
            var motion = new ExtendedComposition(axes, "rgn.rendezvous", null, null, OptionalDouble.empty(),
                null, null, null, null, rendezvous);
            var damped = new ExtendedComposition(axes, "rgn.spring", null, null, OptionalDouble.empty(),
                null, null, null, null, rendezvous);
            var following = steering.composeExtended(input, motion).preference();
            var dampedFollowing = steering.composeExtended(input, damped, spring).preference();
            require(following.status() == Status.READY && dampedFollowing.status() == Status.READY
                && near(following.velocity().orElseThrow(), target.motion().velocity())
                && dampedFollowing.velocity().equals(following.velocity()),
                "both policies preserve the co-moving placement at equilibrium");
            var expired = new Input(observed, OBSERVATION, new Epoch(now.frame(), now.time() + 1), .25,
                settings, limits);
            var refusal = steering.composeExtended(expired, motion).preference();
            require(refusal.status() == Status.STALE && refusal.issue() == Issue.STALE_TARGET
                && refusal.velocity().isEmpty(), "expired placement cannot authorize a new preference");
        }
    }

    private static void collections(Steering steering) {
        var targets = steering.targets();
        var samples = List.of(new TrailSample(new Vec3(-2, 0, 0), 1), new TrailSample(ZERO, 2),
            new TrailSample(new Vec3(0, 0, 2), 3), new TrailSample(new Vec3(0, 0, 2), 4));
        var trail = new Trail(samples, EPOCH.frame(), OBSERVATION, 2);
        var settings = new TrailSettings(1, 3, 2);
        var report = targets.trail(trail, EPOCH, settings, COLLECTION);
        var point = ready(report);
        require(near(point.position(), FORWARD) && near(point.motion().velocity(), new Vec3(0, 0, 2))
            && report.work() == 9 && report.wireBytes() > 0 && report.conversionPeakBytes() > 0,
            "trace result and bounded conversion diagnostics");
        var steeringSettings = new Settings(10, 100, 0, 1, OptionalDouble.empty(), null, null,
            OptionalDouble.empty(), null);
        var input = new Input(new State(ZERO, ZERO, OptionalLong.empty(), 0), OBSERVATION, EPOCH, .25,
            steeringSettings, new Limits(1, 32, 1024, 512, 0, 128));
        var composed = steering.evaluate(input, List.of(new Term("rgn.match-velocity", point, 1)));
        require(composed.status() == Status.READY && near(composed.velocity().orElseThrow(), point.motion().velocity()),
            "owned instantaneous target feeds the existing composition");
        refused(targets.trail(trail, EPOCH, new TrailSettings(1, 3, 1), COLLECTION),
            Status.REFUSED, Issue.DISCONTINUOUS_TRAIL);
        refused(targets.trail(trail, EPOCH, settings, new CollectionLimits(3, 1024, 512, 32)),
            Status.MEMORY_LIMIT, Issue.TRAIL_SAMPLE_LIMIT);
        var center = new Vec3(10, 20, 30);
        var candidates = List.of(new Vec3(12, 20, 30), new Vec3(10, 20, 39), new Vec3(8, 20, 30));
        var outside = new Region(center, RegionRelation.OUTSIDE, candidates, EPOCH, OBSERVATION);
        require(near(ready(targets.region(outside, center, EPOCH, COLLECTION)).position(), candidates.getLast()),
            "region tie is resolved by world coordinates");
        var inside = new Region(center, RegionRelation.INSIDE, null, EPOCH, OBSERVATION);
        require(near(ready(targets.region(inside, center, EPOCH, new CollectionLimits(0, 1024, 0, 1))).position(),
            center), "inside region uses no collection quota");
    }

    private static void collectionBoundary(SteeringTargets targets) {
        var marker = new IllegalStateException("list iterator marker");
        var guarded = new AbstractList<Vec3>() {
            @Override public int size() { return 1; }
            @Override public Vec3 get(int index) { throw new AssertionError(index); }
            @Override public Iterator<Vec3> iterator() { throw marker; }
        };
        var sample = new Sample(0, Long.MIN_VALUE);
        var guardedDestinations = new Destinations(guarded, EPOCH, OBSERVATION);
        var shortWork = targets.randomPoint(guardedDestinations, EPOCH, sample,
            new CollectionLimits(1, 1024, 512, 0));
        refused(shortWork.outcome(), Status.WORK_LIMIT, Issue.NONE);
        require(shortWork.nextOffset() == sample.offset(), "admission keeps all cursor bits");
        try {
            targets.randomPoint(guardedDestinations, EPOCH, sample,
                new CollectionLimits(1, 1024, 0, 4));
            throw new AssertionError("conversion refusal must preserve the admitted iterator call");
        } catch (IllegalStateException actual) {
            require(actual == marker, "host iterator exception retains its identity");
        }

        var inconsistent = new AbstractList<Vec3>() {
            @Override public int size() { return 1; }
            @Override public Vec3 get(int index) { throw new AssertionError(index); }
            @Override public Iterator<Vec3> iterator() { return List.of(EAST, UP).iterator(); }
        };
        var malformed = targets.randomPoint(
            new Destinations(inconsistent, EPOCH, OBSERVATION), EPOCH, sample, COLLECTION);
        refused(malformed.outcome(), Status.INVALID, Issue.INVALID_INPUT);
        require(malformed.nextOffset() == sample.offset() && malformed.outcome().work() == 0
                && malformed.outcome().conversionPeakBytes() == 0,
            "inconsistent iteration never publishes the provisional copy");
    }

    private static void exploration(SteeringTargets targets) {
        var sample = new Sample(0, 4);
        var settings = new WanderSettings(2, .15);
        var first = targets.wander(EAST, UP, settings, sample, FIXED);
        var replay = targets.wander(EAST, UP, settings, sample, FIXED);
        var direction = ready(first.outcome());
        require(first.equals(replay) && direction.direction().y() == 0 && direction.speed() == 2
            && first.nextOffset() == 5, "planar exploration replays seed and offset");
        var exhausted = targets.wander(EAST, null, settings, sample, new FixedLimits(1024, 1));
        refused(exhausted.outcome(), Status.WORK_LIMIT, Issue.NONE);
        require(exhausted.nextOffset() == sample.offset(), "work refusal keeps the sample cursor");
        var destinations = new Destinations(List.of(EAST, new Vec3(2, 0, 0), new Vec3(3, 0, 0)), EPOCH, OBSERVATION);
        var deterministic = new Sample(17, 1);
        var choice = targets.randomPoint(destinations, EPOCH, deterministic, COLLECTION);
        require(choice.equals(targets.randomPoint(destinations, EPOCH, deterministic, COLLECTION))
            && ready(choice.outcome()).index() == 1 && choice.nextOffset() == 2
            && ready(choice.outcome()).observation().motion().observation().equals(OBSERVATION),
            "deterministic destination includes index and owned provenance");
        var noArena = targets.randomPoint(destinations, EPOCH, deterministic, new CollectionLimits(4, 0, 512, 32));
        refused(noArena.outcome(), Status.MEMORY_LIMIT, Issue.NONE);
        require(noArena.nextOffset() == deterministic.offset() && noArena.outcome().wireBytes() == 0,
            "transport failure does not advance the sample");
    }

    private static <T> T ready(Outcome<T> result) {
        require(result.status() == Status.READY && result.issue() == Issue.NONE, result.toString());
        return result.target().orElseThrow();
    }

    private static void refused(Outcome<?> result, Status status, Issue issue) {
        require(result.status() == status && result.issue() == issue && result.target().isEmpty(), result.toString());
    }

    private static boolean near(Vec3 actual, Vec3 expected) {
        return Math.abs(actual.x() - expected.x()) < 1e-11 && Math.abs(actual.y() - expected.y()) < 1e-11
            && Math.abs(actual.z() - expected.z()) < 1e-11;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
