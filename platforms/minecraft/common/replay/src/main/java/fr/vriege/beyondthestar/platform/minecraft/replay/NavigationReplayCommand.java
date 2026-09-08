package fr.vriege.beyondthestar.platform.minecraft.replay;

import fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec.NavigationReplayCaseCodec;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.navigation.bootstrap.NativeLibraryBootstrap;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.Locale;

/** Command-line entry point used locally and by CI to replay a captured navigation case. */
public final class NavigationReplayCommand {
    private NavigationReplayCommand() {}

    public static void main(String[] arguments) throws Exception {
        if (arguments.length < 1 || arguments.length > 2) {
            throw new IllegalArgumentException("expected an absolute .btscase path and optional repetition count");
        }
        int repetitions = arguments.length == 2 ? Integer.parseInt(arguments[1]) : 1;
        Path path = Path.of(arguments[0]).toAbsolutePath().normalize();
        NavigationReplayCase replayCase;
        try (InputStream input = Files.newInputStream(path)) {
            replayCase = NavigationReplayCaseCodec.read(input);
        }
        List<NavigationReplayResult> results =
                new NavigationReplayRunner(NativeLibraryBootstrap.load()).run(replayCase, repetitions);
        System.out.printf(Locale.ROOT, "case=%s%n", replayCase.sourceReportId());
        System.out.printf(Locale.ROOT, "repetitions=%d%n", results.size());
        for (int index = 0; index < results.size(); ++index) {
            print(results.get(index), results.size() == 1 ? "" : "iteration_" + (index + 1) + "_");
        }
    }

    private static void print(NavigationReplayResult result, String prefix) {
        System.out.printf(Locale.ROOT, "%ssucceeded=%s%n", prefix, result.succeeded());
        System.out.printf(Locale.ROOT, "%sstatus=%s%n", prefix, result.status());
        System.out.printf(Locale.ROOT, "%smessage=%s%n", prefix, result.message());
        System.out.printf(Locale.ROOT, "%striangles=%d%n", prefix, result.triangleCount());
        System.out.printf(Locale.ROOT, "%spolygons=%d%n", prefix, result.polygonCount());
        System.out.printf(Locale.ROOT, "%sgenerated_links=%d%n", prefix, result.generatedLinkCount());
        System.out.printf(Locale.ROOT, "%spath_points=%d%n", prefix, result.pathPointCount());
        System.out.printf(Locale.ROOT, "%smotion_segments=%d%n", prefix, result.motionSegmentCount());
        System.out.printf(Locale.ROOT, "%scache_hit=%s%n", prefix, result.cacheHit());
        System.out.printf(Locale.ROOT, "%sbuild_ms=%.3f%n", prefix, result.buildMilliseconds());
        System.out.printf(Locale.ROOT, "%squery_ms=%.3f%n", prefix, result.queryMilliseconds());
        System.out.printf(Locale.ROOT, "%ssnapshot_ms=%.3f%n", prefix, result.snapshotMilliseconds());
        System.out.printf(Locale.ROOT, "%sdiagnostic_ms=%.3f%n", prefix, result.diagnosticMilliseconds());
        System.out.printf(Locale.ROOT, "%squery_attempts=%d%n", prefix, result.queryAttempts());
    }
}
