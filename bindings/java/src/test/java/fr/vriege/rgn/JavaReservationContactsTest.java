package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.coordination.ReservationConfig;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import java.util.List;

final class JavaReservationContactsTest {
    private JavaReservationContactsTest() {}

    static void run(RGN sdk) {
        mixedContacts(sdk);
        double dt = (double) (1.F / 60.F);
        var raw = List.of(
                new TimedPoint(new Vec3(-7, 0, 0), 0),
                new TimedPoint(Vec3.ZERO, dt),
                new TimedPoint(new Vec3(7, 0, 0), 2 * dt));
        var compact = List.of(raw.getFirst(), raw.getLast());
        try (var table = sdk.reservations(ReservationConfig.defaults())) {
            long generation = 0;
            for (float radius : new float[] {.3F, 1.e-8F, 1.e-15F}) {
                for (var points : List.of(raw, compact)) {
                    ++generation;
                    require(table.advance(generation, 0) == ReservationStatus.SUCCESS, "contact clock");
                    require(
                            table.reserve(generation, 1, radius / 2, points).status() == ReservationStatus.SUCCESS,
                            "contact source admission");
                    for (float gap : new float[] {Math.nextDown(radius), radius, Math.nextUp(radius)}) {
                        var center = new Vec3(0x1.5fa9a6p+1F, gap, 0);
                        var hold = List.of(new TimedPoint(center, 0), new TimedPoint(center, 2 * dt));
                        var expected = gap <= radius ? ReservationStatus.CONFLICT : ReservationStatus.SUCCESS;
                        require(
                                table.check(generation, 2, radius / 2, hold).status() == expected,
                                "closed contacts preserve tangent/interior/one-ULP clearance across segmentation");
                    }
                }
            }
        }
    }

    private static Vec3 axis(int axis, float coordinate) {
        return switch (axis) {
            case 0 -> new Vec3(coordinate, 0, 0);
            case 1 -> new Vec3(0, coordinate, 0);
            default -> new Vec3(0, 0, coordinate);
        };
    }

    private static void mixedContacts(RGN sdk) {
        try (var table = sdk.reservations(ReservationConfig.defaults())) {
            long generation = 0;
            for (float large : new float[] {.5F, 1.F, 8.F})
                for (int power : new int[] {30, 60, 100})
                    for (int axis = 0; axis < 3; ++axis)
                        for (int direction : new int[] {-1, 1})
                            for (boolean reverse : new boolean[] {false, true})
                                for (int factor = 0; factor < 3; ++factor) {
                                    float tiny = Math.scalb(large, -power);
                                    var a = axis(axis, direction * large);
                                    var b = axis(axis, -direction * factor * tiny);
                                    var first = List.of(new TimedPoint(a, 0), new TimedPoint(a, 1));
                                    var second = List.of(new TimedPoint(b, 0), new TimedPoint(b, 1));
                                    ++generation;
                                    require(
                                            table.advance(generation, 0) == ReservationStatus.SUCCESS,
                                            "mixed radius clock");
                                    require(
                                            table.reserve(
                                                                    generation,
                                                                    1,
                                                                    reverse ? tiny : large,
                                                                    reverse ? second : first)
                                                            .status()
                                                    == ReservationStatus.SUCCESS,
                                            "mixed radius source");
                                    var expected = factor < 2 ? ReservationStatus.CONFLICT : ReservationStatus.SUCCESS;
                                    require(
                                            table.check(generation, 2, reverse ? large : tiny, reverse ? first : second)
                                                            .status()
                                                    == expected,
                                            "mixed primitive radii preserve interior/tangent/clearance");
                                }
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
