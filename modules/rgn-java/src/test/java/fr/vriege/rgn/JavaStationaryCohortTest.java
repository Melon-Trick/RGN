package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.coordination.ReservationConfig;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.guidance.PreparedStationaryCohort;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortGrant;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortInfo;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortInitialConflict;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryCohortMember;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryGroundBody;
import fr.vriege.rgn.navigation.coordination.guidance.StationaryVisibilityPolicy;
import fr.vriege.rgn.navigation.movement.MovementController;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementPredictionMode;
import fr.vriege.rgn.navigation.movement.MovementPreparationStatus;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.trajectory.MotionPlanConfig;
import fr.vriege.rgn.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.SmoothingConfig;
import fr.vriege.rgn.navigation.trajectory.SmoothingCurve;
import fr.vriege.rgn.navigation.trajectory.SmoothingOptimizer;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.world.ComputeBackend;
import fr.vriege.rgn.navigation.world.IncrementalAlgorithm;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.RetainedMemoryBudget;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.UncheckedIOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/** Same finite input family as the public C11 owner, with Java callback/lifetime checks. */
final class JavaStationaryCohortTest {
    private JavaStationaryCohortTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static final class Plane implements TrajectoryConstraint {
        long revision = 1, calls, exactRadiusCalls;
        float minimumRadius;
        Runnable onStamp = () -> {};

        @Override
        public TrajectoryConstraintStamp stamp() {
            ++calls;
            onStamp.run();
            return new TrajectoryConstraintStamp(NavigationDomains.GROUND, 1, revision);
        }

        @Override
        public boolean contains(Vec3 point) {
            return true;
        }

        @Override
        public boolean permitsSegment(Vec3 from, Vec3 to, float radius) {
            if (radius == minimumRadius) ++exactRadiusCalls;
            return radius >= minimumRadius;
        }
    }

    private static Vec3 place(float x, float y, float scale, int turn) {
        for (int i = 0; i < turn; ++i) {
            float previous = x;
            x = -y;
            y = previous;
        }
        return new Vec3(16 + scale * x, -8 + scale * y, 2);
    }

    private static final class Fixture implements AutoCloseable {
        final RGN sdk;
        final Plane plane = new Plane();
        final RetainedMemoryBudget budget;
        final RetainedTrajectoryConstraint terrain;
        final List<MovementController> controllers = new ArrayList<>();
        final List<StationaryCohortMember> members = new ArrayList<>();
        final List<StationaryGroundBody> fixed = new ArrayList<>();
        final ExecutionControl control;
        StationaryCohortGrant grant;

        Fixture(RGN sdk, float scale, int turn, boolean reverse) {
            this(sdk, scale, turn, reverse, 1);
        }

        Fixture(RGN sdk, float scale, int turn, boolean reverse, float clearanceFactor) {
            this.sdk = sdk;
            plane.minimumRadius = .125F * scale * clearanceFactor;
            budget = sdk.retainedMemoryBudget(2097152);
            terrain = sdk.retainConstraint(plane);
            control = ExecutionControl.defaults().memory(budget);
            grant = new StationaryCohortGrant(
                    16, 2, 100000, .025F * scale, new MotionScheduleConfig(0, 1.F / 30, 4096, 0, Vec3.ZERO));
            var defaults = AgentProfile.defaults();
            var profile = new AgentProfile(
                    List.of(NavigationDomains.GROUND),
                    List.of(),
                    .125F * scale,
                    .25F * scale,
                    2 * scale,
                    8 * scale,
                    8 * scale,
                    64 * scale,
                    defaults.maximumTurnRateRadians(),
                    false);
            var settings = MovementControllerConfig.defaults();
            var config = new MovementControllerConfig(
                    .1F * scale,
                    .5F * scale,
                    scale,
                    settings.minimumProgressDistance(),
                    settings.stallTimeoutSeconds(),
                    settings.maximumProgressSampleSeconds(),
                    MotionPlanConfig.defaults()
                            .withSmoothing(SmoothingConfig.defaults()
                                    .withCurve(SmoothingCurve.POLYLINE)
                                    .withOptimizer(SmoothingOptimizer.NONE)),
                    settings.maximumPredictionSteps(),
                    .2F * scale,
                    MovementPredictionMode.TRACKING);
            var routing = new IncrementalConfig(
                    64, 256, 4096, IncrementalAlgorithm.REVERSE_LPA, false, budget, ComputeBackend.CPU);
            for (int i = 0; i < 2; ++i) {
                int slot = reverse ? 1 - i : i;
                var configuration = sdk.createMovementController(profile, config);
                controllers.add(configuration);
                members.add(StationaryCohortMember.builder()
                        .identity(i + 1)
                        .intentionRevision(1)
                        .configuration(configuration)
                        .terrain(terrain)
                        .expectedSource(new TrajectoryConstraintStamp(NavigationDomains.GROUND, 1, 1))
                        .initial(MovementState.stationaryAt(place(slot == 1 ? 4 : -4, -2, scale, turn)))
                        .centerOffset(Vec3.ZERO)
                        .target(place(slot == 1 ? -4 : 4, 2, scale, turn))
                        .bodyRadius(profile.radius())
                        .clearanceRadius(profile.radius() * clearanceFactor)
                        .arrivalPrecision(.1F * scale)
                        .routing(routing)
                        .visibility(StationaryVisibilityPolicy.MATERIALIZED)
                        .maximumPairChecks(100000)
                        .modes(List.of(MovementPredictionMode.TRACKING, MovementPredictionMode.BRAKING_PREFIX))
                        .execution(control)
                        .build());
            }
            fixed.add(new StationaryGroundBody(
                    place(12, 12, scale, turn), Vec3.ZERO, Vec3.ZERO, Vec3.ZERO, profile.radius()));
        }

