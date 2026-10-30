package fr.vriege.rgn.internal;

import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.navigation.NavigationActions;
import fr.vriege.rgn.navigation.NavigationDomains;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.stream.Stream;

/** Compares every Java-consumed ABI size and offset with the native compiler. */
public final class NativeAbiLayoutTest {
    private static final String TOOL_PROPERTY = "rgn.native.abi.layout.tool";

    private NativeAbiLayoutTest() {}

    public static void run() {
        Path tool = Path.of(System.getProperty(TOOL_PROPERTY, ""));
        if (!Files.isRegularFile(tool)) {
            throw new AssertionError("native ABI layout tool is missing: " + tool);
        }

        Map<String, Long> identities = Map.of(
                "domain.ground", NavigationDomains.GROUND,
                "domain.volume", NavigationDomains.VOLUME,
                "domain.surface", NavigationDomains.SURFACE,
                "action.jump", NavigationActions.JUMP,
                "action.guided", NavigationActions.GUIDED,
                "action.ground-link", NavigationActions.GROUND_LINK);
        if (!execute(tool, "--navigation-identities").equals(identities)) {
            throw new AssertionError("native/Java persisted navigation identities differ");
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
            Process process = new ProcessBuilder(
                            Stream.concat(Stream.of(tool.toAbsolutePath().toString()), Arrays.stream(arguments))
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
