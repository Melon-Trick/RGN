// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.concurrent.TimeUnit;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationProfileOptions;
import rgn.internal.ffm.RgnNavigationProfileSections;
import rgn.internal.ffm.RgnNavigationSectionInfo;
import rgn.internal.ffm.RgnNavigationSections;
import rgn.navigation.ground.GroundPlanner;

/** A separate VM is required: loading an incompatible library never authorizes navigation. */
public final class NativeAbiContract {
    private NativeAbiContract() {}
    private static void layout(Path directory) throws Exception {
        var binary = directory.resolve(System.getProperty("os.name").startsWith("Windows")
                ? "rgn_java_profile_layout.exe"
                : "rgn_java_profile_layout");
        var process = new ProcessBuilder(binary.toString()).redirectErrorStream(true).start();
        if (!process.waitFor(30, TimeUnit.SECONDS)) {
            process.destroyForcibly();
            throw new AssertionError("ABI layout probe timeout");
        }
        var bytes = process.getInputStream().readNBytes(4097);
        var output = new String(bytes, StandardCharsets.UTF_8).trim();
        if (process.exitValue() != 0 || bytes.length > 4096)
            throw new AssertionError("ABI layout probe failed: " + output);
        long[] actual = Arrays.stream(output.split("\\s+")).mapToLong(Long::parseLong).toArray();
        long[] expected = {RgnNative.rgnAbiCurrent(), RgnNavigationProfileOptions.sizeof(),
            RgnNavigationProfileOptions.layout().byteAlignment(),
            RgnNavigationProfileOptions.configuration$offset(), RgnNavigationSections.sizeof(),
            RgnNavigationSections.layout().byteAlignment(),
            RgnNavigationSections.steeringRecipe$offset(), RgnNavigationProfileSections.sizeof(),
            RgnNavigationProfileSections.layout().byteAlignment(),
            RgnNavigationProfileSections.maximumKeyBytes$offset(),
            RgnNavigationProfileSections.maximumFollowingCandidates$offset(),
            RgnNavigationProfileSections.maximumFollowingBytes$offset(),
            RgnNavigationSectionInfo.sizeof(), RgnNavigationSectionInfo.layout().byteAlignment(),
            RgnNavigationSectionInfo.steeringRecipe$offset()};
        if (!Arrays.equals(actual, expected))
            throw new AssertionError("C/FFM profile layout mismatch: " + output + " expected "
                + Arrays.toString(expected));
        System.out.println("PASS native C/FFM profile layouts: ABI, sizes, alignment and offsets");
    }
    public static void main(String[] args) throws Exception {
        var directory = Path.of(args[0]).getParent();
        layout(directory);
        var wrong = directory.resolve(System.getProperty("os.name").startsWith("Windows")
                ? "rgn_java_abi_mismatch.dll"
                : "librgn_java_abi_mismatch.so");
        try {
            GroundPlanner.load(wrong);
            throw new AssertionError("Incompatible native layouts were accepted");
        } catch (LinkageError expected) {
            if (!"Unsupported RGN native ABI".equals(expected.getMessage()))
                throw expected;
        }
        System.out.println("PASS incompatible ABI rejected before navigation");
    }
}
