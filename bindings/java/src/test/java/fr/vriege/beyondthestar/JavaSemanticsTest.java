package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import fr.vriege.beyondthestar.navigation.world.SemanticArea;
import fr.vriege.beyondthestar.navigation.world.SemanticKind;
import fr.vriege.beyondthestar.navigation.world.SemanticPolicyConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;

final class JavaSemanticsTest {
    private JavaSemanticsTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(new Vec3(-4, -4, -4), new Vec3(4, 4, 4));
        var start = new Vec3(-2.5F, -1.5F, -.5F);
        var goal = new Vec3(2.5F, 1.5F, -.5F);
        long action = NavigationActions.identifier("test.open-door");
        var defaults = SemanticPolicyConfig.defaults();
        check(defaults.allowedSemanticsMask() == -1 && !defaults.allowBlockedAreas(), "shared policy defaults");
        RetainedQueryPolicy retained;
        try (var store = sdk.semantics();
                var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1))) {
            var value = SemanticArea.at(
                    bounds,
                    s -> s.semantic(SemanticKind.DOOR)
                            .action(action)
                            .traversalCostMultiplier(3)
                            .priority(17)
                            .blocked(false)
                            .userData(Long.MIN_VALUE));
            long id = store.put(value);
            long revision = store.revision();
            try (var capture = store.snapshot();
                    var policy = capture.policy()) {
                var area = capture.area(id).orElseThrow();
                check(
                        area.bounds().equals(bounds)
                                && area.action() == action
                                && area.traversalCostMultiplier() == 3
                                && area.semantic() == SemanticKind.DOOR
                                && area.priority() == 17
                                && !area.blocked()
                                && area.userData() == Long.MIN_VALUE,
                        "all fields including unsigned data");
                check(capture.info().revision() == revision && capture.areas().size() == 1, "capture metadata");
                check(
                        capture.resolve(start).orElseThrow().equals(area)
                                && capture.area(99).isEmpty()
                                && capture.resolve(new Vec3(20, 0, 0)).isEmpty(),
                        "native optional resolution");
                retained = capture.policy(
                        s -> s.allowedSemantics(SemanticKind.DOOR).allowBlockedAreas(false));
                long updated = store.put(SemanticArea.at(
                        bounds,
                        s -> s.id(id)
                                .bounds(bounds)
                                .semantic(SemanticKind.RESTRICTED)
                                .blocked(true)));
                check(
                        updated == id
                                && store.revision() > revision
                                && capture.resolve(start).orElseThrow().equals(area),
                        "generation isolation");
                for (boolean reverse : new boolean[] {false, true}) {
                    var from = reverse ? goal : start;
                    var to = reverse ? start : goal;
                    try (var path = volume.findPath(from, to, q -> q.customPolicy(policy))) {
                        var annotations = capture.annotate(path);
                        check(
                                annotations.size() == path.pointCount()
                                        && annotations.getFirst().pathPointIndex() == 0,
                                "native path annotations");
                        check(
                                annotations.stream().allMatch(a -> a.area().equals(area)),
                                "annotation action and metadata");
                    }
                }
                try (var newer = store.snapshot();
                        var blocked = newer.policy();
                        var allowed = newer.policy(s -> s.allowedSemanticsMask(SemanticKind.RESTRICTED.mask())
                                .allowBlockedAreas(true))) {
                    try (var unexpected = volume.findPath(start, goal, q -> q.customPolicy(blocked))) {
                        throw new AssertionError("blocked semantic route accepted: " + unexpected.pointCount());
                    } catch (NativeException failure) {
                        check(failure.status() == NativeStatus.NO_PATH, "blocked status");
                    }
                    try (var path = volume.findPath(start, goal, q -> q.customPolicy(allowed))) {
                        check(path.pointCount() > 1, "explicit override");
                    }
                }
                store.remove(id);
                store.clear();
                check(capture.areas().size() == 1, "capture survives deletion");
            }
            try (var empty = store.snapshot()) {
                check(empty.info().count() == 0 && empty.resolve(start).isEmpty(), "empty capture");
            }
        }
        try (retained) {
            for (long domain :
                    new long[] {NavigationDomains.GROUND, NavigationDomains.VOLUME, NavigationDomains.SURFACE}) {
                var context = new QueryPolicyContext(
                        domain, 0, 0, 0, 0, start, goal, 0, 0, QueryPolicyOperation.TRAVERSAL_COST, 2);
                check(retained.evaluate(context) == 6, "retained native policy across domains");
            }
        }
        System.out.println("Java semantic generation contracts passed");
    }
}
