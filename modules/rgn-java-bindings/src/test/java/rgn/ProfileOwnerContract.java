// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Triangle;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.context.AgentPlanRequest;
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
        try (profile) {
            var failed = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    expect(Status.WRONG_THREAD, profile::routingDomains);
                    expect(Status.WRONG_THREAD, profile::close);
                } catch (Throwable failure) {
                    failed.set(failure);
                }
            });
            thread.start();
            thread.join();
            if (failed.get() != null)
                throw new AssertionError("foreign thread affected the profile", failed.get());
            try (var child = profile.forRequest(REQUEST, LIMITS)) {
                require(child.routingDomains().equals(profile.routingDomains()) &&
                            profile.setupWork() == setup,
                        "refusal preserves owner and setup work");
                profile.close();
                require(!child.routingDomains().isEmpty() && child.requestReport().isPresent(),
                        "resolved configuration owns its snapshot");
            }
        }
        require(profile.setupWork() == setup && profile.requestReport().isEmpty(),
            "copied metadata remains readable after close");
        profile.close();
        try {
            profile.routingDomains();
            throw new AssertionError("closed profile queried");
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
        try (var context = NavigationContextContract.context(
                 false, new NavigationContextContract.Host(), NavigationContextContract.LIMITS);
             var request = context.agent(42, new AgentPlanRequest.Limits(4096))) {
            try {
                request.usingProfile(foreign);
                throw new AssertionError("foreign profile admitted to native transport");
            } catch (IllegalArgumentException expected) {
                require(expected.getMessage().contains("RGN JNI profile"),
                        "native capability required");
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
        expect(Status.REENTRANT, profile::routingDomains);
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

    private static final class ScopeFailure extends RuntimeException {}

    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
