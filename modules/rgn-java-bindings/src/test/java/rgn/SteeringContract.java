// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Iterator;
import java.util.List;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Acceleration;
import rgn.motion.steering.Steering.AngularVelocityTarget;
import rgn.motion.steering.Steering.AttitudeTarget;
import rgn.motion.steering.Steering.Brake;
import rgn.motion.steering.Steering.Coast;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.DirectedAcceleration;
import rgn.motion.steering.Steering.Direction;
import rgn.motion.steering.Steering.Displacement;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.DriveTarget;
import rgn.motion.steering.Steering.Ellipse;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.ExtendedReport;
import rgn.motion.steering.Steering.Facing;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.FacingSettings;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Lead;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.NormalVelocity;
import rgn.motion.steering.Steering.Orbit;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.RadiusProgram;
import rgn.motion.steering.Steering.RangeSettings;
import rgn.motion.steering.Steering.Report;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.Term;
import rgn.motion.steering.Steering.TimeModel;
import rgn.motion.steering.Steering.Velocity;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

public final class SteeringContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 FORWARD = new Vec3(0, 0, 1);
    private static final Revision PROFILE = new Revision(5, 2);
    private static final Epoch EPOCH = new Epoch(new Revision(1, 1), 2);
    private static final Settings SETTINGS = new Settings(
        10, 100, 0, 1, OptionalDouble.empty(), new PredictionSettings(2, OptionalDouble.empty()),
        new RangeSettings(6, 7, 8, 2), OptionalDouble.of(2.5), new FacingSettings(2, 4, 100));
    private static final Limits LIMITS = new Limits(3, 32, 1024, 512, 0, 256);
    private static final Composition EMPTY_AXES =
        new Composition(new Target(ZERO, null), null, null, null, null);
    private static final CompositionSettings NO_EXTENDED_SETTINGS =
        new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty());
    private static final List<Term> TERMS =
        List.of(new Term("rgn.seek", new Target(new Vec3(10, 0, 0), null), 1),
                new Term("rgn.seek", new Target(new Vec3(0, 0, 10), null), 3));

    private SteeringContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 3 && args[2].equals("phase"))
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        var steering = Steering.load(Path.of(args[0]));
        if (args.length > 1) {
            String category = args[args.length - 1];
            switch (category) {
            case "standalone-terms" -> standaloneTerms(steering);
            case "phase" -> SteeringPhaseContract.run(steering);
            case "fields" -> SteeringPhaseContract.runFields(steering);
            case "guides" -> SteeringPhaseContract.runGuides(steering);
            case "targets-prediction" -> SteeringTargetsContract.predictions(steering.targets());
            case "targets-frame" -> SteeringTargetsContract.frames(steering);
            case "targets-collections" -> SteeringTargetsContract.collectionContracts(steering);
            case "targets-exploration" -> SteeringTargetsContract.exploration(steering.targets());
            case "population-queue" -> SteeringPhaseContract.queueBindings(steering);
            case "population-yield" -> SteeringPhaseContract.yieldBindings(steering);
            case "population-ownership" -> SteeringPhaseContract.populationOwnership();
            case "population-flock" -> FlockBatchContract.run();
            case "population-flock-preferences" -> SteeringPhaseContract.flockContracts(steering);
            case "population-flock-list" -> FlockBatchContract.sequential();
            case "population-flock-ownership" -> FlockBatchContract.ownership();
            case "population-formation-center" -> SteeringPhaseContract.formationCenters(steering);
            case "population-formation-placement" ->
                SteeringPhaseContract.formationPlacements(steering);
            case "population-formation-member" -> SteeringPhaseContract.formationMembers(steering);
            case "population-overtake" -> SteeringPhaseContract.overtakeBindings();
            case "population-merge" -> SteeringPhaseContract.mergeBindings();
            case "population-traffic-admission" ->
                SteeringPhaseContract.trafficAdmissions(steering);
            default -> throw new AssertionError("Unknown steering scope");
            }
            System.out.println("PASS steering " + category);
            return;
        }
        runComposition(steering);
        SteeringTargetsContract.run(steering);
        SteeringPhaseContract.run(steering);
        FlockBatchContract.run();
        FormationGroupContract.run(steering);
        FollowingContract.run(Path.of(args[0]));
        OrientedFollowingContract.run(Path.of(args[0]));
        System.out.println(
            "Steering Java: weighted terms, observed axes, refusal diagnostics and budgets");
    }

    private static Input input(Limits limits) {
        return new Input(new State(ZERO, ZERO, OptionalLong.empty(), 0), PROFILE, EPOCH, .25,
                         SETTINGS, limits);
    }

    private static ExtendedComposition linear(String key) {
        var axes = new Composition(new Target(new Vec3(10, 0, 0), null), null, null, null, null);
        return new ExtendedComposition(axes, key, null, null, OptionalDouble.empty(), null, null,
                                       null, null, NO_EXTENDED_SETTINGS);
    }

    private static void anchorAndGuard(Steering steering) {
        record Sample(double distance, double speed) {}
        var settings = new Settings(2, 16, .5, 2.5, OptionalDouble.empty(), null,
                                    new RangeSettings(0, 0, 2, 1), OptionalDouble.empty(), null);
        var input = new Input(new State(ZERO, ZERO, OptionalLong.of(1), 0), PROFILE, EPOCH, .25,
                              settings, LIMITS);
        for (var sample :
             List.of(new Sample(.25, 0), new Sample(.5, 0), new Sample(1, .5), new Sample(3, 2))) {
            var target = new Target(new Vec3(sample.distance(), 0, 0), null);
            var result = steering.evaluate(input, List.of(new Term("rgn.arrive", target, 1)));
            require(result.status() == Status.READY &&
                        result.velocity().orElseThrow().equals(new Vec3(sample.speed(), 0, 0)),
                    "anchor preference is stationary inside its radius and slows on approach");
        }
        var motion = new TargetMotion(new Vec3(.5, 0, 0), EPOCH.frame(), new Revision(2, 1),
                                      EPOCH.time(), EPOCH.time(), TimeModel.INSTANTANEOUS);
        for (var sample :
             List.of(new Sample(0, .5), new Sample(1, .5), new Sample(2, .5), new Sample(3, 1.5))) {
            var target = new Target(new Vec3(sample.distance(), 0, 0), motion);
            var result = steering.compose(
                input, new Composition(target, "rgn.maintain-band", null, null, null));
            require(result.status() == Status.READY &&
                        result.velocity().orElseThrow().equals(new Vec3(sample.speed(), 0, 0)),
                    "guard follows drift inside the closed band and corrects from outside");
        }
        var expired =
            new Input(input.observed(), PROFILE, new Epoch(EPOCH.frame(), EPOCH.time() + .25),
                      input.interval(), settings, LIMITS);
        rejected(steering.compose(expired, new Composition(new Target(ZERO, motion),
                                                           "rgn.maintain-band", null, null, null)),
                 Status.STALE, Issue.STALE_TARGET);
    }

    private static void springModes(Steering steering) {
        var input = input(new Limits(3, 32, 4096, 512, 0, 256));
        var motion = new TargetMotion(ZERO, EPOCH.frame(), new Revision(2, 1), EPOCH.time(),
                                      EPOCH.time(), TimeModel.INSTANTANEOUS);
        var target = new Target(new Vec3(3, 0, 0), motion);
        var spring = new ExtendedComposition(new Composition(target, null, null, null, null),
                                             "rgn.spring", null, null, OptionalDouble.empty(), null,
                                             null, null, null, NO_EXTENDED_SETTINGS);
        var elastic = new ExtendedComposition(
            new Composition(target, "rgn.elastic-follow", null, null, null), null, null, null,
            OptionalDouble.empty(), null, null, null, null, NO_EXTENDED_SETTINGS);
        var gains = new SpringSettings(4, 4, .5, OptionalDouble.of(2));
        var weighted = steering.evaluate(input, List.of(new Term("rgn.spring", target, 1)), gains);
        require(weighted.work() == 14 && weighted.wireBytes() == 634
                    && weighted.conversionPeakBytes() == 136 && weighted.scratchPeakBytes() == 0,
                "weighted spring keeps the reference resource counters");
        var direct = steering.composeExtended(input, spring, gains);
        velocity(direct, new Vec3(3 / 2.125, 0, 0));
        require(weighted.status() == Status.READY &&
                    weighted.velocity().equals(direct.preference().velocity()),
                "weighted and composed spring agree");
        var supported =
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty());
        var selection = Steering.selection(1).when(supported, spring).otherwise(elastic);
        var guarded = SteeringGuard.selection(new SteeringGuard.Limits(1, 1, 1))
                          .when(SteeringGuard.test(supported), spring)
                          .otherwise(elastic);
        for (var selected : List.of(steering.composeSelection(input, selection, gains),
                                    steering.composeGuards(input, guarded, gains))) {
            require(selected.branch().orElseThrow() == 1,
                    "spring request preserves the selected branch");
            velocity(selected.selected(), new Vec3(1 / 2.125, 0, 0));
        }
        var shortInterval = new SpringSettings(4, 4, .125, OptionalDouble.of(2));
        var incompatible = steering.composeGuards(input, guarded, shortInterval);
        rejected(incompatible.selected().preference(), Status.INVALID, Issue.INCOMPATIBLE_INTERVAL);
        require(incompatible.branch().orElseThrow() == 1,
                "the guard preserves its selected branch when the spring interval is refused");
        rejected(steering
                     .composeExtended(input, spring,
                                      new SpringSettings(4, -1, .5, OptionalDouble.empty()))
                     .preference(),
                 Status.INVALID, Issue.INVALID_SETTINGS);
        rejected(steering
                     .composeExtended(input, spring,
                                      new SpringSettings(4, 4, .125, OptionalDouble.empty()))
                     .preference(),
                 Status.INVALID, Issue.INCOMPATIBLE_INTERVAL);
        var expired =
            new Input(input.observed(), PROFILE, new Epoch(EPOCH.frame(), EPOCH.time() + .25),
                      input.interval(), input.settings(), input.limits());
        rejected(steering.composeExtended(expired, spring, gains).preference(), Status.STALE,
                 Issue.STALE_TARGET);
    }

    private static void conditional(Steering steering) {
        var seek = linear("rgn.seek");
        var stop = linear("rgn.stop");
        var unknown = linear("test.unknown");
        var supported =
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.of(2));
        var lowSpeed = new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(2));
        var limits = new Limits(3, 32, 4096, 512, 0, 256);
        var observed = new State(ZERO, new Vec3(2, 0, 0), OptionalLong.of(7), 0);
        var input = new Input(observed, PROFILE, EPOCH, .25, SETTINGS, limits);
        var selection =
            Steering.selection(2).when(supported, seek).when(lowSpeed, stop).otherwise(unknown);
        var result = steering.composeSelection(input, selection);
        var direct = steering.composeExtended(input, seek).preference();
        require(result.branch().orElseThrow() == 0 &&
                    result.selected().preference().status() == Status.READY &&
                    result.selected().preference().velocity().equals(direct.velocity()) &&
                    result.selected().preference().work() == direct.work() + 4,
                "native selection keeps the first inclusive support and speed match");
        var inAir = new State(ZERO, observed.velocity(), OptionalLong.empty(), 0);
        result = steering.composeSelection(new Input(inAir, PROFILE, EPOCH, .25, SETTINGS, limits),
                                           selection);
        require(result.branch().orElseThrow() == 1 &&
                    result.selected().preference().velocity().orElseThrow().equals(ZERO),
                "second branch selected without support");
        var faster = new State(ZERO, new Vec3(3, 0, 0), OptionalLong.of(7), 0);
        result = steering.composeSelection(new Input(faster, PROFILE, EPOCH, .25, SETTINGS, limits),
                                           selection);
        require(result.branch().orElseThrow() == 2 &&
                    result.selected().preference().issue() == Issue.UNKNOWN_STRATEGY &&
                    result.selected().preference().velocity().isEmpty(),
                "explicit fallback keeps the original refusal");
        result = steering.composeSelection(
            input, Steering.selection(1).when(supported, unknown).otherwise(stop));
        require(result.branch().orElseThrow() == 0 &&
                    result.selected().preference().issue() == Issue.UNKNOWN_STRATEGY,
                "failure in a matching branch does not invoke the fallback");
        var invalid = new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(-1));
        result = steering.composeSelection(
            input, Steering.selection(2).when(supported, seek).when(invalid, stop).otherwise(stop));
        require(result.branch().isEmpty() &&
                    result.selected().preference().status() == Status.INVALID,
                "malformed suffix refuses before dispatch");
        var noWork = new Limits(3, 32, 4096, 512, 0, 3);
        result = steering.composeSelection(
            new Input(observed, PROFILE, EPOCH, .25, SETTINGS, noWork), selection);
        require(result.branch().isEmpty() &&
                    result.selected().preference().status() == Status.WORK_LIMIT,
                "condition decoding and selection share the grant");
        var noConversion = new Limits(3, 32, 4096, 0, 0, 256);
        result = steering.composeSelection(
            new Input(observed, PROFILE, EPOCH, .25, SETTINGS, noConversion), selection);
        require(result.branch().isEmpty() &&
                    result.selected().preference().status() == Status.MEMORY_LIMIT,
                "native conversion is bounded separately");
    }

    private static void guards(Steering steering) {
        var seek = linear("rgn.seek");
        var stop = linear("rgn.stop");
        var unknown = linear("test.unknown");
        var supported = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty()));
        var slow = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(1)));
        var fastOnSupport = SteeringGuard.all(supported, SteeringGuard.not(slow));
        var recover = SteeringGuard.any(SteeringGuard.not(supported), slow);
        var quotas = new SteeringGuard.Limits(2, 8, 3);
        var selection = SteeringGuard.selection(quotas)
                            .when(fastOnSupport, seek)
                            .when(recover, stop)
                            .otherwise(unknown);
        var limits = new Limits(3, 32, 4096, 512, 0, 256);
        var body = new State(ZERO, new Vec3(2, 0, 0), OptionalLong.of(7), 0);
        var input = new Input(body, PROFILE, EPOCH, .25, SETTINGS, limits);
        try {
            selection.branches().clear();
            throw new AssertionError("guard branch snapshot is mutable");
        } catch (UnsupportedOperationException expected) {
        }
        var result = steering.composeGuards(input, selection);
        var direct = steering.composeExtended(input, seek).preference();
        require(result.branch().orElseThrow() == 0 &&
                    result.selected().preference().velocity().equals(direct.velocity()) &&
                    result.selected().preference().work() == direct.work() + 20,
                "Java guard wire matches native preference and credits");
        var airborne = new Input(new State(ZERO, body.velocity(), OptionalLong.empty(), 0), PROFILE,
                                 EPOCH, .25, SETTINGS, limits);
        result = steering.composeGuards(airborne, selection);
        require(result.branch().orElseThrow() == 1 &&
                    result.selected().preference().status() == Status.READY,
                "any and not choose the second branch under airborne observation");
        var invalid = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(-1)));
        result = steering.composeGuards(input, SteeringGuard.selection(quotas)
                                                   .when(fastOnSupport, seek)
                                                   .when(invalid, stop)
                                                   .otherwise(stop));
        require(result.branch().isEmpty() &&
                    result.selected().preference().status() == Status.INVALID,
                "invalid guard after a match refuses before dispatch");
        var limited = new Limits(3, 32, 4096, 0, 0, 256);
        result = steering.composeGuards(new Input(body, PROFILE, EPOCH, .25, SETTINGS, limited),
                                        selection);
        require(result.branch().isEmpty() &&
                    result.selected().preference().status() == Status.MEMORY_LIMIT,
                "native conversion remains bounded");
        try {
            SteeringGuard.selection(new SteeringGuard.Limits(1, 4, 2)).when(fastOnSupport, seek);
            throw new AssertionError("guard depth limit accepted");
        } catch (IllegalArgumentException expected) {
            require(expected.getMessage().contains("limit"), "explicit Java depth limit");
        }
    }

    static void runComposition(Steering steering) {
        standaloneTerms(steering);
        axes(steering);
        anchorAndGuard(steering);
        normalAndFacing(steering);
        System.out.println("PASS steering composition values/axes");
        refusals(steering);
        System.out.println("PASS steering composition validity");
        directCompositionResources(steering);
        System.out.println("PASS steering composition resources");
        conditional(steering);
        guards(steering);
        selectionResources(steering);
        System.out.println("PASS steering composition guards");
        drives(steering);
        orbitsAndLead(steering);
        System.out.println("PASS steering composition extensions");
    }

    private static void weighted(Steering steering) {
        var report = steering.evaluate(input(LIMITS), TERMS);
        require(report.status() == Status.READY && report.velocity().isPresent() &&
                    near(report.velocity().orElseThrow(), new Vec3(2.5, 0, 7.5)) &&
                    report.angularVelocity().isEmpty() &&
                    report.configuration().orElseThrow().equals(PROFILE) &&
                    report.epoch().orElseThrow().equals(EPOCH) && report.work() > 0 &&
                    report.conversionPeakBytes() > 0 && report.wireBytes() > 0,
                "weighted native preference");
    }

    private static void standaloneTerms(Steering steering) {
        weighted(steering);
        resources(steering);
        springModes(steering);

        int longestKeyBytes = TERMS.getFirst().strategy().length();
        var measured = steering.evaluate(input(LIMITS), TERMS);
        require(measured.work() == 23 && measured.wireBytes() == 576
                    && measured.conversionPeakBytes() == 112 && measured.scratchPeakBytes() == 0,
                "weighted steering keeps the reference resource counters");
        var exact = new Limits(TERMS.size(), longestKeyBytes, measured.wireBytes(),
                               measured.conversionPeakBytes(), measured.scratchPeakBytes(),
                               measured.work());
        require(steering.evaluate(input(exact), TERMS).equals(measured),
                "exact wire, conversion, scratch and work budgets with repeated keys");
        var iteratorOnly = new AbstractList<Term>() {
            @Override
            public int size() {
                return TERMS.size();
            }
            @Override
            public Iterator<Term> iterator() {
                return TERMS.iterator();
            }
            @Override
            public Term get(int index) {
                throw new AssertionError("Unexpected get");
            }
        };
        require(steering.evaluate(input(exact), iteratorOnly).equals(measured),
                "sequential list evaluated by one iterator without indexed access");
        var prefixWork =
            steering.evaluate(input(new Limits(2, longestKeyBytes, 1024, 512, 0, 10)), TERMS);
        rejected(prefixWork, Status.WORK_LIMIT, Issue.NONE);
        require(prefixWork.work() == 10 && prefixWork.conversionPeakBytes() == 0,
                "retain the admitted key work on refusal before term allocation");
        rejected(steering.evaluate(
                     input(new Limits(TERMS.size(), longestKeyBytes, measured.wireBytes() - 1,
                                      measured.conversionPeakBytes(), 0, 0)),
                     TERMS),
                 Status.MEMORY_LIMIT, Issue.NONE);
        var utf8 = steering.evaluate(input(new Limits(1, 1, 1024, 0, 0, 0)),
                                     List.of(new Term("é", new Target(ZERO, null), 1)));
        rejected(utf8, Status.INVALID, Issue.INVALID_INPUT);
        require(utf8.wireBytes() > 0 && utf8.work() == 0 && utf8.conversionPeakBytes() == 0,
                "UTF-8 limit refuses before native conversion or work");
        var invalidInterval = new Input(input(LIMITS).observed(), PROFILE, EPOCH, 0, SETTINGS,
                                        new Limits(2, 32, 1024, 0, 0, 0));
        var refused = steering.evaluate(invalidInterval, TERMS);
        rejected(refused, Status.INVALID, Issue.INVALID_INPUT);
        require(refused.configuration().isEmpty() && refused.epoch().isEmpty()
                    && refused.work() == 0 && refused.conversionPeakBytes() == 0,
                "invalid interval refuses after wire admission and before native resources");
    }

    private static void directCompositionResources(Steering steering) {
        var target = new Target(new Vec3(8, 0, 3), null);
        var basic = new Composition(target, "rgn.arrive", null, null, null);
        var invalidAxis = steering.compose(input(LIMITS), basic);
        rejected(invalidAxis, Status.INVALID, Issue.INCOMPATIBLE_AXIS);
        require(invalidAxis.wireBytes() == 538 && invalidAxis.work() == 11
                    && invalidAxis.conversionPeakBytes() == 0
                    && invalidAxis.configuration().orElseThrow().equals(PROFILE),
                "basic composition reports its wire and native refusal");
        var prefix =
            steering.compose(input(new Limits(3, 16, 1024, 0, 0, 10)),
                             new Composition(target, "rgn.arrive", "rgn.strafe", UP, null));
        rejected(prefix, Status.WORK_LIMIT, Issue.NONE);
        require(prefix.work() == 10 && prefix.conversionPeakBytes() == 0,
                "direct composition charges each admitted key in order");

        var composition = new ExtendedComposition(new Composition(target, null, null, null, null),
                                                  "rgn.seek", null, null, OptionalDouble.of(2),
                                                  null, null, null, null, NO_EXTENDED_SETTINGS);
        var extended = steering.composeExtended(input(LIMITS), composition);
        var gains = new SpringSettings(4, 4, .5, OptionalDouble.of(2));
        var spring = steering.composeExtended(input(LIMITS), composition, gains);
        for (var result : List.of(extended, spring)) {
            require(result.preference().status() == Status.READY && !result.passiveTranslation()
                        && result.terminalSpeedLimit().orElseThrow() == 2
                        && result.preference().work() == 12
                        && result.preference().conversionPeakBytes() == 0,
                    "direct terminal limit and native counters");
        }
        require(extended.preference().wireBytes() == 680 && spring.preference().wireBytes() == 760,
                "direct outputs retain their distinct wire footprints");
        var exact = new Limits(3, 8, 760, 0, 0, 12);
        require(steering.composeExtended(input(exact), composition, gains).equals(spring),
                "direct spring at exact budgets");
        var shortWire = new Limits(3, 8, 759, 0, 0, 0);
        var refused = steering.composeExtended(input(shortWire), composition, gains).preference();
        rejected(refused, Status.MEMORY_LIMIT, Issue.NONE);
        require(refused.work() == 0 && refused.wireBytes() < spring.preference().wireBytes(),
                "wire cap refuses before the native grant is consumed");
    }

    private static void selectionResources(Steering steering) {
        var present =
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty());
        var axes = new Composition(new Target(new Vec3(8, 0, 3), null), null, null, null, null);
        var limited = new ExtendedComposition(axes, "rgn.seek", null, null, OptionalDouble.of(2),
                                              null, null, null, null, NO_EXTENDED_SETTINGS);
        var stop = new ExtendedComposition(axes, "rgn.stop", null, null, OptionalDouble.of(2), null,
                                           null, null, null, NO_EXTENDED_SETTINGS);
        var simple = Steering.selection(1).when(present, stop).otherwise(limited);
        var guarded = SteeringGuard.selection(new SteeringGuard.Limits(1, 1, 1))
                          .when(SteeringGuard.test(present), stop)
                          .otherwise(limited);
        var gains = new SpringSettings(4, 4, .5, OptionalDouble.of(2));
        // x64 logical records charge both bounds with one presence mask.
        // Native conversion includes the two optional doubles for each predicate.
        final long simpleWire = 976, simpleConversion = 40;
        final long guardWire = 1080, guardConversion = 64;
        var simpleReport =
            steering.composeSelection(input(new Limits(8, 8, simpleWire, simpleConversion, 0, 14)), simple);
        var guardedReport =
            steering.composeGuards(input(new Limits(8, 8, guardWire, guardConversion, 0, 15)), guarded, gains);
        require(simpleReport.branch().orElseThrow() == 1
                    && simpleReport.selected().preference().status() == Status.READY
                    && simpleReport.selected().preference().wireBytes() == simpleWire
                    && simpleReport.selected().preference().work() == 14
                    && simpleReport.selected().preference().conversionPeakBytes() == simpleConversion,
                "simple selection uses exact budgets and publishes the fallback index");
        require(guardedReport.branch().orElseThrow() == 1
                    && guardedReport.selected().preference().status() == Status.READY
                    && guardedReport.selected().preference().wireBytes() == guardWire
                    && guardedReport.selected().preference().work() == 15
                    && guardedReport.selected().preference().conversionPeakBytes() == guardConversion,
                "spring guard selection uses exact budgets and publishes the fallback index");
        var shortConversion =
            steering.composeGuards(input(new Limits(8, 8, guardWire, guardConversion - 1, 0, 15)), guarded, gains);
        rejected(shortConversion.selected().preference(), Status.MEMORY_LIMIT, Issue.NONE);
        require(shortConversion.branch().isEmpty()
                    && shortConversion.selected().preference().work() == 0,
                "guard conversion limit refuses before spending native work");
        var shortWork =
            steering.composeGuards(input(new Limits(8, 8, guardWire, guardConversion, 0, 14)), guarded, gains);
        rejected(shortWork.selected().preference(), Status.WORK_LIMIT, Issue.NONE);
        require(shortWork.selected().preference().work() == 14,
                "guard conversion, traversal and composition share the exact work grant");
        var malformed = Steering.selection(1).when(present, linear("")).otherwise(limited);
        var refused = steering.composeSelection(input(LIMITS), malformed);
        rejected(refused.selected().preference(), Status.INVALID, Issue.INVALID_INPUT);
        require(refused.branch().isEmpty() && refused.selected().preference().work() == 0,
                "an unselected malformed key refuses during admission");

        var expression = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ABSENT, OptionalDouble.empty()));
        for (int depth = 1; depth < 513; ++depth)
            expression = SteeringGuard.not(expression);
        var deep = SteeringGuard.selection(new SteeringGuard.Limits(1, 513, 513))
                       .when(expression, limited)
                       .otherwise(stop);
        final long deepWire = 25592, deepConversion = 32832;
        var deepReport =
            steering.composeGuards(input(new Limits(8, 8, deepWire, deepConversion, 0, 1551)), deep);
        require(deepReport.branch().orElseThrow() == 0
                    && deepReport.selected().preference().status() == Status.READY
                    && deepReport.selected().preference().wireBytes() == deepWire
                    && deepReport.selected().preference().conversionPeakBytes() == deepConversion
                    && deepReport.selected().preference().work() == 1551,
                "deep repeated negations use the admitted forest and no Java recursion");
    }

    private static Target movingTarget(double validUntil) {
        return new Target(new Vec3(9, 0, 0),
                          new TargetMotion(new Vec3(.5, 0, .25), EPOCH.frame(), new Revision(2, 1),
                                           2, validUntil, TimeModel.LINEAR));
    }

    private static Facing facing() {
        return new Facing("rgn.face-target", new FacingObservation(FORWARD, ZERO, EPOCH, null), UP,
                          null, null, null);
    }

    private static void axes(Steering steering) {
        var report =
            steering.compose(input(LIMITS), new Composition(movingTarget(3), "rgn.maintain-range",
                                                            "rgn.strafe", UP, facing()));
        require(report.status() == Status.READY &&
                    near(report.velocity().orElseThrow(), new Vec3(1.5, 0, -2.25)) &&
                    near(report.angularVelocity().orElseThrow(), new Vec3(0, Math.PI / 4, 0)) &&
                    report.conversionPeakBytes() == 0,
                "independent linear and angular preferences");
        var forecast = new Facing("rgn.look-ahead", facing().observed(), UP, null, null,
                                  new Displacement(new Vec3(2, 0, 0), 1, EPOCH));
        var look = steering.compose(
            input(LIMITS), new Composition(new Target(ZERO, null), null, null, null, forecast));
        require(look.status() == Status.READY && look.velocity().isEmpty() &&
                    near(look.angularVelocity().orElseThrow(), new Vec3(0, Math.PI / 4, 0)),
                "host forecast changes only the requested angular axis");
    }

    private static void refusals(Steering steering) {
        rejected(steering.evaluate(
                     input(LIMITS),
                     List.of(TERMS.getFirst(), new Term("inconnu-π", new Target(ZERO, null), 0))),
                 Status.UNSUPPORTED, Issue.UNKNOWN_STRATEGY);
        var old =
            new Target(new Vec3(9, 0, 0), new TargetMotion(ZERO, EPOCH.frame(), new Revision(2, 1),
                                                           0, 1, TimeModel.LINEAR));
        rejected(steering.compose(input(LIMITS),
                                  new Composition(old, "rgn.maintain-range", null, null, facing())),
                 Status.STALE, Issue.STALE_TARGET);
        rejected(steering.compose(input(LIMITS), new Composition(movingTarget(3), "rgn.seek", null,
                                                                 null, facing())),
                 Status.INVALID, Issue.INCOMPATIBLE_AXIS);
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

    private static ExtendedComposition drive(String strategy, DriveTarget target, Composition axes,
                                             OptionalDouble speedLimit) {
        return new ExtendedComposition(axes, null, null, new Drive(strategy, EPOCH, target),
                                       speedLimit, null, null, null, null, NO_EXTENDED_SETTINGS);
    }

    private static void drives(Steering steering) {
        var moving = new Input(new State(ZERO, new Vec3(3, 4, 0), OptionalLong.empty(), 0), PROFILE,
                               EPOCH, .25, SETTINGS, LIMITS);
        var empty = OptionalDouble.empty();
        var direction =
            drive("rgn.move-direction", new Direction(new Vec3(-6, 8, 0), 5), EMPTY_AXES, empty);
        velocity(steering.composeExtended(moving, direction), new Vec3(-3, 4, 0));
        var vector =
            drive("rgn.move-velocity", new Velocity(new Vec3(-3, 4, 0)), EMPTY_AXES, empty);
        velocity(steering.composeExtended(moving, vector), new Vec3(-3, 4, 0));
        var directed = drive("rgn.accelerate", new DirectedAcceleration(new Vec3(-3, 4, 0), 5),
                             EMPTY_AXES, empty);
        velocity(steering.composeExtended(moving, directed), new Vec3(2.25, 5, 0));
        var acceleration = drive("rgn.match-acceleration", new Acceleration(new Vec3(-4, 0, 2)),
                                 EMPTY_AXES, empty);
        velocity(steering.composeExtended(moving, acceleration), new Vec3(2, 4, .5));
        var brake = drive("rgn.brake", new Brake(4), EMPTY_AXES, empty);
        velocity(steering.composeExtended(moving, brake), new Vec3(2.4, 3.2, 0));
        var cap = steering.composeExtended(moving, drive("rgn.move-velocity",
                                                         new Velocity(new Vec3(8, 0, 0)),
                                                         EMPTY_AXES, OptionalDouble.of(0)));
        velocity(cap, ZERO);
        require(cap.terminalSpeedLimit().orElseThrow() == 0, "zero terminal limit remains present");
        var bounded =
            new Settings(10, 4, 0, 1, OptionalDouble.empty(), null, null, empty, SETTINGS.facing());
        var fast = new Input(new State(ZERO, new Vec3(4, 0, 0), OptionalLong.empty(), 0), PROFILE,
                             EPOCH, .25, bounded, LIMITS);
        var limited = drive("rgn.move-velocity", new Velocity(new Vec3(8, 0, 0)), EMPTY_AXES,
                            OptionalDouble.of(0));
        var decelerating = steering.composeExtended(fast, limited);
        velocity(decelerating, new Vec3(3, 0, 0));
        require(decelerating.terminalSpeedLimit().orElseThrow() == 0,
                "the reachable velocity and the zero terminal limit remain separate");
        var oldDrive =
            new Drive(limited.drive().strategy(), new Epoch(EPOCH.frame(), EPOCH.time() - .25),
                      limited.drive().target());
        var past =
            new ExtendedComposition(EMPTY_AXES, null, null, oldDrive, limited.terminalSpeedLimit(),
                                    null, null, null, null, NO_EXTENDED_SETTINGS);
        var stale = steering.composeExtended(fast, past);
        rejected(stale.preference(), Status.STALE, Issue.STALE_TARGET);
        require(stale.terminalSpeedLimit().isEmpty() && !stale.passiveTranslation(),
                "the expired drive publishes no terminal limit or translation preference");
        var aim = new Composition(new Target(new Vec3(4, 0, 0), null), null, null, null, facing());
        var passive = steering.composeExtended(moving, drive("rgn.coast", new Coast(), aim, empty));
        require(passive.preference().status() == Status.READY && passive.passiveTranslation() &&
                    passive.preference().velocity().isEmpty() &&
                    near(passive.preference().angularVelocity().orElseThrow(),
                         new Vec3(0, Math.PI / 4, 0)),
                "passive translation with independent cap orientation");
        var invalid =
            steering.composeExtended(moving, drive("rgn.coast", new Brake(0), aim, empty));
        rejected(invalid.preference(), Status.INVALID, Issue.INVALID_INPUT);
        require(!invalid.passiveTranslation() && invalid.terminalSpeedLimit().isEmpty(),
                "no extra output survives a refused composition");
        var quota = steering.composeExtended(input(new Limits(3, 32, 200, 512, 0, 256)), direction);
        rejected(quota.preference(), Status.MEMORY_LIMIT, Issue.NONE);
    }

    private static void normalAndFacing(Steering steering) {
        var observed = new FacingObservation(FORWARD, ZERO, EPOCH, UP);
        var align = new Facing("rgn.align-orientation", observed, null, null, null, null);
        var axes = new Composition(new Target(ZERO, null), null, null, null, align);
        var attitude =
            new AttitudeTarget(new FacingObservation(new Vec3(1, 0, 0), ZERO, EPOCH, UP));
        var normal = new NormalVelocity(new Vec3(0, -3, -4), -5, EPOCH);
        var moving = new Input(new State(ZERO, new Vec3(2, 0, 0), OptionalLong.empty(), 0), PROFILE,
                               EPOCH, .25, SETTINGS, LIMITS);
        var request = new ExtendedComposition(axes, null, null, null, OptionalDouble.empty(),
                                              normal, null, null, attitude, NO_EXTENDED_SETTINGS);
        var combined = steering.composeExtended(moving, request);
        velocity(combined, new Vec3(2, 3, 4));
        require(near(combined.preference().angularVelocity().orElseThrow(),
                     new Vec3(0, Math.PI / 4, 0)),
                "full orientation remains independent of normal velocity");
        var rateFacing = new Facing("rgn.match-angular-velocity", observed, null, null, null, null);
        var rateAxes = new Composition(new Target(ZERO, null), null, null, null, rateFacing);
        var stale = new AngularVelocityTarget(new Vec3(0, 2, 0), new Epoch(EPOCH.frame(), 1));
        var plane = new PlaneCorrection("rgn.maintain-plane", ZERO, UP, 2, EPOCH);
        var settings = new CompositionSettings(OptionalDouble.of(2), OptionalDouble.empty());
        var conflicting = new ExtendedComposition(axes, null, plane, null, OptionalDouble.empty(),
                                                  normal, null, null, attitude, settings);
        var conflictInput = new Input(moving.observed(), PROFILE, EPOCH, moving.interval(),
                                      SETTINGS, new Limits(3, 32, 4096, 512, 0, 256));
        rejected(steering.composeExtended(conflictInput, conflicting).preference(), Status.INVALID,
                 Issue.INCOMPATIBLE_AXIS);
        var planeAndRate = new ExtendedComposition(
            rateAxes, null, plane, null, OptionalDouble.empty(), null, null, null,
            new AngularVelocityTarget(new Vec3(0, 2, 0), EPOCH), settings);
        var corrected = steering.composeExtended(moving, planeAndRate);
        velocity(corrected, new Vec3(2, 1, 0));
        require(near(corrected.preference().angularVelocity().orElseThrow(), new Vec3(0, 2, 0)),
                "plane and angular rate compose without projecting the rate");
        var refused = new ExtendedComposition(rateAxes, null, plane, null, OptionalDouble.empty(),
                                              null, null, null, stale, settings);
        rejected(steering.composeExtended(moving, refused).preference(), Status.STALE,
                 Issue.STALE_TARGET);
    }

    private static void orbitsAndLead(Steering steering) {
        var orbitSettings = new Settings(10, 100, 0, 1, OptionalDouble.empty(),
                                         new PredictionSettings(1, OptionalDouble.of(4)),
                                         new RangeSettings(0, 4, 8, 2), OptionalDouble.of(3), null);
        var response = new CompositionSettings(OptionalDouble.of(1), OptionalDouble.of(1));
        var radius = new RadiusProgram(EPOCH, 4, 4, 6);
        var spiral =
            new ExtendedComposition(EMPTY_AXES, "rgn.orbit", null, null, OptionalDouble.empty(),
                                    null, new Orbit(UP, radius, null, null), null, null, response);
        var atRadius = new Input(new State(new Vec3(4, 0, 0), ZERO, OptionalLong.empty(), 0),
                                 PROFILE, EPOCH, .25, orbitSettings, LIMITS);
        velocity(steering.composeExtended(atRadius, spiral), new Vec3(1, 0, 3));
        var frame = new Frame(new Vec3(6, 4, 2), FORWARD, UP, new Vec3(.25, .5, .75),
                              new Vec3(0, .25, 0), EPOCH, new Revision(7, 1));
        var ellipse = new Ellipse(new Vec3(1, 0, 0), 8, 2);
        var local = new ExtendedComposition(
            EMPTY_AXES, "rgn.elliptic-orbit", null, null, OptionalDouble.empty(), null,
            new Orbit(FORWARD, null, ellipse, frame), null, null, response);
        var atMajorAxis = new Input(new State(new Vec3(6, 4, 10), ZERO, OptionalLong.empty(), 0),
                                    PROFILE, EPOCH, .25, orbitSettings, LIMITS);
        velocity(steering.composeExtended(atMajorAxis, local), new Vec3(-.75, .5, .75));
        var oldFrame = new Frame(frame.origin(), frame.forward(), frame.upHint(),
                                 frame.linearVelocity(), frame.angularVelocity(),
                                 new Epoch(EPOCH.frame(), EPOCH.time() - .25), frame.observation());
        var oldOrbit = new ExtendedComposition(
            EMPTY_AXES, local.linear(), null, null, OptionalDouble.empty(), null,
            new Orbit(FORWARD, null, ellipse, oldFrame), null, null, response);
        rejected(steering.composeExtended(atMajorAxis, oldOrbit).preference(), Status.STALE,
                 Issue.STALE_TARGET);
        var target = new Target(new Vec3(1, 0, 0),
                                new TargetMotion(new Vec3(2, 0, 0), EPOCH.frame(),
                                                 new Revision(2, 1), 2, 3, TimeModel.LINEAR));
        var intercept = new Composition(target, null, null, null, null);
        var lead =
            new ExtendedComposition(intercept, "rgn.rendezvous", null, null, OptionalDouble.empty(),
                                    null, null, new Lead(new Vec3(0, 4, 0), .5, 3), null, response);
        var closing = new Input(new State(ZERO, new Vec3(4, 0, 0), OptionalLong.empty(), 0),
                                PROFILE, EPOCH, .25, orbitSettings, LIMITS);
        velocity(steering.composeExtended(closing, lead), new Vec3(2, 2.5, 0));
    }

    private static void velocity(ExtendedReport result, Vec3 expected) {
        require(result.preference().status() == Status.READY &&
                    near(result.preference().velocity().orElseThrow(), expected),
                result.toString());
    }

    private static boolean near(Vec3 actual, Vec3 expected) {
        return Math.abs(actual.x() - expected.x()) < 1e-11 &&
            Math.abs(actual.y() - expected.y()) < 1e-11 &&
            Math.abs(actual.z() - expected.z()) < 1e-11;
    }

    private static void rejected(Report report, Status status, Issue issue) {
        require(report.status() == status && report.issue() == issue &&
                    report.velocity().isEmpty() && report.angularVelocity().isEmpty(),
                report.toString());
    }

    private static void require(boolean value, String message) {
        if (!value) {
            throw new AssertionError(message);
        }
    }
}