        PreparedStationaryCohort prepare() {
            return sdk.prepareStationaryGroundCohort(members, fixed, grant, control);
        }

        void closeInputs() {
            for (var controller : controllers) controller.close();
            terrain.close();
        }

        @Override
        public void close() {
            closeInputs();
            budget.close();
        }
    }

    private static void transformed(RGN sdk, float clearanceFactor) {
        int variants = 0;
        for (float scale : new float[] {.5F, 1, 2})
            for (int turn = 0; turn < 4; ++turn)
                for (boolean reverse : new boolean[] {false, true}) {
                    try (var fixture = new Fixture(sdk, scale, turn, reverse, clearanceFactor)) {
                        try (var owner = fixture.prepare();
                                var table = sdk.reservations(new ReservationConfig(16, 16384, .1, 0))) {
                            var info = owner.info();
                            check(
                                    info.status() == MovementPreparationStatus.SUCCESS
                                            && info.members() == 2
                                            && info.orders() == 1
                                            && info.grant().orElseThrow().equals(fixture.grant)
                                            && info.certificateChecks() > 3
                                            && fixture.plane.exactRadiusCalls > 0,
                                    "native grant/configuration/counters are transported exactly");
                            check(owner.order().equals(List.of(0L, 1L)), "native selected permutation");
                            check(
                                    table.advance(1, info.beginSeconds()) == ReservationStatus.SUCCESS,
                                    "same table begin");
                            for (int i = 0; i < 2; ++i) {
                                var receipt = owner.member(i);
                                var points = owner.points(i);
                                check(
                                        receipt.identity() == i + 1 && receipt.intentionRevision() == 1,
                                        "owned receipt remains in input order");
                                check(
                                        points.getFirst().seconds() == info.beginSeconds()
                                                && points.getLast().seconds() == info.endSeconds(),
                                        "full waits and terminal holds");
                                check(
                                        table.reserve(
                                                                1,
                                                                receipt.identity(),
                                                                receipt.bodyRadius() + fixture.grant.trackingMargin(),
                                                                points)
                                                        .status()
                                                == ReservationStatus.SUCCESS,
                                        "unchanged native continuous table accepts full cohort");
                            }
                        }
                        check(fixture.budget.info().usedBytes() == 0, "all native owner storage retired");
                        ++variants;
                    }
                }
        check(variants == 24, "complete transformed family ran");
    }

