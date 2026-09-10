package fr.vriege.beyondthestar.internal;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.LinkedHashMap;
import java.util.Map;

/** Compares every Java-consumed ABI size and offset with the native compiler. */
public final class NativeAbiLayoutTest {
    private static final String TOOL_PROPERTY = "beyondthestars.native.abi.layout.tool";

    private NativeAbiLayoutTest() {}

    public static void run() {
        Path tool = Path.of(System.getProperty(TOOL_PROPERTY, ""));
        if (!Files.isRegularFile(tool)) {
            throw new AssertionError("native ABI layout tool is missing: " + tool);
        }

        Map<String, Long> nativeLayout = execute(tool);
        for (Map.Entry<String, Long> expected : NativeAbi.contract().entrySet()) {
            Long actual = nativeLayout.get(expected.getKey());
            if (actual == null) {
                throw new AssertionError("native ABI layout omitted " + expected.getKey());
            }
            if (!actual.equals(expected.getValue())) {
                throw new AssertionError(
                        expected.getKey() + " is " + actual + " natively but " + expected.getValue() + " in Java");
            }
        }
    }

    public static long requestStagingBytes() {
        Long bytes = execute(Path.of(System.getProperty(TOOL_PROPERTY, "")), "--request-staging-bytes")
                .get("request.staging.bytes");
        if (bytes == null || bytes <= 0) throw new AssertionError("missing native request staging calibration");
        return bytes;
    }

    private static Map<String, Long> execute(Path tool, String... arguments) {
        try {
            Process process = new ProcessBuilder(java.util.stream.Stream.concat(
                                    java.util.stream.Stream.of(
                                            tool.toAbsolutePath().toString()),
                                    java.util.Arrays.stream(arguments))
                            .toList())
                    .redirectErrorStream(true)
                    .start();
            String output = new String(process.getInputStream().readAllBytes(), StandardCharsets.UTF_8);
            int exitCode = process.waitFor();
            if (exitCode != 0) {
                throw new AssertionError("native ABI layout tool exited with " + exitCode + ":\n" + output);
            }
            Map<String, Long> result = new LinkedHashMap<>();
            for (String line : output.lines().toList()) {
                int separator = line.indexOf('=');
                if (separator <= 0) {
                    throw new AssertionError("malformed native ABI layout line: " + line);
                }
                String name = line.substring(0, separator);
                long value = Long.parseLong(line.substring(separator + 1));
                if (result.put(name, value) != null) {
                    throw new AssertionError("duplicate native ABI layout key: " + name);
                }
            }
            return result;
        } catch (IOException exception) {
            throw new AssertionError("cannot execute native ABI layout tool", exception);
        } catch (InterruptedException exception) {
            Thread.currentThread().interrupt();
            throw new AssertionError("interrupted while reading native ABI layout", exception);
        }
    }
}
