package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.planners.QueryPipeline;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import fr.vriege.beyondthestar.navigation.world.ModifierVolume;
import fr.vriege.beyondthestar.navigation.world.UsagePolicy;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;

final class JavaModifiersTest {
    private JavaModifiersTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(new Vec3(-4, -4, -4), new Vec3(4, 4, 4));
        var a = new Vec3(-2.5F, -1.5F, -0.5F);
        var b = new Vec3(2.5F, 1.5F, -0.5F);
        RetainedQueryPolicy retained;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var store = sdk.modifiers(1)) {
            var zone = ModifierVolume.at(bounds).costMultiplier(3).usageFlags(Integer.MIN_VALUE);
            long initial = store.revision();
            long id = store.add(zone);
            zone = zone.id(id);
            check(store.modifier(id).orElseThrow().equals(zone), "all fields roundtrip");
            try (var snapshot = store.snapshot();
                    var weighted = snapshot.policy();
                    var blocked = snapshot.policy(UsagePolicy.defaults().blocked(Integer.MIN_VALUE))) {
                check(snapshot.info().count() == 1 && snapshot.info().revision() > initial, "snapshot metadata");
                check(
                        snapshot.sample(a).usageFlags() == Integer.MIN_VALUE
                                && snapshot.sample(a).costMultiplier() == 3,
                        "sample");
                retained = snapshot.policy(UsagePolicy.defaults().required(Integer.MIN_VALUE));
                for (boolean reverse : new boolean[] {false, true}) {
                    var start = reverse ? b : a;
                    var goal = reverse ? a : b;
                    try (var path = volume.findPath(start, goal, q -> q.customPolicy(weighted))) {
                        check(path.pointCount() >= 2, "weighted query");
                        long before = store.revision();
                        store.update(zone.enabled(false));
                        check(store.pathAffected(path, before), "history invalidation");
                        check(!store.pathAffected(path, store.revision()), "unchanged generation");
                    }
                    try (var ignored = volume.findPath(start, goal, q -> q.customPolicy(blocked))) {
                        throw new AssertionError("blocked policy lost captured generation: " + ignored.pointCount());
                    } catch (NativeException expected) {
                        check(expected.status() == NativeStatus.NO_PATH, "blocked status");
                    }
                }
                store.remove(id);
                check(store.modifier(id).isEmpty(), "remove");
                store.clear();
                check(snapshot.volumes().size() == 1, "retained snapshot after clear");
                try (var empty = store.snapshot()) {
                    check(
                            empty.sample(a).usageFlags() == 0 && empty.sample(a).costMultiplier() == 1,
                            "empty semantics");
                }
            }
        }
        QueryPipeline compiled;
        try (retained;
                var planner = sdk.planners().builtin(SearchAlgorithm.A_STAR)) {
            compiled = planner.compile(query -> query.customPolicy(retained));
            var context = new QueryPolicyContext(
                    NavigationDomains.VOLUME, 0, 0, 0, 0, a, b, 0, 0, QueryPolicyOperation.TRAVERSAL_COST, 2);
            check(retained.evaluate(context) == 6, "native policy after owner destruction");
            try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                    var path = volume.findPath(a, b, q -> q.customPolicy(retained))) {
                check(path.pointCount() >= 2, "retained admission");
            }
        }
        try (compiled;
                var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var path = compiled.findPath(volume, a, b)) {
            check(path.pointCount() >= 2, "compiled native policy after Java owner closure");
        }
        try {
            UsagePolicy.defaults().required(1).blocked(1);
            throw new AssertionError("conflict accepted");
        } catch (IllegalArgumentException expected) {
        }
        try {
            ModifierVolume.at(bounds).costMultiplier(Float.NaN);
            throw new AssertionError("NaN accepted");
        } catch (IllegalArgumentException expected) {
        }
    }
}