    private static void captureAndLifetime(RGN sdk) {
        try (var fixture = new Fixture(sdk, 1, 0, false)) {
            fixture.plane.onStamp = () -> {
                if (fixture.plane.calls != 1) return;
                fixture.members.clear();
                fixture.fixed.clear();
                fixture.grant = new StationaryCohortGrant(0, 0, 0);
                boolean refused = false;
                try {
                    fixture.controllers.getFirst().close();
                } catch (IllegalStateException expected) {
                    refused = true;
                }
                check(refused, "no resource closes during its active synchronous borrow");
            };
            var owner = fixture.prepare();
            try {
                check(
                        owner.info().status() == MovementPreparationStatus.SUCCESS
                                && owner.info().grant().orElseThrow().maximumOrders() == 2,
                        "pre-callback frozen input lists and grant");
                fixture.closeInputs();
                check(
                        owner.sourceStatus() == MovementPreparationStatus.SUCCESS,
                        "native source outlives Java source handles");
                try (var candidate = owner.candidate(0)) {
                    ++fixture.plane.revision;
                    check(
                            owner.sourceStatus() == MovementPreparationStatus.STALE_SOURCE,
                            "generation revalidation remains explicit");
                    owner.close();
                    check(
                            candidate.info().status() == MovementPreparationStatus.SUCCESS
                                    && candidate.info().selectedMode().orElseThrow() == MovementPredictionMode.TRACKING
                                    && candidate.forecast().points().size() > 2,
                            "extracted native candidate survives complete cohort");
                }
            } finally {
                owner.close();
            }
            check(fixture.budget.info().usedBytes() == 0, "last extracted candidate releases its independent ledger");
        }
    }

    private static void refusalsAndCallback(RGN sdk) {
        try (var fixture = new Fixture(sdk, 1, 0, false)) {
            fixture.grant =
                    new StationaryCohortGrant(16, 0, 100000, fixture.grant.trackingMargin(), fixture.grant.forecast());
            try (var owner = fixture.prepare()) {
                check(
                        owner.info().status() == MovementPreparationStatus.INVALID_REQUEST
                                && fixture.plane.calls == 0
                                && owner.order().isEmpty(),
                        "no implicit order permission and no partial result");
            }
            fixture.grant =
                    new StationaryCohortGrant(16, 2, 1, fixture.grant.trackingMargin(), fixture.grant.forecast());
            try (var owner = fixture.prepare()) {
                check(
                        owner.info().status() == MovementPreparationStatus.BUDGET_EXCEEDED
                                && owner.info().certificateChecks() == 1
                                && owner.info().physicalSteps() == 0,
                        "initial certificate shares the cumulative quota");
            }
            fixture.grant =
                    new StationaryCohortGrant(16, 2, 100000, fixture.grant.trackingMargin(), fixture.grant.forecast());
            var failure = new IllegalStateException("cohort original Java stamp failure");
            fixture.plane.onStamp = () -> {
                throw failure;
            };
            boolean same = false;
            try (var unexpected = fixture.prepare()) {
                throw new AssertionError("foreign failure returned a result: " + unexpected.info());
            } catch (IllegalStateException actual) {
                // Retained callbacks use the established invokeChecked contract:
                // the wrapper preserves the original host failure as its exact cause.
                same = actual.getCause() == failure;
            }
            check(
                    same && fixture.budget.info().usedBytes() == 0,
                    "foreign Java exception preserved with complete retirement");
            fixture.plane.onStamp = () -> {};
            try (var cancellation = sdk.cancellationToken()) {
                cancellation.cancel();
                try (var owner = sdk.prepareStationaryGroundCohort(
                        fixture.members, fixture.fixed, fixture.grant, fixture.control.cancellation(cancellation))) {
                    check(
                            owner.info().status() == MovementPreparationStatus.CANCELLED
                                    && owner.info().orders() == 0,
                            "collective cancellation spends no physical work");
                }
            }
        }
    }

    private static StationaryCohortMember.Builder named(StationaryCohortMember member, int omitted) {
        var builder = StationaryCohortMember.builder()
                .configuration(member.configuration())
                .terrain(member.terrain())
                .expectedSource(member.expectedSource())
                .initial(member.initial())
                .centerOffset(member.centerOffset())
                .target(member.target())
                .routing(member.routing())
                .visibility(member.visibility())
                .modes(member.modes())
                .execution(member.execution());
        if (omitted != 0) builder.identity(member.identity());
        if (omitted != 1) builder.intentionRevision(member.intentionRevision());
        if (omitted != 2) builder.bodyRadius(member.bodyRadius());
        if (omitted != 3) builder.clearanceRadius(member.clearanceRadius());
        if (omitted != 4) builder.arrivalPrecision(member.arrivalPrecision());
        if (omitted != 5) builder.maximumPairChecks(member.maximumPairChecks());
        return builder;
    }

