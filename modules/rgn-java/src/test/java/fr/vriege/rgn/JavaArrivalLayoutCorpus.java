package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutAlgorithm;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalSubset;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.UncheckedIOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Same frozen input/output corpus as C11 and C++; the geometry is always native. */
final class JavaArrivalLayoutCorpus {
    private JavaArrivalLayoutCorpus() {}

    private record Case(
            int group,
            int index,
            int count,
            long option,
            long options,
            float margin,
            ArrivalLayoutParticipant participant,
            int status,
            Vec3 expected,
            float tolerance) {}

    private static void check(boolean ok, String message) {
        if (!ok) throw new AssertionError(message);
    }

    private static Vec3 vector(String[] parts, int at) {
        return new Vec3(Float.parseFloat(parts[at]), Float.parseFloat(parts[at + 1]), Float.parseFloat(parts[at + 2]));
    }

    private static Case read(String line) {
        var p = line.split(",");
        check(p.length == 23, "shared CSV record width");
        return new Case(
                Integer.parseInt(p[0]),
                Integer.parseInt(p[1]),
                Integer.parseInt(p[2]),
                Long.parseLong(p[3]),
                Long.parseLong(p[4]),
                Float.parseFloat(p[5]),
                new ArrivalLayoutParticipant(
                        vector(p, 6),
                        vector(p, 9),
                        new Vec3(0, 0, 0),
                        Float.parseFloat(p[12]),
                        vector(p, 13),
                        Float.parseFloat(p[16]),
                        Float.parseFloat(p[17])),
                Integer.parseInt(p[18]),
                vector(p, 19),
                Float.parseFloat(p[22]));
    }

    private static boolean close(float a, float b) {
        return Math.abs(a - b) <= 4 * Math.ulp(1.F) * Math.max(1.F, Math.abs(b));
    }

    private static long word(long hash, int value) {
        // FNV-1a over little-endian 32-bit fixture words, identical to the C reader.
        final long fnvPrime = 1099511628211L;
        for (int shift = 0; shift < 32; shift += 8) {
            hash ^= (value >>> shift) & 255L;
            hash *= fnvPrime;
        }
        return hash;
    }

    private static long group(RGN sdk, List<Case> cases, long hash) {
        var participants = cases.stream().map(Case::participant).toList();
        for (var row : cases) {
            var result = sdk.proposeArrivalRegion(
                    ArrivalLayoutAlgorithm.TANGENT_GRID,
                    participants,
                    row.index(),
                    row.option(),
                    row.options(),
                    row.margin());
            check(
                    result.status().nativeValue() == row.status()
                            && result.subset().isPresent() == (row.status() == 0),
                    "shared frozen status");
            var subset = result.subset().orElse(new ArrivalSubset(new Vec3(0, 0, 0), 0));
            if (result.subset().isPresent())
                check(
                        close(subset.position().x(), row.expected().x())
                                && close(subset.position().y(), row.expected().y())
                                && close(subset.position().z(), row.expected().z())
                                && subset.tolerance() == row.tolerance(),
                        "shared frozen coordinates");
            hash = word(hash, result.status().nativeValue());
            hash = word(hash, result.subset().isPresent() ? 1 : 0);
            hash = word(hash, Float.floatToRawIntBits(subset.position().x()));
            hash = word(hash, Float.floatToRawIntBits(subset.position().y()));
            hash = word(hash, Float.floatToRawIntBits(subset.position().z()));
            hash = word(hash, Float.floatToRawIntBits(subset.tolerance()));
        }
        return hash;
    }

    static void run() {
        var sdk = RGN.loadDefault();
        long hash = 0xcbf29ce484222325L;
        int groups = 0, records = 0;
        try (var reader = new BufferedReader(new InputStreamReader(
                Objects.requireNonNull(JavaArrivalLayoutCorpus.class.getResourceAsStream("/arrival-layout.csv")),
                StandardCharsets.UTF_8))) {
            check(reader.readLine() != null, "CSV header");
            String line;
            while ((line = reader.readLine()) != null) {
                var first = read(line);
                check(first.group() == groups && first.index() == 0 && first.count() > 0, "ordered group");
                var cases = new ArrayList<Case>();
                cases.add(first);
                for (int i = 1; i < first.count(); ++i) {
                    var row = read(Objects.requireNonNull(reader.readLine()));
                    check(
                            row.group() == first.group() && row.count() == first.count() && row.index() == i,
                            "complete group");
                    cases.add(row);
                }
                hash = group(sdk, cases, hash);
                records += cases.size();
                ++groups;
            }
        } catch (IOException error) {
            throw new UncheckedIOException(error);
        }
        check(groups == 216 && records == 4968, "complete frozen corpus consumed");
        System.out.println(
                "arrival_layout_groups=" + groups + " rows=" + records + " fingerprint=" + Long.toUnsignedString(hash));
    }
}
