package fr.vriege.beyondthestar.platform.minecraft.replay;

import fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec.NavigationReplayCaseCodec;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.navigation.bootstrap.NativeLibraryBootstrap;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Locale;

/** Command-line entry point used locally and by CI to replay a captured navigation case. */
public final class NavigationReplayCommand {
    private NavigationReplayCommand() {}

    public static void main(String[] arguments) throws Exception {
        if (arguments.length != 1) {
            throw new IllegalArgumentException("expected one absolute .btscase path");
        }
        Path path = Path.of(arguments[0]).toAbsolutePath().normalize();
        NavigationReplayCase replayCase;
        try (InputStream input = Files.newInputStream(path)) {
            replayCase = NavigationReplayCaseCodec.read(input);
        }
        NavigationReplayResult result = new NavigationReplayRunner(NativeLibraryBootstrap.load()).run(replayCase);
        System.out.printf(Locale.ROOT, "case=%s%n", replayCase.sourceReportId());
        System.out.printf(Locale.ROOT, "succeeded=%s%n", result.succeeded());
        System.out.printf(Locale.ROOT, "status=%s%n", result.status());
        System.out.printf(Locale.ROOT, "message=%s%n", result.message());
        System.out.printf(Locale.ROOT, "triangles=%d%n", result.triangleCount());
        System.out.printf(Locale.ROOT, "polygons=%d%n", result.polygonCount());
        System.out.printf(Locale.ROOT, "generated_links=%d%n", result.generatedLinkCount());
        System.out.printf(Locale.ROOT, "path_points=%d%n", result.pathPointCount());
        System.out.printf(Locale.ROOT, "build_ms=%.3f%n", result.buildMilliseconds());
        System.out.printf(Locale.ROOT, "query_ms=%.3f%n", result.queryMilliseconds());
    }
}
