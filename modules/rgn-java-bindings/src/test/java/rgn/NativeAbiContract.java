// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import rgn.navigation.ground.GroundPlanner;

/** A separate VM is required: loading an incompatible library never authorizes navigation. */
public final class NativeAbiContract {
    private NativeAbiContract() {}
    public static void main(String[] args) throws Exception {
        var directory = Path.of(args[0]).getParent();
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
