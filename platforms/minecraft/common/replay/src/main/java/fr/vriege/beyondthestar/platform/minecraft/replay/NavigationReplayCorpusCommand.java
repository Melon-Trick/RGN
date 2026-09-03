package fr.vriege.beyondthestar.platform.minecraft.replay;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec.NavigationReplayCaseCodec;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.navigation.bootstrap.NativeLibraryBootstrap;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;
import java.util.List;
import java.util.Locale;

/** Replays a directory of captured reports as one host-executability regression corpus. */
public final class NavigationReplayCorpusCommand {
    private NavigationReplayCorpusCommand() {}

    public static void main(String[] arguments) throws Exception {
        if (arguments.length != 1) {
            throw new IllegalArgumentException("expected one absolute directory containing .btscase files");
        }
        Path directory = Path.of(arguments[0]).toAbsolutePath().normalize();
        List<Path> cases;
        try (var entries = Files.list(directory)) {
            cases = entries.filter(path -> path.getFileName().toString().endsWith(".btscase"))
                    .sorted(Comparator.comparing(path -> path.getFileName().toString()))
                    .toList();
        }
        if (cases.isEmpty()) {
            throw new IllegalArgumentException("replay corpus contains no .btscase files: " + directory);
        }

        BeyondTheStars sdk = NativeLibraryBootstrap.load();
        NavigationReplayRunner runner = new NavigationReplayRunner(sdk);
        int succeeded = 0;
        int skipped = 0;
        long executableSegments = 0L;
        double buildMilliseconds = 0.0;
        double queryMilliseconds = 0.0;
        for (Path path : cases) {
            NavigationReplayCase replayCase = read(path);
            if (!replayCase.playerFrame().onGround()) {
                ++skipped;
                System.out.printf(
                        Locale.ROOT,
                        "case=%s skipped=true reason=ground-profile-requires-ground-contact%n",
                        replayCase.sourceReportId());
                continue;
            }
            NavigationReplayResult result = runner.run(replayCase);
            succeeded += result.succeeded() ? 1 : 0;
            executableSegments += result.executableSegmentCount();
            buildMilliseconds += result.buildMilliseconds();
            queryMilliseconds += result.queryMilliseconds();
            System.out.printf(
                    Locale.ROOT,
                    "case=%s succeeded=%s points=%d segments=%d build_ms=%.3f query_ms=%.3f status=%s%n",
                    replayCase.sourceReportId(),
                    result.succeeded(),
                    result.pathPointCount(),
                    result.executableSegmentCount(),
                    result.buildMilliseconds(),
                    result.queryMilliseconds(),
                    result.status());
            if (!result.succeeded()) {
                System.out.printf(Locale.ROOT, "failure=%s%n", result.message());
            }
        }
        System.out.printf(Locale.ROOT, "corpus_cases=%d%n", cases.size());
        System.out.printf(Locale.ROOT, "corpus_succeeded=%d%n", succeeded);
        System.out.printf(Locale.ROOT, "corpus_skipped=%d%n", skipped);
        int failed = cases.size() - succeeded - skipped;
        System.out.printf(Locale.ROOT, "corpus_failed=%d%n", failed);
        System.out.printf(Locale.ROOT, "corpus_executable_segments=%d%n", executableSegments);
        System.out.printf(Locale.ROOT, "corpus_build_ms=%.3f%n", buildMilliseconds);
        System.out.printf(Locale.ROOT, "corpus_query_ms=%.3f%n", queryMilliseconds);
        if (failed != 0) {
            System.exit(1);
        }
    }

    private static NavigationReplayCase read(Path path) throws IOException {
        try (InputStream input = Files.newInputStream(path)) {
            return NavigationReplayCaseCodec.read(input);
        }
    }
}
