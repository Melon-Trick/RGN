// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.support.Revision;
import rgn.support.Status;

/** Real public request values, fixed native reports and physical consumers of the derived owner. */
public final class JniPublicProfileRequestContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final Revision REQUEST = new Revision(20, 1);
    private static final NavigationRequest.Limits LIMITS = limits(WORK, 4096, 8, 4096, 16, 16);
    private static NavigationRequest.Limits
    limits(long work, long keys, long moves, long movementKeys, long durations, long weights) {
        return new NavigationRequest.Limits(work, keys, moves, movementKeys, durations, weights);
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static NavigationRequest request(boolean override) {
        return new NavigationRequest(
            REQUEST, Optional.empty(),
            override ? Optional.of(new NavigationRequest.Search(32, 64, BYTES)) : Optional.empty(),
            override ? OptionalLong.of(65536) : OptionalLong.empty());
    }
    private static void composition() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var built = f.profile.request(request(true), LIMITS);
            require(built.report().status() == Status.READY && built.profile().isPresent() &&
                        built.requestReport().isPresent(),
                    "actual native request " + built);
            try (var child = built.profile().orElseThrow()) {
                var v = built.requestReport().orElseThrow().configuration();
                require(v.effective().equals(REQUEST) &&
                            v.request().orElseThrow().equals(REQUEST) &&
                            v.common().equals(new Revision(10, 1)) &&
                            v.profile().orElseThrow().equals(new Revision(11, 1)),
                        "actual lineage");
                require(v.searchOrigin() == Origin.REQUEST && v.pathOrigin() == Origin.REQUEST &&
                            v.search().states() == 32 && v.pathBytes() == 65536,
                        "exact overrides/origins");
                require(v.sharedMovementTable() && v.sharedEntries() == 1 &&
                            built.requestReport().orElseThrow().repair().isEmpty(),
                        "native sharing/absence");
                f.profile.close();
                require(child.navigationConfiguration(false).orElseThrow().equals(v),
                        "fixed metadata survives parent close");
            }
        }
        var base = JniProfileContract.setupInput(Optional.empty());
        var input = new NativeProfile.Input(base.common(), base.profile(), base.revisions(),
                                            base.selection(), Optional.empty(),
                                            base.internalPolicy(), base.externalPolicy(),
                                            Optional.of(new NativeProfile.RepairSelection(
                                                "rgn.lpastar", BYTES, 16, new Revision(14, 1))),
                                            Optional.empty());
        var rootBuild = NativeProfile.create(input, JniProfileContract.setupLimits(WORK, BYTES));
        require(rootBuild.report().status() == Status.READY,
                "repair fixture setup " + rootBuild.report());
        try (var root = rootBuild.profile().orElseThrow()) {
            var asked = new NavigationRequest(REQUEST, Optional.of(new Revision(21, 1)),
                                              request(true).search(), request(true).pathBytes());
            var resolved = root.request(asked, LIMITS);
            require(resolved.report().status() == Status.READY,
                    "dual configuration resolve " + resolved.report());
            try (var child = resolved.profile().orElseThrow()) {
                var repair = resolved.requestReport().orElseThrow().repair().orElseThrow();
                require(repair.effective().equals(new Revision(21, 1)) &&
                            repair.searchOrigin() == Origin.REQUEST &&
                            repair.search().states() == 32 &&
                            child.navigationConfiguration(true).orElseThrow().equals(repair),
                        "independent repair lineage");
            }
        }
    }
    private static void contracts() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var inherited = f.profile.request(request(false), LIMITS);
            try (var child = inherited.profile().orElseThrow()) {
                var original = f.profile.navigationConfiguration(false).orElseThrow();
                var actual = inherited.requestReport().orElseThrow().configuration();
                require(actual.search().equals(original.search()) &&
                            actual.pathBytes() == original.pathBytes() &&
                            actual.searchOrigin() == original.searchOrigin() &&
                            actual.pathOrigin() == original.pathOrigin(),
                        "absence inherits actual values/origins");
                var next =
                    child.request(new NavigationRequest(new Revision(20, 2), Optional.empty(),
                                                        Optional.empty(), OptionalLong.empty()),
                                  LIMITS);
                require(next.profile().isEmpty() && next.requestReport().isEmpty() &&
                            next.report().status() == Status.INVALID,
                        "no request chain");
            }
            var invalid =
                f.profile.request(new NavigationRequest(new Revision(0, 0), Optional.empty(),
                                                        Optional.empty(), OptionalLong.empty()),
                                  LIMITS);
            require(invalid.profile().isEmpty() && invalid.report().status() == Status.INVALID,
                    "invalid revision");
        }
        var base = JniProfileContract.setupInput(Optional.empty());
        var none = new NativeProfile.Policy(false, false, false, false, false, false, false, false,
                                            false, false, false, false);
        var input = new NativeProfile.Input(
            base.common(), base.profile(), base.revisions(), base.selection(), Optional.empty(),
            base.internalPolicy(), Optional.of(none), base.commonRepair(), base.repair());
        try (var root = NativeProfile.create(input, JniProfileContract.setupLimits(WORK, BYTES))
                            .profile()
                            .orElseThrow()) {
            var denied = root.request(request(true), LIMITS);
            require(denied.report().status() == Status.REFUSED && denied.profile().isEmpty() &&
                        denied.requestReport().isEmpty(),
                    "request cannot grant permissions");
            var kept = root.request(request(false), LIMITS);
            require(kept.report().status() == Status.READY, "inherited request allowed");
            kept.profile().orElseThrow().close();
        }
    }
    private static void ownership() throws Exception {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var error = new AtomicReference<Throwable>();
            var t = new Thread(() -> {
                try {
                    f.profile.request(request(false), LIMITS);
                } catch (Throwable e) {
                    error.set(e);
                }
            });
            t.start();
            t.join();
            require(error.get() instanceof PlanningException p &&
                        p.report().status() == Status.WRONG_THREAD,
                    "owner-thread diagnostic");
            f.host.during = () -> {
                try {
                    f.profile.request(request(false), LIMITS);
                    throw new AssertionError("nested request accepted");
                } catch (PlanningException e) {
                    require(e.report().status() == Status.REENTRANT, "reentry diagnostic");
                }
            };
            f.open(null);
            f.finish();
            f.host.during = null;
            f.profile.close();
            try {
                f.profile.request(request(false), LIMITS);
                throw new AssertionError("closed profile");
            } catch (IllegalStateException expected) {
            }
        }
    }
    private static void resources() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var zero = f.profile.request(request(true), limits(0, 4096, 8, 4096, 16, 16));
            require(zero.report().status() == Status.WORK_LIMIT && zero.profile().isEmpty() &&
                        zero.requestReport().isEmpty(),
                    "zero grant refuses without partial report");
            var baseline = f.profile.request(request(true), LIMITS);
            long exact = baseline.report().statistics().work();
            baseline.profile().orElseThrow().close();
            var accepted = f.profile.request(request(true), limits(exact, 4096, 8, 4096, 16, 16));
            require(accepted.report().status() == Status.READY &&
                        accepted.report().statistics().work() == exact,
                    "exact request grant");
            accepted.profile().orElseThrow().close();
            var shortWork =
                f.profile.request(request(true), limits(exact - 1, 4096, 8, 4096, 16, 16));
            require(shortWork.report().status() == Status.WORK_LIMIT &&
                        shortWork.profile().isEmpty(),
                    "one credit short");
            for (var cap : new NavigationRequest.Limits[] {
                     limits(WORK, 0, 8, 4096, 16, 16), limits(WORK, 4096, 0, 4096, 16, 16),
                     limits(WORK, 4096, 8, 0, 16, 16), limits(WORK, 4096, 8, 4096, 0, 16)}) {
                var refusal = f.profile.request(request(false), cap);
                require(refusal.report().status() != Status.READY && refusal.profile().isEmpty() &&
                            refusal.requestReport().isEmpty(),
                        "inherited cardinality cap " + refusal.report());
            }
            require(f.profile.read(false, new NativeProfile.InspectionLimits(0, 0, 0, 0))
                            .info()
                            .isEmpty() &&
                        f.profile.navigationConfiguration(false).isPresent(),
                    "fixed report never inspects variable keys/guards/tables");
            System.out.println("Public NavigationRequest exact work=" + exact);
        }
    }
    private static void consumers() {
        try (var f = new JniPublicProfileContract.Fixture(null, false, false)) {
            var built = f.profile.request(request(false), LIMITS);
            try (var child = built.profile().orElseThrow()) {
                f.profile.close();
                var prepared = child.prepareSteeringPhase(f.request(), f.host);
                require(prepared.diagnostics().status() == Status.READY,
                        "derived physical phase " + prepared);
                f.phase = prepared.phase().orElseThrow();
                child.close();
                f.finish();
                require(f.driver.current.time() == 1 &&
                            f.driver.current.state().position().x() == .5,
                        "actual receipts after both profile owners close");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI public profile request " + args[1] + ": OK");
    }
}
