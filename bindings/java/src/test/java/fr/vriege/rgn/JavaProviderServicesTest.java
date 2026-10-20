package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.inspection.InspectionConfig;
import fr.vriege.rgn.navigation.inspection.InspectionLayer;
import fr.vriege.rgn.navigation.inspection.InspectionPrimitive;
import fr.vriege.rgn.navigation.inspection.NavigationInspection;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.trajectory.TrajectoryRoomPreference;
import fr.vriege.rgn.navigation.trajectory.TrajectorySegmentStatus;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.List;
import java.util.Set;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;

final class JavaProviderServicesTest {
    private JavaProviderServicesTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void hostServices(RGN sdk) {
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4));
        var start = new Vec3(.5F, 1.5F, 1.5F);
        var end = new Vec3(3.5F, 1.5F, 1.5F);
        var fail = new AtomicBoolean();
        var original = new IllegalArgumentException("host oracle failure");
        var closing = new AtomicReference<RetainedTrajectoryConstraint>();
        var oracle = new TrajectoryRoomPreference() {
            public TrajectoryConstraintStamp stamp() {
                return new TrajectoryConstraintStamp(19, 41, 3);
            }

            public boolean contains(Vec3 p) {
                if (fail.get()) throw original;
                if (closing.get() != null) closing.get().close();
                return p.x() >= 0;
            }

            public boolean permitsSegment(Vec3 a, Vec3 b, float radius) {
                return a.x() >= radius && b.x() >= radius;
            }

            public float preferredRoom(Vec3 p, float radius, float horizon) {
                return horizon * .5F;
            }
        };
        RetainedTrajectoryConstraint kept;
        try (var first = sdk.retainConstraint(oracle)) {
            kept = sdk.retainConstraint(first);
        }
        try (kept) {
            check(kept.contains(start) && kept.preferredRoom(start, .1F, 2) == 1, "retained callbacks and room");
            fail.set(true);
            try {
                kept.contains(start);
                throw new AssertionError("callback failure lost");
            } catch (IllegalStateException error) {
                check(error.getCause() == original, "original host cause");
            }
            fail.set(false);
            check(kept.contains(start), "callback retry not poisoned");
            closing.set(kept);
            try {
                kept.contains(start);
                throw new AssertionError("reentrant close accepted");
            } catch (IllegalStateException error) {
                check(error.getCause() instanceof IllegalStateException, "close guard");
            }
            closing.set(null);
            check(kept.contains(start), "close guard preserves oracle");
        }
        RetainedTrajectoryConstraint captured;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var nativeProvider = volume.captureProvider();
                var path = nativeProvider.findPath(start, end);
                var nativeOracle = nativeProvider.captureMotionConstraint(path)) {
            var full = path.data();
            var inspection = new NavigationInspection(
                    NavigationInspection.Status.SUCCESS,
                    NavigationDomains.VOLUME,
                    41,
                    3,
                    0,
                    0,
                    Set.of(InspectionLayer.REGIONS),
                    Set.of(InspectionLayer.REGIONS),
                    Set.of(),
                    List.of(new InspectionPrimitive(
                            InspectionPrimitive.Kind.POINT, InspectionLayer.REGIONS, 7, 41, 2, List.of(start))),
                    1);
            try (var host = sdk.provider(p -> p.domain(NavigationDomains.VOLUME)
                    .bounds(bounds)
                    .strategy(r -> {
                        throw new AssertionError("service must not plan");
                    })
                    .inspection(config -> {
                        if (fail.get()) throw original;
                        return inspection;
                    })
                    .constraint(data -> {
                        check(data.equals(full), "complete path copied for capture");
                        return fail.get() ? null : nativeOracle;
                    }))) {
                check(host.inspect().equals(inspection), "common inspection roundtrip");
                fail.set(true);
                try {
                    host.inspect();
                    throw new AssertionError("inspection failure lost");
                } catch (IllegalStateException error) {
                    check(error.getCause() == original, "inspection cause");
                }
                try {
                    host.captureMotionConstraint(path).close();
                    throw new AssertionError("null oracle accepted");
                } catch (NativeException error) {
                    check(error.status() == NativeStatus.NOT_SUPPORTED, "null oracle refusal");
                }
                fail.set(false);
                try {
                    host.inspect(new InspectionConfig(Set.of(InspectionLayer.REGIONS), 0));
                    throw new AssertionError("budget ignored");
                } catch (IllegalStateException error) {
                    check(error.getCause() instanceof IllegalArgumentException, "budget callback refusal");
                }
                captured = host.captureMotionConstraint(path);
            }
        }
        try (captured) {
            check(captured.permitsSegment(start, end, .1F), "captured native alias survives all owners");
            check(
                    captured.classifySegment(start, end, .1F) == TrajectorySegmentStatus.PERMITTED,
                    "native Volume typed certificate survives provider and world owners");
        }
    }

    static void run() {
        var sdk = RGN.loadDefault();
        hostServices(sdk);
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4));
        var start = new Vec3(.5F, 1.5F, 1.5F);
        var end = new Vec3(3.5F, 1.5F, 1.5F);
        RetainedTrajectoryConstraint retained;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var provider = volume.captureProvider()) {
            var info = provider.info();
            check(
                    info.valid()
                            && info.domain() == NavigationDomains.VOLUME
                            && info.bounds().equals(bounds),
                    "metadata");
            check(info.queryRevision().isPresent(), "checked revision");
            check(!provider.queryCapabilities().nativeAlgorithms().isEmpty(), "capabilities");
            var config = InspectionConfig.defaults();
            check(provider.inspect(config).equals(volume.inspect(config)), "shared inspection");
            for (var query : new PathQuery[] {PathQuery.between(start, end), PathQuery.between(end, start)}) {
                try (var estimate = provider.estimatePath(query)) {
                    check(estimate.info().status() == PathResultStatus.SUCCESS, "estimate status");
                    check(estimate.info().endpoint().equals(query.goal()), "estimate endpoint");
                    check(estimate.message() != null, "estimate diagnostic");
                    try (var path = estimate.path().orElseThrow();
                            var direct = provider.findPath(query)) {
                        check(path.pointCount() == direct.pointCount(), "materialized route");
                    }
                }
            }
            try (var path = provider.findPath(start, end)) {
                retained = provider.captureMotionConstraint(path);
                volume.setOccupied(2, 1, 1, true);
                try (var newer = volume.captureProvider()) {
                    check(newer.inspect().revision() != provider.inspect().revision(), "new publication");
                    try {
                        newer.captureMotionConstraint(path).close();
                        throw new AssertionError("stale oracle accepted");
                    } catch (NativeException failure) {
                        check(failure.status() == NativeStatus.NOT_SUPPORTED, "stale refusal");
                    }
                }
                check(retained.permitsSegment(start, end, .1F), "old generation retained");
            }
        }
        try (retained) {
            check(retained.stamp().domain() == NavigationDomains.VOLUME, "retained stamp");
            check(retained.contains(start) && !retained.contains(new Vec3(-1, 1, 1)), "oracle after owners close");
            check(
                    retained.permitsSegment(start, end, .1F) && !retained.permitsSegment(start, end, 1.F),
                    "body clearance");
            check(Float.isFinite(retained.preferredRoom(start, .1F, 1)), "soft room score");
        }
        try (var host = sdk.provider(p -> p.domain(NavigationDomains.VOLUME)
                .bounds(bounds)
                .revision(() -> {
                    throw new IllegalStateException("unavailable");
                })
                .strategy(r -> {
                    throw new AssertionError("metadata must not query");
                }))) {
            check(host.info().queryRevision().isEmpty(), "failed revision remains unavailable");
            check(host.queryCapabilities().nativeAlgorithms().isEmpty(), "host domain does not imply capabilities");
            check(host.inspect().available().isEmpty(), "missing host inspection explicit");
        }
        System.out.println("Java direct provider contracts passed");
    }
}