    private static void namedConstruction(RGN sdk) {
        try (var fixture = new Fixture(sdk, 1, 0, false)) {
            var member = fixture.members.getFirst();
            var legacy = new StationaryCohortMember(
                    member.identity(),
                    member.intentionRevision(),
                    member.configuration(),
                    member.terrain(),
                    member.expectedSource(),
                    member.initial(),
                    member.centerOffset(),
                    member.target(),
                    member.bodyRadius(),
                    member.clearanceRadius(),
                    member.arrivalPrecision(),
                    member.routing(),
                    member.visibility(),
                    member.maximumPairChecks(),
                    member.modes(),
                    member.execution());
            check(legacy.equals(member), "named construction retains the public constructor values");
            var fields = List.of(
                    "identity",
                    "intentionRevision",
                    "bodyRadius",
                    "clearanceRadius",
                    "arrivalPrecision",
                    "maximumPairChecks");
            for (int omitted = 0; omitted < fields.size(); ++omitted) {
                boolean refused = false;
                try {
                    named(member, omitted).build();
                } catch (IllegalStateException failure) {
                    refused = failure.getMessage().equals("Missing required cohort field: " + fields.get(omitted));
                }
                check(refused, "a missing numeric input cannot become an implicit zero: " + fields.get(omitted));
            }
            var modes = new ArrayList<>(member.modes());
            var builder = named(member, -1).modes(modes);
            var first = builder.build();
            modes.clear();
            check(first.equals(member), "build snapshots the mode list through canonical validation");
            var second = builder.identity(0)
                    .intentionRevision(0)
                    .clearanceRadius(0)
                    .maximumPairChecks(0)
                    .modes(member.modes())
                    .build();
            check(
                    first.equals(member)
                            && second.identity() == 0
                            && second.intentionRevision() == 0
                            && second.clearanceRadius() == 0
                            && second.maximumPairChecks() == 0,
                    "explicit zero remains distinct from omission and builder reuse preserves prior inputs");
            boolean namedNull = false;
            try {
                named(member, -1).terrain(null).build();
            } catch (NullPointerException failure) {
                namedNull = "terrain".equals(failure.getMessage());
            }
            check(namedNull, "a missing reference identifies its owning input");
            check(
                    fixture.plane.calls == 0 && fixture.budget.info().usedBytes() == 0,
                    "named input construction performs no oracle work or native admission");
        }
        System.out.println("cohort_builder_required_inputs=6 cohort_builder_snapshot_checks=2");
    }

    private static void prunedOrdering(RGN sdk) {
        for (float scale : new float[] {.5F, 1, 2})
            for (int turn = 0; turn < 4; ++turn)
                try (var fixture = new Fixture(sdk, scale, turn, false)) {
                    var first = fixture.members.getFirst();
                    var second = fixture.members.get(1);
                    fixture.members.set(
                            0,
                            named(first, -1).target(second.initial().position()).build());
                    fixture.members.set(
                            1,
                            named(second, -1).target(place(4, 2, scale, turn)).build());
                    for (int i = 0; i < 2; ++i) {
                        float y = i == 0 ? -8 : -6;
                        fixture.members.add(named(first, -1)
                                .identity(i + 3)
                                .initial(MovementState.stationaryAt(place(12, y, scale, turn)))
                                .target(place(14, y, scale, turn))
                                .build());
                    }
                    try (var prepared = fixture.prepare()) {
                        var info = prepared.info();
                        check(
                                info.status() == MovementPreparationStatus.SUCCESS
                                        && info.orders() == 2
                                        && info.candidates() == 5
                                        && info.certificates() == 1
                                        && info.members() == 4
                                        && prepared.order().equals(List.of(1L, 0L, 2L, 3L)),
                                "native pruning changes the first member within two explicit trials");
                    }
                }
        System.out.println("stationary_java_pruned_orders=12");
    }

