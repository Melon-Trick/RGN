// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

/** Test the installed JNI pair with native Ground and Volume consumers. */
public final class PlatformBindingContract {
    private PlatformBindingContract() {}

    public static void main(String[] args) throws Exception {
        BindingPackageContract.verifyPackage(args);
        var nativeLibrary = new String[] {args[0]};
        GroundContract.main(nativeLibrary);
        VolumeContract.main(nativeLibrary);
        System.out.println("PASS installed JNI package on this OS and architecture");
    }
}
