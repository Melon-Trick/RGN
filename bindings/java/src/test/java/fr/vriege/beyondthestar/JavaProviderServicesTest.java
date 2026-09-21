package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.inspection.InspectionConfig;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;

final class JavaProviderServicesTest {
    private JavaProviderServicesTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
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