    private static void initialConflicts(RGN sdk) {
        for (float scale : new float[] {.5F, 1, 2})
            for (int turn = 0; turn < 4; ++turn)
                for (int kind = 0; kind < 3; ++kind)
                    try (var fixture = new Fixture(sdk, scale, turn, false)) {
                        var expected = new StationaryCohortInitialConflict(0, 1, false, false);
                        if (kind == 0)
                            fixture.members.set(
                                    1,
                                    named(fixture.members.get(1), -1)
                                            .initial(fixture.members.getFirst().initial())
                                            .build());
                        else if (kind == 1) {
                            var fixed = fixture.fixed.getFirst();
                            fixture.fixed.set(
                                    0,
                                    new StationaryGroundBody(
                                            fixture.members.getFirst().initial().position(),
                                            fixed.velocity(),
                                            fixed.acceleration(),
                                            fixed.centerOffset(),
                                            fixed.radius()));
                            expected = new StationaryCohortInitialConflict(0, 0, false, true);
                        } else {
                            fixture.fixed.add(fixture.fixed.getFirst());
                            expected = new StationaryCohortInitialConflict(0, 1, true, true);
                        }
                        try (var prepared = fixture.prepare()) {
                            var info = prepared.info();
                            check(
                                    info.status() == MovementPreparationStatus.NO_PATH
                                            && info.initialConflict()
                                                    .orElseThrow()
                                                    .equals(expected)
                                            && info.members() == 0
                                            && info.orders() == 0
                                            && info.physicalSteps() == 0
                                            && fixture.budget.info().usedBytes() == 0,
                                    "native initial conflict survives refusal without retaining inputs or candidates");
                            var compatible = new StationaryCohortInfo(
                                    info.status(),
                                    info.members(),
                                    info.orders(),
                                    info.candidates(),
                                    info.certificates(),
                                    info.physicalSteps(),
                                    info.certificateChecks(),
                                    info.observedAdmittedBytes(),
                                    info.beginSeconds(),
                                    info.endSeconds(),
                                    info.exhaustedOrderSpace(),
                                    info.grant());
                            check(
                                    compatible.initialConflict().isEmpty(),
                                    "previous diagnostic constructor remains available");
                        }
                    }
        System.out.println("stationary_java_initial_conflicts=36");
    }

    private static void composedCapability(RGN sdk, String[] row, float scale, boolean reverse) {
        var domains = List.of(NavigationDomains.GROUND, NavigationDomains.VOLUME, NavigationDomains.SURFACE);
        try (var fixture = new Fixture(sdk, scale, 0, reverse)) {
            fixture.grant = new StationaryCohortGrant(
                    16,
                    Long.parseLong(row[3]),
                    Long.parseLong(row[4]),
                    fixture.grant.trackingMargin(),
                    fixture.grant.forecast());
            for (int i = 0; i < fixture.members.size(); ++i) {
                var member = fixture.members.get(i);
                var initial = member.initial();
                var velocity = new Vec3(Float.parseFloat(row[2]) * scale, 0, 0);
                fixture.members.set(
                        i,
                        named(member, -1)
                                .expectedSource(
                                        new TrajectoryConstraintStamp(domains.get(Integer.parseInt(row[1])), 1, 1))
                                .initial(new MovementState(
                                        initial.position(),
                                        velocity,
                                        initial.acceleration(),
                                        initial.forward(),
                                        initial.up(),
                                        initial.support()))
                                .build());
            }
            try (var owner = fixture.prepare()) {
                check(
                        owner.info().status().nativeValue() == Integer.parseInt(row[5]),
                        "native composed capability receipt: " + row[0]);
                System.out.println("composition_java " + row[0] + " scale=" + scale + " reverse=" + reverse + " status="
                        + owner.info().status().nativeValue());
            }
        }
    }

    private static void composedCapabilities(RGN sdk) {
        var resource = JavaStationaryCohortTest.class.getResourceAsStream("/composition-capabilities.csv");
        check(resource != null, "shared composed capability corpus packaged");
        try (var reader = new BufferedReader(new InputStreamReader(resource, StandardCharsets.UTF_8))) {
            int count = 0;
            for (var line = reader.readLine(); line != null; line = reader.readLine()) {
                if (line.startsWith("#")) continue;
                var row = line.split(",");
                check(row.length == 7, "complete shared capability input");
                for (float scale : new float[] {.5F, 1, 2})
                    for (boolean reverse : new boolean[] {false, true}) {
                        composedCapability(sdk, row, scale, reverse);
                        ++count;
                    }
            }
            check(count == 48, "all composed capability variants consumed");
        } catch (IOException error) {
            throw new UncheckedIOException(error);
        }
    }

    static void run() {
        var sdk = RGN.loadDefault();
        composedCapabilities(sdk);
        namedConstruction(sdk);
        prunedOrdering(sdk);
        initialConflicts(sdk);
        for (float clearance : new float[] {0, .5F, 1, 2}) transformed(sdk, clearance);
        captureAndLifetime(sdk);
        refusalsAndCallback(sdk);
        System.out.println(
                "Stationary cohort Java: 96 transforms/oracle-clearance cases, capture/lifetime, quotas and callback refusals passed");
    }
}
