// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Triangle;
import rgn.internal.runtime.planning.NativeGroundPlanner;
import rgn.internal.runtime.planning.NativeMixedPlanner;
import rgn.internal.runtime.planning.NativeVolumePlanner;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.Revision;
import rgn.support.Status;

/** Profile ownership uses the existing physical fixtures, including Java encoding and native callbacks. */
public final class ProfileOwnerContract {
    private static final NavigationRequest REQUEST = new NavigationRequest(
        new Revision(251, 1), Optional.empty(), Optional.empty(), OptionalLong.empty());
    private static final NavigationRequest.Limits LIMITS =
        new NavigationRequest.Limits(8192, 64, 4, 64, 4, 4);

    private ProfileOwnerContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = GroundPlanner.load(Path.of(args[0]));
        scopes();
        foreign();
        encoding(planner, false);
        encoding(planner, true);
        callback();
        System.out.println(
            "PASS profile owner: values, lifetime/thread, reentrancy, resources/errors, transfer");
    }

    private static void scopes() throws Exception {
        var profile = ProfileRequestContract.root(ProfileRequestContract.builder());
        var setup = profile.setupWork();
        ProfileAccess.Borrow expired;
        try (profile) {
            try (var access = ProfileAccess.borrow(profile)) {
                expired = access;
                require(!access.handle().equals(MemorySegment.NULL) && access.changedStates() == 0,
                    "borrow refers to the existing profile and repair cap");
                busy(profile);
                var readFailure = new AtomicReference<Throwable>();
                var closeFailure = new AtomicReference<Throwable>();
                var thread = new Thread(() -> {
                    try {
                        access.handle();
                    } catch (Throwable failure) {
                        readFailure.set(failure);
                    }
                    try {
                        access.close();
                    } catch (Throwable failure) {
                        closeFailure.set(failure);
                    }
                });
                thread.start();
                thread.join();
                require(isStatus(readFailure.get(), Status.WRONG_THREAD)
                        && isStatus(closeFailure.get(), Status.WRONG_THREAD),
                    "another thread cannot read or release the borrow");
                require(!access.handle().equals(MemorySegment.NULL),
                    "original borrow survives foreign-thread refusal");
            }
            try {
                expired.handle();
                throw new AssertionError("expired profile borrow accepted");
            } catch (IllegalStateException expected) {
                require(expected.getMessage().contains("borrow"), "explicit borrow expiry");
            }
            try {
                try (var access = ProfileAccess.borrow(profile)) {
                    throw new ScopeFailure();
                }
            } catch (ScopeFailure expected) {
            }
            require(profile.setupWork() == setup, "scope does not spend or renew setup work");
            try (var next = ProfileAccess.borrow(profile)) {
                require(
                    !next.handle().equals(MemorySegment.NULL), "exception restores scope access");
            }
        }
        require(profile.setupWork() == setup && profile.requestReport().isEmpty(),
            "copied metadata remains readable after close");
        profile.close();
        try {
            ProfileAccess.borrow(profile);
            throw new AssertionError("closed profile borrowed");
        } catch (IllegalStateException expected) {
        }
    }

    private static void foreign() {
        var calls = new AtomicInteger();
        var foreign = NavigationProfile.class.cast(
            Proxy.newProxyInstance(NavigationProfile.class.getClassLoader(),
                new Class<?>[] {NavigationProfile.class}, (proxy, method, arguments) -> {
                    calls.incrementAndGet();
                    throw new AssertionError(method);
                }));
        for (Runnable operation : new Runnable[] {()
                                                      -> ProfileAccess.borrow(foreign),
                 ()
                     -> NativeGroundPlanner.openResolvedProfile(
                         foreign, null, null, null, null, null, null),
                 ()
                     -> NativeVolumePlanner.openResolvedProfile(foreign, null, null, null),
                 () -> NativeMixedPlanner.openResolvedProfile(foreign, null, null, null, null, null)}) {
            try {
                operation.run();
                throw new AssertionError("foreign profile admitted to native transport");
            } catch (IllegalArgumentException expected) {
                require(expected.getMessage().contains("RGN-built"), "native capability required");
            }
        }
        require(calls.get() == 0, "foreign callbacks are not consulted as native authority");
    }

    private static void encoding(GroundPlanner planner, boolean fail) {
        var input = GroundContract.request(12, 1024, 4_000_000);
        try (var profile = ProfileRequestContract.root(ProfileRequestContract.builder())) {
            var reads = new AtomicInteger();
            var mesh = input.mesh();
            var triangles = new AbstractList<Triangle>() {
                private void checked() {
                    reads.incrementAndGet();
                    busy(profile);
                    if (fail)
                        throw new ScopeFailure();
                }
                @Override
                public Triangle get(int index) {
                    checked();
                    return mesh.triangles().get(index);
                }
                @Override
                public int size() {
                    checked();
                    return mesh.triangles().size();
                }
            };
            var borrowed = new GroundRequest.Mesh(triangles, mesh.origin(), mesh.up(),
                mesh.localBounds(), mesh.cellSize(), mesh.cellHeight(), mesh.bodyHeight(),
                mesh.bodyRadius(), mesh.climb(), mesh.inputError(), mesh.slopeDegrees(),
                mesh.contourErrorCells(), mesh.edgeLengthCells(), mesh.minimumRegionCells(),
                mesh.mergeRegionCells(), mesh.verticesPerPolygon());
            var attempt = new GroundRequest.Attempt(input.world(), input.request(),
                input.body(), borrowed, input.gravity(), input.start(), input.goal());
            var settings = input.settings();
            var source = new NavigationProfile.GroundSource(settings.edgeSpacing(),
                settings.projectionDistance(), input.limits().sourceStates(),
                input.limits().sourceBytes());
            var limits = GroundRequest.AttemptLimits.from(input.limits());
            try (var plan = profile.openGround(
                     attempt, source, limits, new GroundContract.Host(.5), null)) {
                if (fail)
                    throw new AssertionError("encoding failure was swallowed");
                require(reads.get() > 0, "host collection checked during pinned preparation");
                profile.close();
                GroundContract.finish(plan, Status.READY);
            } catch (ScopeFailure expected) {
                require(fail && reads.get() > 0, "original encoding exception propagated");
                try (var plan = ProfileRequestContract.chain(planner, profile)
                         .open(input.request(), new GroundContract.Host(.5), limits)) {
                    GroundContract.finish(plan, Status.READY);
                }
            }
        }
    }

    private static void callback() {
        try (var profile = ProfileSteeringContract.profile(true, false, 0, false)) {
            var host = new ProfileSteeringContract.Host();
            var calls = new AtomicInteger();
            host.duringValidation = () -> {
                busy(profile);
                calls.incrementAndGet();
            };
            var input = ProfileSteeringContract.request(
                ProfileSteeringContract.initial(true), ProfileSteeringContract.LIMITS, null, null);
            var prepared = profile.prepareSteeringPhase(input, host);
            require(prepared.diagnostics().status() == Status.READY && calls.get() > 0,
                "native validator runs under the same pinned profile");
            try (var phase = prepared.phase().orElseThrow()) {
                profile.close();
            }
        }
    }

    private static void busy(NavigationProfile profile) {
        expect(Status.REENTRANT, profile::close);
        expect(Status.REENTRANT, () -> profile.forRequest(REQUEST, LIMITS));
        expect(Status.REENTRANT, () -> ProfileAccess.borrow(profile));
    }

    private static void expect(Status status, Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("profile operation unexpectedly admitted");
        } catch (PlanningException expected) {
            require(expected.report().status() == status && expected.report().work() == 0,
                "explicit refusal without native work or new grant");
        }
    }

    private static boolean isStatus(Throwable failure, Status status) {
        return failure instanceof PlanningException error && error.report().status() == status;
    }

    private static final class ScopeFailure extends RuntimeException {}

    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
