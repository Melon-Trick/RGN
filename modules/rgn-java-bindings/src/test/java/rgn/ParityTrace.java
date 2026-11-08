// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.TimeUnit;
import rgn.GroundRequest.Vec3;

final class ParityTrace {
    private ParityTrace() {}

    static List<String> scenarios(Path corpus) throws Exception {
        return Files.readAllLines(corpus).stream().filter(line -> !line.isBlank() && !line.startsWith("#")).toList();
    }

    static void compare(String executable, Path corpus, List<String> actual) throws Exception {
        var process = new ProcessBuilder(executable, corpus.toString()).redirectError(ProcessBuilder.Redirect.INHERIT)
            .start();
        List<String> expected;
        try (var output = process.getInputStream()) {
            check(process.waitFor(30, TimeUnit.SECONDS), "native probe timed out");
            check(process.exitValue() == 0, "native probe failed");
            var bytes = output.readNBytes(4097);
            check(bytes.length <= 4096, "native trace exceeds its fixture bound");
            expected = new String(bytes, StandardCharsets.UTF_8).lines().toList();
        } finally {
            if (process.isAlive()) {
                process.destroyForcibly();
            }
        }
        check(!actual.isEmpty() && expected.size() == actual.size(), "scenario count");
        for (int index = 0; index < actual.size(); ++index) {
            check(expected.get(index).equals(actual.get(index)),
                "C++ " + expected.get(index) + "\nJava " + actual.get(index));
            System.out.println(actual.get(index));
        }
    }

    static long units(double value) {
        double scaled = value * 1_000_000;
        return scaled < 0 ? -Math.round(-scaled) : Math.round(scaled);
    }

    static void vector(StringBuilder trace, Vec3 value) {
        trace.append(' ').append(units(value.x())).append(' ').append(units(value.y())).append(' ').append(units(value.z()));
    }

    static void check(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
